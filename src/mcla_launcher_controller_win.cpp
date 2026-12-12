#include "mcla_launcher_controller_win.h"
#include "mcla_launcher_build_win.h"
#include "mcla_launcher_capabilities.h"
#include "mcla_diagnostic_export_win.h"
#include "mcla_launcher_game_win.h"
#include "mcla_launcher_process_win.h"
#include "mcla_launcher_shader_seed_win.h"
#include "mcla_launcher_snapshot_win.h"
#include "mcla_launcher_writable_root_win.h"
#include "mcla_launcher_import_policy.h"
#include "mcla_managed_config_policy.h"
#include "mcla_build_lease_runtime_win.h"
#include "mcla_build_lease_policy.h"
#include "mcla_build_lease_public_key.h"
#include "mcla_portable_adapter_policy.h"
#include "mcla_session_report.h"
#include <windows.h>
#include <shellapi.h>
#include <dxgi1_6.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <bcrypt.h>
#include "mcla_host_platform_win.h"
#include "mcla_launcher_gpu_policy.h"
#include "mcla_launcher_adapter_identity.h"
#include <algorithm>
#include <exception>
#include <filesystem>
#include <fstream>
#include <optional>
#include <span>

namespace mcla::launcher {
namespace {
std::wstring Wide(std::u16string_view s) { return {s.begin(),s.end()}; }
std::u16string U16(std::wstring_view s) { return {s.begin(),s.end()}; }
std::string Utf8(std::wstring_view s) {
  const int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),static_cast<int>(s.size()),nullptr,0,nullptr,nullptr);
  if(n<=0) return {};
  std::string out(n,'\0');
  WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.data(),static_cast<int>(s.size()),out.data(),n,nullptr,nullptr);
  return out;
}
std::wstring Native(std::wstring_view s) { return L"\\\\?\\" + std::wstring(s); }
constexpr std::wstring_view kCollectionParentFile=L"collection-parent.dat";
constexpr std::string_view kCollectionParentPrefix="MCLA-COLLECTION-PARENT-V1\n";
bool StrictAncestor(std::wstring_view parent,std::wstring_view child) {
  return parent.size()<child.size() && child[parent.size()]==L'\\' &&
      CompareStringOrdinal(parent.data(),static_cast<int>(parent.size()),
          child.data(),static_cast<int>(parent.size()),TRUE)==CSTR_EQUAL;
}
uint64_t UtcSeconds() {
  FILETIME ft{}; GetSystemTimeAsFileTime(&ft);
  return ((uint64_t{ft.dwHighDateTime}<<32)|ft.dwLowDateTime)/10000000-11644473600ULL;
}
// Completed package directory names directly below <session diagnostics>/<kind>.
std::vector<std::wstring> PackageNames(const std::wstring &root,std::wstring_view kind) {
  std::vector<std::wstring> names; std::error_code ec;
  for(std::filesystem::directory_iterator it(std::filesystem::path(root)/kind,ec),end; !ec && it!=end; it.increment(ec))
    if(it->is_directory(ec) && !it->is_symlink(ec)) names.push_back(it->path().filename().wstring());
  return names;
}
// KI-064: entries directly below <profile>\sessions. Session records are
// directories; a plain file (e.g. an archive another tool created there) is not
// a session: it is skipped, counted and never opened. Directories, every reparse
// point (also a reparse file) and entries whose attributes cannot be read go
// through fs::OpenDirectory, so the KI-049 rules still decide them.
enum class SessionFault : uint8_t { kCapacity, kOpen, kUnfinished };
struct SessionProblem {
  SessionFault fault=SessionFault::kOpen;
  std::wstring entry;   // entry name below sessions
  std::wstring detail;  // kOpen: the OpenDirectory error; kUnfinished: the record path
};
bool SessionRecordCandidate(DWORD attributes) {
  return attributes==INVALID_FILE_ATTRIBUTES ||
      (attributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))!=0;
}
// Every record must hold state.txt starting "complete\n". Fails on the entry
// that exceeds max_entries (all entries count, files too). Returns the number
// of skipped plain files.
std::expected<size_t,SessionProblem> InspectSessionHistory(const std::wstring &sessions,size_t max_entries) {
  size_t entries=0, ignored=0;
  for(const auto &item:std::filesystem::directory_iterator(sessions)) {
    const auto name=item.path().filename().wstring();
    if(++entries>max_entries) return std::unexpected(SessionProblem{SessionFault::kCapacity,name,{}});
    if(!SessionRecordCandidate(GetFileAttributesW(Native(item.path().wstring()).c_str()))) { ++ignored; continue; }
    auto record=fs::OpenDirectory(item.path().wstring());
    if(!record) return std::unexpected(SessionProblem{SessionFault::kOpen,name,record.error()});
    auto state=fs::ReadFile(*record,L"state.txt",256);
    if(!state || !std::string_view(reinterpret_cast<const char*>(state->data()),state->size()).starts_with("complete\n"))
      return std::unexpected(SessionProblem{SessionFault::kUnfinished,name,record->path()});
  }
  return ignored;
}
// User text for a session-history failure: capacity and unfinished texts are
// the caller's; every text names the entry (unfinished_path: the full record
// path instead of the name).
std::wstring SessionProblemText(const SessionProblem &problem,std::wstring_view capacity,
                                std::wstring_view unfinished,bool unfinished_path=false) {
  switch(problem.fault) {
    case SessionFault::kCapacity: return std::wstring(capacity);
    case SessionFault::kOpen: return L"Session entry \""+problem.entry+L"\" cannot be inspected: "+problem.detail;
    case SessionFault::kUnfinished: break;
  }
  return std::wstring(unfinished)+L": "+(unfinished_path?problem.detail:problem.entry);
}
std::wstring IgnoredSessionFilesNotice(size_t ignored) {
  return ignored==0 ? std::wstring() : L" (ignored "+std::to_wstring(ignored)+L" file(s) in sessions)";
}
// Category of a completed live package (M9-010), from its bounded manifest.
std::string LiveCategory(const std::wstring &root,const std::wstring &name) {
  std::ifstream in(std::filesystem::path(root)/L"live"/name/L"manifest.json",std::ios::binary);
  std::string text(64*1024,'\0');
  if(!in) return report::ManifestCategory({});
  in.read(text.data(),static_cast<std::streamsize>(text.size()));
  text.resize(static_cast<size_t>(in.gcount()));
  return report::ManifestCategory(text);
}
std::expected<void,std::wstring> Text(const fs::DirectoryGuard &dir, std::wstring_view name, std::string_view value) {
  return fs::AtomicWrite(dir,name,{reinterpret_cast<const uint8_t *>(value.data()),value.size()});
}
// Per-package report.txt: the game writes it with the package; fill its single
// pending line with the session facts, or create one when it is missing. A
// file without the pending line (the tester's text) is never rewritten.
// Returns false if any package report could not be completed.
bool CompletePackageReports(const std::wstring &root,const std::vector<report::Package> &packages,
                            const report::Context &context) {
  bool all=true;
  for(const auto &package:packages) {
    auto folder=fs::OpenDirectory(root+(package.crash?L"\\crash\\":L"\\live\\")+package.name);
    if(!folder) { all=false; continue; }
    const auto path=Native(folder->path()+L"\\"+std::wstring(report::kReportFile));
    if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES) {
      auto bytes=fs::ReadFile(*folder,report::kReportFile,64*1024);
      if(!bytes) { all=false; continue; }
      auto filled=report::FillPackageReport({reinterpret_cast<const char*>(bytes->data()),bytes->size()},context);
      if(filled && !Text(*folder,report::kReportFile,*filled)) all=false;
      continue;
    }
    if(GetLastError()!=ERROR_FILE_NOT_FOUND) { all=false; continue; }
    // CREATE_NEW: a report.txt that appears meanwhile is never replaced.
    const auto text=report::PackageReportText(context,package);
    HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) { all=false; continue; }
    DWORD written=0;
    all&=WriteFile(file,text.data(),static_cast<DWORD>(text.size()),&written,nullptr) &&
        written==text.size() && FlushFileBuffers(file);
    CloseHandle(file);
  }
  return all;
}
std::expected<std::wstring,std::wstring> UniqueId() {
  std::array<unsigned char,16> bytes{};
  if (BCryptGenRandom(nullptr,bytes.data(),static_cast<ULONG>(bytes.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)
    return std::unexpected(L"Cannot generate session identity");
  std::wstring s;
  for(auto b:bytes) { s+=L"0123456789abcdef"[b>>4]; s+=L"0123456789abcdef"[b&15]; }
  return s;
}
std::expected<fs::DirectoryGuard,std::wstring> NewDirectory(const fs::DirectoryGuard &parent,std::wstring_view name) {
  const auto path=parent.path()+L"\\"+std::wstring(name);
  if (!NormalizeRoot(U16(path)) || name.find_first_of(L"/\\")!=name.npos)
    return std::unexpected(L"New directory path is invalid");
  if (!CreateDirectoryW(Native(path).c_str(),nullptr)) return std::unexpected(L"Cannot create exclusive new directory: "+path);
  return fs::OpenDirectory(path);
}
std::expected<std::optional<fs::DirectoryGuard>,std::wstring> InspectExistingCache(
    const fs::DirectoryGuard &parent,std::string_view fingerprint) {
  const auto path=parent.path()+L"\\"+std::wstring(fingerprint.begin(),fingerprint.end());
  if(GetFileAttributesW(Native(path).c_str())==INVALID_FILE_ATTRIBUTES) {
    if(GetLastError()==ERROR_FILE_NOT_FOUND) return std::optional<fs::DirectoryGuard>{};
    return std::unexpected(L"Cannot inspect build-specific cache");
  }
  auto cache=fs::OpenDirectory(path); if(!cache) return std::unexpected(cache.error());
  return std::optional<fs::DirectoryGuard>{std::move(*cache)};
}
// Sessions contain recovery evidence and are mandatory. Other entries are
// containers only: recreating a missing container never restores its old data.
struct SupportDirectories {
  static constexpr std::array<const wchar_t*,7> names{
      L"cache",L"logs",L"diagnostics",L"sessions",L"backups",L"metadata",L"metadata\\update"};
  std::array<std::optional<fs::DirectoryGuard>,7> directories;
  bool missing() const {
    return std::any_of(directories.begin(),directories.end(),[](const auto &d) { return !d; });
  }
};
std::wstring SupportError(std::wstring_view name,std::wstring_view detail) {
  return L"Profile folder '"+std::wstring(name)+L"': "+std::wstring(detail);
}
std::expected<SupportDirectories,std::wstring> InspectSupportDirectories(const fs::DirectoryGuard &profile) {
  SupportDirectories result;
  for(size_t i=0;i<result.names.size();++i) {
    // An absent guarded parent is planned separately. Never swallow a general
    // PATH_NOT_FOUND error or recursively create through unexamined ancestors.
    if(i==6 && !result.directories[5]) continue;
    const auto path=profile.path()+L"\\"+result.names[i];
    if(GetFileAttributesW(Native(path).c_str())==INVALID_FILE_ATTRIBUTES) {
      const auto error=GetLastError();
      if(error==ERROR_FILE_NOT_FOUND && i!=3) continue;
      return std::unexpected(SupportError(result.names[i],
          L"missing or inaccessible; Win32 "+std::to_wstring(error)+L". Not recreated automatically."));
    }
    auto directory=fs::OpenDirectory(path);
    if(!directory) return std::unexpected(SupportError(result.names[i],directory.error()));
    result.directories[i].emplace(std::move(*directory));
  }
  return result;
}
std::expected<void,std::wstring> CreateMissingSupportDirectories(
    const fs::DirectoryGuard &profile,const fs::WriterLock &,SupportDirectories &support) {
  // Caller has independently passed all launch admission checks and holds the
  // existing profile writer lock. Keep every parent/child guard through launch.
  for(size_t i=0;i<support.names.size();++i) {
    if(support.directories[i]) continue;
    if(i==3) return std::unexpected(L"Session history is mandatory; no automatic recreation");
    const auto &parent=i==6?*support.directories[5]:profile;
    const auto name=i==6?L"update":support.names[i];
    const auto path=parent.path()+L"\\"+name;
    if(!CreateDirectoryW(Native(path).c_str(),nullptr))
      return std::unexpected(SupportError(support.names[i],
          L"cannot create missing directory; Win32 "+std::to_wstring(GetLastError())+
          L". Existing entries were not replaced; check again."));
    auto directory=fs::OpenDirectory(path);
    if(!directory) return std::unexpected(SupportError(support.names[i],directory.error()));
    support.directories[i].emplace(std::move(*directory));
  }
  return {};
}
// KI-097 (l122): besides the raw ordinal (valid in this process only) keep the
// adapter's LUID and PCI ids; the game selects by the LUID.
struct Adapter { std::wstring name; unsigned index; uint64_t dedicated_video_memory; AdapterIdentity identity; };
std::vector<Adapter> Adapters() {
  using Microsoft::WRL::ComPtr;
  ComPtr<IDXGIFactory1> factory;
  std::vector<Adapter> result;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return result;
  for (unsigned i=0;;++i) {
    ComPtr<IDXGIAdapter1> adapter;
    if (factory->EnumAdapters1(i,&adapter)!=S_OK) break;
    DXGI_ADAPTER_DESC1 desc{};
    if (FAILED(adapter->GetDesc1(&desc)) || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) continue;
    if (FAILED(D3D12CreateDevice(adapter.Get(),D3D_FEATURE_LEVEL_11_0,__uuidof(ID3D12Device),nullptr))) continue;
    const AdapterIdentity identity{i,{static_cast<uint32_t>(desc.AdapterLuid.HighPart),
        static_cast<uint32_t>(desc.AdapterLuid.LowPart)},desc.VendorId,desc.DeviceId};
    result.push_back({desc.Description,i,static_cast<uint64_t>(desc.DedicatedVideoMemory),identity});
  }
  return result;
}
// Resolves the saved GPU name in this process now (never a cached list), so
// the LUID passed to the game is current. Exact name, unique, no fallback.
std::expected<AdapterIdentity,std::wstring> ResolveAdapter(std::wstring_view name) {
#ifdef MCLA_LAUNCHER_CONTROLLER_TESTING
  // Synthetic fixture GPU: ordinal 0 and a fixed fake LUID / PCI ids.
  if(name==L"Fixture") return AdapterIdentity{0,{0x00000000u,0x0000F1F1u},0x10DEu,0x2D59u};
#endif
  auto adapters=Adapters();
  std::optional<AdapterIdentity> found;
  for(const auto &adapter:adapters) if(adapter.name==name) {
    if(found) return std::unexpected(L"GPU name is ambiguous; no fallback adapter was selected");
    found=adapter.identity;
  }
  if(!found) return std::unexpected(L"Select an available D3D12 GPU; no fallback adapter was selected");
  return *found;
}
const ProfileEntry *Selected(const Preferences &p) {
  for(const auto &e:p.library.entries) if(e.id==p.library.selected_id) return &e;
  return nullptr;
}
// Owner admission (KI-045): an optional, strictly parsed list of exact build
// fingerprints in the local settings directory. Never read from a build or
// package folder; a missing/unreadable/malformed file admits nothing. A file
// that exists but is ignored yields a status notice with the reason.
struct OwnerAdmission {
  bool listed=false;
  std::wstring notice;  // empty, or " Owner admission file ignored: ..."
};
OwnerAdmission ReadOwnerAdmission(const fs::DirectoryGuard &store,std::string_view fingerprint) {
  const auto path=Native(store.path()+L"\\"+std::wstring(kOwnerAdmissionFile));
  if(GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES) {
    const DWORD error=GetLastError();
    if(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND) return {};
  }
  auto bytes=fs::ReadFile(store,kOwnerAdmissionFile,kOwnerAdmissionMaximumBytes);
  if(!bytes) return {false,L" Owner admission file ignored: unreadable, not a regular file or over 16 KiB."};
  const auto builds=CheckOwnerAdmission({reinterpret_cast<const char*>(bytes->data()),bytes->size()});
  if(!builds) {
    const auto notice=OwnerAdmissionNotice(builds.error());
    return {false,L" "+std::wstring(notice.begin(),notice.end())};
  }
  return {std::find(builds->begin(),builds->end(),fingerprint)!=builds->end(),{}};
}
// KI-049: under Proton the filesystem guard may accept symlink/mount-point
// ancestors on drive Z:. Name them in the launch status; empty on Windows.
std::wstring WineAncestorNotice() {
  const auto accepted=fs::WineAcceptedAncestors();
  if(accepted.empty()) return {};
  constexpr size_t kShown=3;
  std::wstring notice=L" Proton: accepted symlink ancestor ";
  for(size_t i=0;i<accepted.size() && i<kShown;++i) notice+=(i?L", ":L"")+accepted[i];
  if(accepted.size()>kShown) notice+=L" (+"+std::to_wstring(accepted.size()-kShown)+L" more)";
  return notice+L".";
}
#ifdef MCLA_LAUNCHER_CONTROLLER_TESTING
std::vector<uint8_t> &TicketKeyForTest() { static std::vector<uint8_t> key; return key; }
#endif
std::span<const uint8_t> TicketKey() {
#ifdef MCLA_LAUNCHER_CONTROLLER_TESTING
  // Synthetic fixtures sign with an ephemeral key; production keeps the real one.
  return TicketKeyForTest();
#else
  return mcla::lease::kPublicKey;
#endif
}
// Signed capability grant (M9-005) of the verified build. The ticket must be
// the exact inventory entry, authenticate under the build-ticket key and name
// the inventory's host. No ticket in the inventory grants nothing; a present
// but invalid ticket refuses admission instead of being ignored.
std::expected<uint8_t,std::wstring> ReadTicketGrant(const fs::DirectoryGuard &build_root,const VerifiedBuild &build) {
  const auto &files=build.files();
  const auto ticket=std::find_if(files.begin(),files.end(),[](const auto &file) { return file.name==mcla::lease::kTicketFile; });
  if(ticket==files.end()) return uint8_t{0};
  const auto host=std::find_if(files.begin(),files.end(),[](const auto &file) { return file.name==L"mcla.exe"; });
  if(host==files.end()) return std::unexpected(L"Verified build has no host");
  auto bytes=fs::ReadFile(build_root,mcla::lease::kTicketFile,mcla::lease::kMaximumEnvelopeBytes);
  if(!bytes) return std::unexpected(L"Build ticket unreadable: "+bytes.error());
  auto digest=mcla::lease::Sha256(*bytes);
  if(!digest || *digest!=ticket->sha256) return std::unexpected(L"Build ticket differs from the verified build inventory");
  auto parsed=mcla::lease::ParseTicket({reinterpret_cast<const char*>(bytes->data()),bytes->size()},TicketKey());
  if(!parsed) return std::unexpected(L"Build ticket refused: "+parsed.error());
  if(parsed->host_sha256!=host->sha256) return std::unexpected(L"Build ticket does not match the verified host");
  return parsed->capabilities;
}
// admission_notice receives the ignored-file reason on success; on failure it
// is part of the returned error text.
std::expected<CapabilityPlan,std::wstring> AdmitCapabilities(
    const Preferences &preferences,const fs::DirectoryGuard &build_root,const VerifiedBuild &build,
    const VerifiedGame &game,const fs::DirectoryGuard &store,std::wstring *admission_notice=nullptr) {
  auto grant=ReadTicketGrant(build_root,build);
  if(!grant) return std::unexpected(grant.error());
  const auto admission=ReadOwnerAdmission(store,build.fingerprint());
  auto plan=ResolveCapabilities({build.fingerprint(),game.fingerprint(),preferences.timing,
                                preferences.render_target,preferences.vsync,
                                admission.listed,*grant});
  if(!plan) {
    const auto error=CapabilityErrorDescription(plan.error());
    return std::unexpected(std::wstring(error.begin(),error.end())+admission.notice);
  }
  if(admission_notice) *admission_notice=admission.notice;
  return std::move(*plan);
}
std::expected<std::wstring,std::wstring> ReadDisplayName(const fs::DirectoryGuard &profile) {
  auto user=fs::OpenDirectory(profile.path()+L"\\user"); if(!user) return std::unexpected(user.error());
  const auto name_root_path=user->path()+L"\\B13EBABEBABEBABE";
  const auto name_path=name_root_path+L"\\local-display-name.txt";
  if(GetFileAttributesW(Native(name_path).c_str())==INVALID_FILE_ATTRIBUTES) {
    if(GetLastError()==ERROR_FILE_NOT_FOUND || GetLastError()==ERROR_PATH_NOT_FOUND) return L"User";
    return std::unexpected(L"Cannot inspect in-game profile name");
  }
  auto name_root=fs::OpenDirectory(name_root_path); if(!name_root) return std::unexpected(name_root.error());
  auto bytes=fs::ReadFile(*name_root,L"local-display-name.txt",15); if(!bytes) return std::unexpected(bytes.error());
  std::string name(bytes->begin(),bytes->end());
  if(!mcla::portable::ValidLocalProfileName(name)) return std::unexpected(L"Stored in-game name is invalid; preserved for recovery");
  return std::wstring(name.begin(),name.end());
}
struct LegacyLock {
  HANDLE handle=INVALID_HANDLE_VALUE;
  ~LegacyLock() { if(handle!=INVALID_HANDLE_VALUE) CloseHandle(handle); }
};
std::expected<VerifiedGame,std::wstring> VerifySelectedGame(const fs::DirectoryGuard &root) {
#ifdef MCLA_LAUNCHER_CONTROLLER_TESTING
  const std::array<VerifiedGameFile,1> fixture{{{L"default.xex",3,"BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD"}}};
  return VerifyGameRootForTest(root,fixture);
#else
  return VerifyGameRoot(root);
#endif
}
}

struct LauncherController::State {
  explicit State(PreferenceStore s): store(std::move(s)) {}
  PreferenceStore store;
  std::wstring status=L"Choose build and game folders; add or select your personal save profile. Nothing is selected automatically.";
  std::vector<Adapter> adapters=Adapters();
  struct Session {
    // Process is declared last, so it is destroyed before roots and locks.
    fs::DirectoryGuard profile, user, directory, build_root, game;
    fs::WriterLock writer;
    VerifiedBuild build;
    VerifiedGame verified_game;
    std::vector<fs::DirectoryGuard> children;
    std::string profile_id;
    std::wstring diagnostics_path;
    report::Context report_context;
    OwnedProcess process;
  };
  std::optional<Session> session;
  // Reports from the last finished session, until the tester opens the folder.
  struct PendingReport { std::wstring folder, prompt; };
  std::optional<PendingReport> pending_report;
  bool completion_failed=false;
  std::optional<diagnostic_export::ExportPlan> export_plan;
  diagnostic_export::DialogResult export_result;
  UiRequest export_request;
  std::vector<fs::DirectoryGuard> export_draft_roots;

  void CancelExport() {
    export_plan.reset(); export_draft_roots.clear();
    export_result.ready=false; export_result.confirmation_token.clear();
  }
  std::expected<void,std::wstring> PrepareExport(const UiRequest &request) {
    CancelExport(); export_result={};
    const auto &p=store.preferences();
    const auto *entry=Selected(p);
    if(!entry || entry->id!=request.selected_profile_id || entry->layout!=Layout::ManagedExternalV1)
      return std::unexpected(L"Select an acknowledged managed profile before exporting");
    auto profile=fs::OpenDirectory(Wide(entry->root));
    auto package=fs::OpenDirectory(request.export_request.package_path);
    auto parent=fs::OpenDirectory(request.export_request.destination_parent);
    if(!profile || !package || !parent) return std::unexpected(L"Choose an existing completed live-package folder and a separate export folder");
    const auto prefix=profile->path()+L"\\diagnostics\\";
    // Both paths are handle-canonical. Exact casing matters on case-sensitive
    // NTFS: a sibling A/a must never be rebound to the selected profile.
    if(package->path().size()<=prefix.size() || package->path().compare(0,prefix.size(),prefix)!=0)
      return std::unexpected(L"Choose a live package beneath the selected profile's diagnostics folder");
    const auto relative=package->path().substr(prefix.size());
    const auto slash=relative.find(L'\\');
    if(slash!=32 || relative.substr(slash,6)!=L"\\live\\")
      return std::unexpected(L"Choose a completed live package, not a session, crash or parent directory");
    const auto session_wide=relative.substr(0,32);
    const std::string session_id(session_wide.begin(),session_wide.end());
    for(size_t i=0;i<session_id.size();++i)
      if(static_cast<wchar_t>(session_id[i])!=session_wide[i]) return std::unexpected(L"Invalid diagnostic session identity");
    // Protect saved roots via the backend and also unsaved Setup drafts. Keep
    // these handles through confirmation without ever saving those drafts.
    for(const auto &path:{request.build_root,request.game_root}) if(!path.empty()) {
      auto guard=fs::OpenDirectory(path);
      if(!guard || !fs::CompareDisjoint(*guard,*parent)) {
        export_draft_roots.clear();
        return std::unexpected(L"Export folder overlaps or cannot be checked against draft build/game roots");
      }
      export_draft_roots.push_back(std::move(*guard));
    }
    auto plan=diagnostic_export::PrepareLiveExport(p,store.directory(),session_id,relative.substr(slash+6),parent->path());
    if(!plan) { export_draft_roots.clear(); return std::unexpected(plan.error()); }
    export_request=request;
    export_result.ready=true;
    export_result.destination=plan->destination();
    export_result.report_json=plan->report_json(); export_result.inventory_text=plan->inventory_text();
    export_result.confirmation_token=plan->confirmation_token();
    export_result.status=L"Preview only. No output files created. Inspect both files before Save report.";
    export_plan.emplace(std::move(*plan));
    return {};
  }
  std::expected<void,std::wstring> ConfirmExport(const UiRequest &request) {
    if(!export_plan || request.selected_profile_id!=export_request.selected_profile_id ||
        request.selected_profile_id!=store.preferences().library.selected_id ||
        request.build_root!=export_request.build_root || request.game_root!=export_request.game_root ||
        request.export_request.package_path!=export_request.export_request.package_path ||
        request.export_request.destination_parent!=export_request.export_request.destination_parent ||
        request.export_request.confirmation_token!=export_result.confirmation_token) {
      CancelExport();
      return std::unexpected(L"Export selection or confirmation changed. Preview again; nothing exported.");
    }
    auto result=diagnostic_export::ConfirmExport(*export_plan,request.export_request.confirmation_token);
    CancelExport();
    if(!result) return std::unexpected(result.error());
    export_result.complete=true;
    export_result.destination=*result;
    export_result.status=L"Report saved locally. Nothing uploaded. Review before sharing.";
    return {};
  }

  std::expected<fs::DirectoryGuard,std::wstring> CollectionParent(std::wstring_view path) const {
    auto parent=fs::OpenDirectory(path); if(!parent) return std::unexpected(parent.error());
    auto safe=ValidateWritableRoot(*parent); if(!safe) return std::unexpected(safe.error());
    // A collection may contain sibling profiles, but cannot itself be a
    // protected root or sit within one. Creation revalidates the exact child.
    const auto separate=[&](const fs::DirectoryGuard &root) {
      return fs::CompareDisjoint(*parent,root).has_value() || StrictAncestor(parent->path(),root.path());
    };
    if(!separate(store.directory())) return std::unexpected(L"Collection parent overlaps local settings");
    const auto &p=store.preferences();
    std::vector<std::wstring> roots;
    for(const auto &entry:p.library.entries) roots.push_back(Wide(entry.root));
    for(const auto &root:{p.build_root,p.game_root}) if(!root.empty()) roots.push_back(Wide(root));
    for(const auto &root_path:roots) {
      auto root=fs::OpenDirectory(root_path); if(!root) return std::unexpected(root.error());
      if(!separate(*root)) return std::unexpected(L"Collection parent overlaps a profile/build/game root");
    }
    if(!NormalizeRoot(U16(parent->path()+L"\\MCLA-11111111111111111111111111111111")))
      return std::unexpected(L"Collection parent leaves no valid new profile path");
    return std::move(*parent);
  }
  std::wstring CollectionParentHint() const {
    // Optional hint only: invalid/unavailable bytes are ignored, never repaired.
    try {
      auto bytes=fs::ReadFile(store.directory(),kCollectionParentFile,65536);
      if(bytes) {
        const std::string_view value(reinterpret_cast<const char*>(bytes->data()),bytes->size());
        if(value.starts_with(kCollectionParentPrefix)) {
          const auto encoded=value.substr(kCollectionParentPrefix.size());
          const int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,encoded.data(),static_cast<int>(encoded.size()),nullptr,0);
          if(count>0) {
            std::wstring path(count,L'\0');
            if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,encoded.data(),static_cast<int>(encoded.size()),path.data(),count)==count) {
              auto parent=CollectionParent(path); if(parent) return parent->path();
            }
          }
        }
      }
      const auto &p=store.preferences();
      const auto *selected=Selected(p);
      if(!selected || selected->layout!=Layout::ManagedExternalV1) return {};
      auto others=p;
      std::erase_if(others.library.entries,[&](const auto &entry) { return entry.id==selected->id; });
      auto admitted=RegisterManagedProfile(others,Wide(selected->root),selected->label,store.directory());
      if(!admitted || admitted->library.entries.back().id!=selected->id) return {};
      auto parent=CollectionParent(std::filesystem::path(selected->root).parent_path().wstring());
      return parent?parent->path():std::wstring{};
    } catch(const std::exception &) { return {}; }
  }
  std::expected<void,std::wstring> RememberCollectionParent() {
    const auto &entries=store.preferences().library.entries;
    if(entries.empty()) return std::unexpected(L"No newly registered profile to remember");
    auto parent=CollectionParent(std::filesystem::path(entries.back().root).parent_path().wstring());
    if(!parent) return std::unexpected(parent.error());
    const auto encoded=Utf8(parent->path());
    if(encoded.empty() || kCollectionParentPrefix.size()+encoded.size()>65536)
      return std::unexpected(L"Collection parent cannot be encoded within the hint bound");
    return Text(store.directory(),kCollectionParentFile,std::string(kCollectionParentPrefix)+encoded);
  }

  std::expected<uint64_t,std::wstring> CheckLaunch(const UiRequest &r,std::wstring &support_notice) {
    // This is a point-in-time, no-write inspection, not launch authorization.
    // Never call Settings, create a writer lock, snapshot a save or start a child.
    try {
      auto p=store.preferences();
      const auto *entry=Selected(p);
      if(!entry || entry->layout!=Layout::ManagedExternalV1 ||
          r.selected_profile_id!=p.library.selected_id)
        return std::unexpected(L"Select an acknowledged managed profile before checking launch");
      p.build_root=U16(r.build_root); p.game_root=U16(r.game_root); p.gpu_name=U16(r.gpu_name);
      p.render_target=r.render_target; p.vsync=r.vsync; p.fullscreen=r.fullscreen; p.timing=r.timing;
      if(!p.vsync) return std::unexpected(L"Stock launch requires VSync On");
      if(!ValidPreferences(p) || !MakeLaunchPlan(p.library,{p.build_root,p.game_root,p.timing}))
        return std::unexpected(L"Launch settings need valid separate build/game roots and a supported render target");
      auto gpu=ResolveAdapter(r.gpu_name); if(!gpu) return std::unexpected(gpu.error());
      auto profile=fs::OpenDirectory(Wide(entry->root)); if(!profile) return std::unexpected(profile.error());
      auto safe=ValidateWritableRoot(*profile); if(!safe) return std::unexpected(safe.error());
      // OPEN_EXISTING only: a missing/unsafe lock must not be repaired by Check.
      auto writer=fs::AcquireWriterLock(*profile,true); if(!writer) return std::unexpected(writer.error());
      const auto pending=Native(profile->path()+L"\\pending-operation.dat");
      if(GetFileAttributesW(pending.c_str())!=INVALID_FILE_ATTRIBUTES || GetLastError()!=ERROR_FILE_NOT_FOUND)
        return std::unexpected(L"An unfinished profile operation needs review before launch");
      auto others=p;
      std::erase_if(others.library.entries,[&](const auto &e) { return e.id==entry->id; });
      auto admission=RegisterManagedProfile(others,profile->path(),entry->label,store.directory());
      if(!admission) return std::unexpected(admission.error());
      if(admission->library.entries.back().id!=entry->id)
        return std::unexpected(L"Selected profile marker identity changed");
      auto build_root=fs::OpenDirectory(r.build_root); if(!build_root) return std::unexpected(build_root.error());
      auto game=fs::OpenDirectory(r.game_root); if(!game) return std::unexpected(game.error());
      for(const auto *root:{&*profile,&*build_root,&*game}) {
        auto distinct=fs::CompareDisjoint(*root,store.directory());
        if(!distinct) return std::unexpected(distinct.error());
      }
      auto distinct=fs::CompareDisjoint(*build_root,*game); if(!distinct) return std::unexpected(distinct.error());
      // Match Settings' all-library overlap admission using the draft roots.
      std::vector<fs::DirectoryGuard> library_roots;
      for(const auto &registered:p.library.entries) {
        auto root=fs::OpenDirectory(Wide(registered.root)); if(!root) return std::unexpected(root.error());
        for(const auto *immutable:{&*build_root,&*game}) {
          auto separate=fs::CompareDisjoint(*root,*immutable); if(!separate) return std::unexpected(separate.error());
        }
        library_roots.push_back(std::move(*root));
      }
      auto user=fs::OpenDirectory(profile->path()+L"\\user");
      if(!user) return std::unexpected(SupportError(L"user",user.error()));
      auto support=InspectSupportDirectories(*profile); if(!support) return std::unexpected(support.error());
      const auto &sessions=*support->directories[3];
      auto history=InspectSessionHistory(sessions.path(),1023);
      if(!history) return std::unexpected(SessionProblemText(history.error(),
          L"Session history capacity reached; preserve/archive before launch",
          L"An unfinished session needs review before launch"));
      const auto ignored_sessions_notice=IgnoredSessionFilesNotice(*history);
      auto name=ReadDisplayName(*profile); if(!name) return std::unexpected(name.error());
      auto source=ValidateSaveTreeForSnapshot(*user,
          sessions.path()+L"\\11111111111111111111111111111111\\before-user");
      if(!source) return std::unexpected(source.error());
      auto build=VerifyBuild(*build_root); if(!build) return std::unexpected(build.error());
      if(support->directories[0]) {
        auto existing_cache=InspectExistingCache(*support->directories[0],build->fingerprint());
        if(!existing_cache) return std::unexpected(existing_cache.error());
      }
      auto verified_game=VerifySelectedGame(*game); if(!verified_game) return std::unexpected(verified_game.error());
      std::wstring admission_notice;
      auto capability=AdmitCapabilities(p,*build_root,*build,*verified_game,store.directory(),&admission_notice);
      if(!capability) return std::unexpected(capability.error());
      if(capability->owner_admitted) support_notice+=L" Owner-admitted build (owner list), not a tested build.";
      if(capability->ticket_granted)
        support_notice+=L" "+std::wstring(kTicketGrantNotice.begin(),kTicketGrantNotice.end());
      uint64_t expires=0;
#ifndef MCLA_LAUNCHER_CONTROLLER_TESTING
      // Synthetic controller builds use their existing fake-host exemption.
      // Production eligibility verifies signatures without cache publication.
      const auto host=std::find_if(build->files().begin(),build->files().end(),[](const auto &file) { return file.name==L"mcla.exe"; });
      if(host==build->files().end()) return std::unexpected(L"Verified build has no host");
      auto lease=mcla::lease::CheckBuildLease(*build_root,host->sha256,false,false,true);
      if(!lease) return std::unexpected(lease.error());
      expires=lease->expires_utc;
#endif
      if(support->missing()) support_notice=L" Missing support folders will be recreated on START GAME. Existing files are not restored or replaced.";
      support_notice+=admission_notice;
      support_notice+=WineAncestorNotice();
      support_notice+=ignored_sessions_notice;
      return expires;
    } catch(const std::exception &) {
      return std::unexpected(L"Read-only launch inspection failed; no launch or repair was attempted");
    }
  }

  std::expected<void,std::wstring> VerifyRoots(const UiRequest &r) {
    auto build_root=fs::OpenDirectory(r.build_root); if(!build_root) return std::unexpected(build_root.error());
    auto game_root=fs::OpenDirectory(r.game_root); if(!game_root) return std::unexpected(game_root.error());
    auto separate=fs::CompareDisjoint(*build_root,*game_root); if(!separate) return separate;
    auto build=VerifyBuild(*build_root); if(!build) return std::unexpected(build.error());
    auto game=VerifySelectedGame(*game_root); if(!game) return std::unexpected(game.error());
    const auto hash=build->fingerprint();
    status=L"Integrity verified (not gameplay PASS). Build SHA256: "+std::wstring(hash.begin(),hash.end())+
        L". Supported game revision verified. Nothing saved or launched; Play verifies again.";
    return {};
  }

  std::expected<void,std::wstring> Settings(const UiRequest &r) {
    auto p=store.preferences();
    p.build_root=U16(r.build_root); p.game_root=U16(r.game_root); p.gpu_name=U16(r.gpu_name);
    p.render_target=r.render_target; p.vsync=r.vsync; p.fullscreen=r.fullscreen; p.timing=r.timing;
    if(!p.vsync) return std::unexpected(L"VSync Off changes guest vblank timing in this SDK and is not validated. Enable VSync for the stock preset.");
    if(!ValidPreferences(p)) return std::unexpected(L"Settings contain an invalid path, GPU name or render target");
    // Revalidate all physical roots even if a save is not selected yet.
    std::vector<fs::DirectoryGuard> roots;
    for(const auto &path:{p.build_root,p.game_root}) if(!path.empty()) {
      auto dir=fs::OpenDirectory(Wide(path)); if(!dir) return std::unexpected(dir.error());
      auto distinct=fs::CompareDisjoint(*dir,store.directory()); if(!distinct) return std::unexpected(distinct.error());
      for(const auto &other:roots) { auto d=fs::CompareDisjoint(*dir,other); if(!d) return std::unexpected(d.error()); }
      roots.push_back(std::move(*dir));
    }
    for(const auto &entry:p.library.entries) {
      auto dir=fs::OpenDirectory(Wide(entry.root)); if(!dir) return std::unexpected(dir.error());
      for(const auto &other:roots) { auto d=fs::CompareDisjoint(*dir,other); if(!d) return std::unexpected(d.error()); }
    }
    if(!r.gpu_name.empty()) { auto gpu=ResolveAdapter(r.gpu_name); if(!gpu) return std::unexpected(gpu.error()); }
    return store.Save(p);
  }

  std::expected<void,std::wstring> Register(std::wstring_view path,std::wstring_view label) {
    auto next=RegisterManagedProfile(store.preferences(),path,U16(label),store.directory());
    if(!next) return std::unexpected(next.error());
    return store.Save(*next);
  }
  std::expected<void,std::wstring> Import(const UiRequest &r) {
    const std::filesystem::path source_path(r.legacy_source_root);
    if(source_path.filename()!=L"user") return std::unexpected(L"Choose the old portable bundle's user folder, not one .sav file");
    auto source=fs::OpenDirectory(source_path.wstring()); if(!source) return std::unexpected(source.error());
    auto legacy=fs::OpenDirectory(source_path.parent_path().wstring()); if(!legacy) return std::unexpected(legacy.error());
    auto safe=ValidateWritableRoot(*legacy); if(!safe) return std::unexpected(safe.error());
    auto identity=fs::ReadFile(*legacy,L"bundle-id.txt",128); if(!identity) return std::unexpected(L"Legacy bundle identity missing; source not adopted");
    auto manifest=fs::ReadFile(*legacy,L"bundle-manifest.json",1024*1024); if(!manifest) return std::unexpected(L"Legacy bundle manifest missing; source not adopted");
    LegacyLock lock;
    lock.handle=CreateFileW(Native(legacy->path()+L"\\bundle.lock").c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,
        OPEN_ALWAYS,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(lock.handle==INVALID_HANDLE_VALUE) return std::unexpected(L"Old bundle is busy. Close its game/launcher before importing");
    BY_HANDLE_FILE_INFORMATION info{};
    if(!GetFileInformationByHandle(lock.handle,&info) || info.nNumberOfLinks!=1 ||
       (info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))
      return std::unexpected(L"Unsafe legacy bundle lock");
    // Re-read immutable metadata after acquiring the legacy launcher's lock.
    identity=fs::ReadFile(*legacy,L"bundle-id.txt",128);
    manifest=fs::ReadFile(*legacy,L"bundle-manifest.json",1024*1024);
    if(!identity || !manifest) return std::unexpected(L"Legacy metadata became unreadable");
    auto legacy_id=ValidateLegacyMetadata(std::string(identity->begin(),identity->end()),std::string(manifest->begin(),manifest->end()));
    if(!legacy_id) return std::unexpected(L"Unrecognized legacy metadata: "+std::wstring(legacy_id.error().begin(),legacy_id.error().end()));
    auto save_dir=fs::OpenDirectory(source->path()+L"\\B13EBABEBABEBABE\\545407F8\\00000001\\mc4.sav");
    auto header_dir=fs::OpenDirectory(source->path()+L"\\B13EBABEBABEBABE\\545407F8\\Headers\\00000001");
    if(!save_dir || !header_dir) return std::unexpected(L"Legacy source lacks the complete expected save/header pair");
    auto save=fs::ReadFile(*save_dir,L"mc4.sav",64*1024*1024);
    auto header=fs::ReadFile(*header_dir,L"mc4.sav.header",1024*1024);
    if(!save || !header || save->empty() || header->empty()) return std::unexpected(L"Legacy save/header pair is missing, empty or unsafe");
    // Protect the entire source bundle before creating any destination child.
    auto protected_preferences=store.preferences();
    auto source_id=UniqueId(); if(!source_id) return std::unexpected(source_id.error());
    protected_preferences.library.entries.push_back({std::string(source_id->begin(),source_id->end()),
        u"Import source (temporary guard)",U16(legacy->path()),Layout::LegacyBundleUserReadOnlyV1});
    auto entry=CreateImportProfile(protected_preferences,r.profile_root,U16(r.profile_label),store.directory());
    if(!entry) return std::unexpected(entry.error());
    auto profile=fs::OpenDirectory(Wide(entry->root)); if(!profile) return std::unexpected(profile.error());
    auto writer=fs::AcquireWriterLock(*profile); if(!writer) return std::unexpected(writer.error());
    auto distinct=fs::CompareDisjoint(*profile,*legacy); if(!distinct) return std::unexpected(distinct.error());
    const auto final=Native(profile->path()+L"\\managed-profile.dat");
    const auto pending=Native(profile->path()+L"\\import-in-progress.dat");
    auto user=fs::OpenDirectory(profile->path()+L"\\user"); if(!user) return std::unexpected(user.error());
    auto copied=CopySaveTree(*source,*user); if(!copied) return std::unexpected(copied.error()+L"; incomplete new profile: "+profile->path());
    auto saved=Text(*profile,L"import-receipt.txt",*copied); if(!saved) return saved;
    saved=fs::AtomicWrite(*profile,L"import-source-manifest.json",*manifest); if(!saved) return saved;
    saved=Text(*profile,L"import-source.txt","MCLA-LEGACY-IMPORT-V1\nbundle "+*legacy_id+"\nsource "+Utf8(source->path())+"\n"); if(!saved) return saved;
    if(!MoveFileExW(pending.c_str(),final.c_str(),MOVEFILE_WRITE_THROUGH)) return std::unexpected(L"Cannot complete import; original unchanged");
    return Register(profile->path(),r.profile_label);
  }

  std::expected<void,std::wstring> Start();
  std::expected<void,std::wstring> Poll();
  std::expected<void,std::wstring> Branch(const UiRequest &r,bool restore) {
    const auto &prefs=store.preferences();
    const auto *selected=Selected(prefs);
    if(!selected || selected->layout!=Layout::ManagedExternalV1) return std::unexpected(L"Select the managed source profile first");
    auto original=fs::OpenDirectory(Wide(selected->root)); if(!original) return std::unexpected(original.error());
    auto safe=ValidateWritableRoot(*original); if(!safe) return safe;
    auto lock=fs::AcquireWriterLock(*original); if(!lock) return std::unexpected(lock.error());
    auto others=prefs;
    std::erase_if(others.library.entries,[&](const auto &entry){return entry.id==selected->id;});
    auto admitted=RegisterManagedProfile(others,original->path(),selected->label,store.directory());
    if(!admitted || admitted->library.entries.back().id!=selected->id)
      return std::unexpected(L"Source profile marker identity/layout is invalid");
    std::wstring source_path=original->path()+L"\\user";
    std::optional<std::string> expected_snapshot;
    std::optional<fs::DirectoryGuard> archive_guard;
    if(restore) {
      auto snapshot=fs::OpenDirectory(r.legacy_source_root); if(!snapshot) return std::unexpected(snapshot.error());
      const auto relative=std::filesystem::path(snapshot->path()).lexically_relative(std::filesystem::path(original->path()));
      std::vector<std::wstring> parts;
      for(const auto &part:relative) parts.push_back(part.wstring());
      if(parts.size()!=3 || (parts[0]!=L"sessions" && parts[0]!=L"backups") ||
         (parts[2]!=L"before-user" && parts[2]!=L"after-user"))
        return std::unexpected(L"Choose before-user or after-user from this selected profile's session/rename archive");
      const auto id=parts[0]==L"backups" && parts[1].starts_with(L"rename-") ? parts[1].substr(7):parts[1];
      if(!ValidOpaqueId(Utf8(id)) || (parts[0]==L"backups" && !parts[1].starts_with(L"rename-")))
        return std::unexpected(L"Snapshot archive identity is invalid");
      auto archive=fs::OpenDirectory(std::filesystem::path(snapshot->path()).parent_path().wstring());
      if(!archive) return std::unexpected(archive.error());
      auto manifest=fs::ReadFile(*archive,parts[2]==L"before-user"?L"before-snapshot.txt":L"after-snapshot.txt",32*1024*1024);
      if(!manifest) return std::unexpected(L"Snapshot has no complete inventory receipt; not eligible for restore");
      expected_snapshot=std::string(manifest->begin(),manifest->end());
      if(!expected_snapshot->starts_with("MCLA-SAVE-SNAPSHOT-V1\n")) return std::unexpected(L"Unknown snapshot receipt version");
      source_path=snapshot->path(); archive_guard.emplace(std::move(*archive));
    } else {
      const auto pending=original->path()+L"\\pending-operation.dat";
      if(GetFileAttributesW(Native(pending).c_str())!=INVALID_FILE_ATTRIBUTES || GetLastError()!=ERROR_FILE_NOT_FOUND)
        return std::unexpected(L"Source has an unfinished operation. Restore a verified snapshot instead of copying uncertain live data");
      auto sessions=fs::OpenDirectory(original->path()+L"\\sessions"); if(!sessions) return std::unexpected(sessions.error());
      auto history=InspectSessionHistory(sessions->path(),1024);
      if(!history) return std::unexpected(SessionProblemText(history.error(),
          L"Source session history exceeds bound",
          L"Source has an unfinished session. Choose a verified snapshot for recovery"));
    }
    auto source=fs::OpenDirectory(source_path); if(!source) return std::unexpected(source.error());
    auto entry=CreateImportProfile(prefs,r.profile_root,U16(r.profile_label),store.directory()); if(!entry) return std::unexpected(entry.error());
    auto target=fs::OpenDirectory(Wide(entry->root)); if(!target) return std::unexpected(target.error());
    auto target_lock=fs::AcquireWriterLock(*target); if(!target_lock) return std::unexpected(target_lock.error());
    auto user=fs::OpenDirectory(target->path()+L"\\user"); if(!user) return std::unexpected(user.error());
    auto copied=CopySaveTree(*source,*user); if(!copied) return std::unexpected(copied.error());
    if(expected_snapshot && *copied!=*expected_snapshot)
      return std::unexpected(L"Snapshot content differs from its archived receipt. Original and incomplete new branch preserved: "+target->path());
    auto written=Text(*target,L"import-receipt.txt",*copied); if(!written) return written;
    written=Text(*target,L"branch-receipt.txt",std::string("MCLA-PROFILE-BRANCH-V1\nmode ")+(restore?"restore":"duplicate")+
        "\nsource-profile "+selected->id+"\nnew-profile "+entry->id+"\nsource "+Utf8(source->path())+"\n"); if(!written) return written;
    if(!MoveFileExW(Native(target->path()+L"\\import-in-progress.dat").c_str(),
        Native(target->path()+L"\\managed-profile.dat").c_str(),MOVEFILE_WRITE_THROUGH))
      return std::unexpected(L"Cannot complete new branch; original untouched and incomplete copy retained");
    return Register(target->path(),r.profile_label);
  }
  std::expected<void,std::wstring> RenameName(std::wstring_view name) {
    const auto value=Utf8(name);
    if(!mcla::portable::ValidLocalProfileName(value)) return std::unexpected(L"In-game name requires 1-15 ASCII letters, digits, spaces, _ or -, without edge spaces");
    const auto *entry=Selected(store.preferences()); if(!entry) return std::unexpected(L"Select a profile first");
    if(entry->layout!=Layout::ManagedExternalV1) return std::unexpected(L"Import the legacy profile before editing its in-game name");
    auto profile=fs::OpenDirectory(Wide(entry->root)); if(!profile) return std::unexpected(profile.error());
    auto safe=ValidateWritableRoot(*profile); if(!safe) return safe;
    auto lock=fs::AcquireWriterLock(*profile); if(!lock) return std::unexpected(lock.error());
    auto others=store.preferences();
    std::erase_if(others.library.entries,[&](const auto &e) { return e.id==entry->id; });
    auto admitted=RegisterManagedProfile(others,profile->path(),entry->label,store.directory());
    if(!admitted || admitted->library.entries.back().id!=entry->id)
      return std::unexpected(L"Selected profile identity/layout no longer matches the library");
    const auto pending=profile->path()+L"\\pending-operation.dat";
    if(GetFileAttributesW(Native(pending).c_str())!=INVALID_FILE_ATTRIBUTES || GetLastError()!=ERROR_FILE_NOT_FOUND)
      return std::unexpected(L"An unfinished profile operation needs review before renaming");
    auto sessions=fs::OpenDirectory(profile->path()+L"\\sessions"); if(!sessions) return std::unexpected(sessions.error());
    auto history=InspectSessionHistory(sessions->path(),1024);
    if(!history) return std::unexpected(SessionProblemText(history.error(),
        L"Session history exceeds bound; inspect before renaming",
        L"An unfinished session needs recovery before editing the in-game name"));
    auto old=ReadDisplayName(*profile); if(!old) return std::unexpected(old.error());
    if(*old==name) return {};
    auto user=fs::OpenDirectory(profile->path()+L"\\user"); if(!user) return std::unexpected(user.error());
    auto backups=fs::OpenDirectory(profile->path()+L"\\backups"); if(!backups) return std::unexpected(backups.error());
    size_t count=0;
    for(const auto &ignored:std::filesystem::directory_iterator(backups->path()))
      if(++count>=1024) return std::unexpected(L"Profile backup history capacity reached; archive explicitly");
    auto id=UniqueId(); if(!id) return std::unexpected(id.error());
    auto archive=NewDirectory(*backups,L"rename-"+*id); if(!archive) return std::unexpected(archive.error());
    auto before=NewDirectory(*archive,L"before-user"); if(!before) return std::unexpected(before.error());
    auto snapshot=CopySaveTree(*user,*before); if(!snapshot) return std::unexpected(snapshot.error());
    auto written=Text(*archive,L"before-snapshot.txt",*snapshot); if(!written) return written;
    written=Text(*profile,L"pending-operation.dat","rename\n"+Utf8(*id)+"\n"); if(!written) return written;
    const auto name_path=user->path()+L"\\B13EBABEBABEBABE";
    if(!CreateDirectoryW(Native(name_path).c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)
      return std::unexpected(L"Cannot prepare stable local profile directory; before-copy preserved");
    auto name_root=fs::OpenDirectory(name_path); if(!name_root) return std::unexpected(name_root.error());
    written=Text(*name_root,L"local-display-name.txt",value); if(!written) return written;
    auto after=NewDirectory(*archive,L"after-user"); if(!after) return std::unexpected(after.error());
    snapshot=CopySaveTree(*user,*after); if(!snapshot) return std::unexpected(snapshot.error());
    written=Text(*archive,L"after-snapshot.txt",*snapshot); if(!written) return written;
    written=Text(*archive,L"rename-receipt.txt","MCLA-PROFILE-NAME-V1\nprofile "+entry->id+"\nold "+Utf8(*old)+"\nnew "+value+"\n"); if(!written) return written;
    if(!MoveFileExW(Native(pending).c_str(),Native(archive->path()+L"\\completed.txt").c_str(),MOVEFILE_WRITE_THROUGH))
      return std::unexpected(L"Name changed, but completion receipt failed. Before/after archives preserved; inspect before continuing");
    return {};
  }
  UiState View() const {
    const auto &p=store.preferences();
    UiState ui;
    ui.collection_parent=CollectionParentHint();
    ui.library=p.library; ui.build_root=Wide(p.build_root); ui.game_root=Wide(p.game_root);
    // KI-051: a never-chosen GPU defaults to the only/largest adapter; a saved
    // name is kept even when that adapter disappeared (explicit empty in the UI).
    std::vector<AdapterInfo> inventory;
    for(const auto &a:adapters) inventory.push_back({a.name,a.dedicated_video_memory});
    ui.gpu_name=InitialGpuName(Wide(p.gpu_name),inventory); ui.render_target=p.render_target;
    ui.vsync=p.vsync; ui.fullscreen=p.fullscreen; ui.timing=p.timing; ui.running=session.has_value(); ui.status=status;
    ui.export_result=export_result;
    if(pending_report) { ui.report_folder=pending_report->folder; ui.report_prompt=pending_report->prompt; }
    if(session) {
      ui.readiness=LaunchReadiness::Running;
      ui.readiness_reason=L"Game session owns this profile";
    }
    if(const auto *entry=Selected(p)) {
      auto profile=fs::OpenDirectory(Wide(entry->root));
      if(profile) { auto name=ReadDisplayName(*profile); if(name) ui.in_game_name=*name; }
    }
    for(const auto &a:adapters) ui.gpu_names.push_back(a.name);
    return ui;
  }
};

std::expected<void,std::wstring> LauncherController::State::Start() {
  const auto &p=store.preferences();
  auto plan=MakeLaunchPlan(p.library,{p.build_root,p.game_root,p.timing});
  if(!plan) return std::unexpected(L"Launch plan invalid: explicitly select a managed profile and separate build/game roots");
  const auto *entry=Selected(p);
  auto profile=fs::OpenDirectory(Wide(entry->root)); if(!profile) return std::unexpected(profile.error());
  auto safe=ValidateWritableRoot(*profile); if(!safe) return safe;
  auto writer=fs::AcquireWriterLock(*profile,true); if(!writer) return std::unexpected(writer.error());
  const auto pending=profile->path()+L"\\pending-operation.dat";
  if(GetFileAttributesW(Native(pending).c_str())!=INVALID_FILE_ATTRIBUTES || GetLastError()!=ERROR_FILE_NOT_FOUND)
    return std::unexpected(L"An unfinished profile operation needs review; automatic launch blocked");
  // Re-register against a temporary list to validate the marker and physical
  // roots again without changing the saved library or selection.
  auto others=p;
  std::erase_if(others.library.entries,[&](const auto &e) { return e.id==entry->id; });
  auto admission=RegisterManagedProfile(others,profile->path(),entry->label,store.directory());
  if(!admission) return std::unexpected(admission.error());
  if(admission->library.entries.back().id!=entry->id) return std::unexpected(L"Selected profile marker identity changed");
  auto build_root=fs::OpenDirectory(Wide(p.build_root)); if(!build_root) return std::unexpected(build_root.error());
  auto game=fs::OpenDirectory(Wide(p.game_root)); if(!game) return std::unexpected(game.error());
  for(const auto *a:{&*profile,&*build_root,&*game}) {
    auto separate=fs::CompareDisjoint(*a,store.directory()); if(!separate) return separate;
  }
  auto separate=fs::CompareDisjoint(*profile,*build_root); if(!separate) return separate;
  separate=fs::CompareDisjoint(*profile,*game); if(!separate) return separate;
  separate=fs::CompareDisjoint(*build_root,*game); if(!separate) return separate;
  auto build=VerifyBuild(*build_root); if(!build) return std::unexpected(build.error());
#ifndef MCLA_LAUNCHER_CONTROLLER_TESTING
  // Before any new session/user snapshot or child. Synthetic controller tests
  // use fake executables; expiry itself has separate cryptographic/runtime tests.
  const auto host=std::find_if(build->files().begin(),build->files().end(),[](const auto &file) { return file.name==L"mcla.exe"; });
  if(host==build->files().end()) return std::unexpected(L"Verified build has no host");
  auto lease=mcla::lease::CheckBuildLease(*build_root,host->sha256);
  if(!lease) return std::unexpected(lease.error());
#endif
  auto verified_game=VerifySelectedGame(*game);
  if(!verified_game) return std::unexpected(verified_game.error());
  auto capability=AdmitCapabilities(p,*build_root,*build,*verified_game,store.directory());
  if(!capability) return std::unexpected(capability.error());
  const auto &target=capability->target;
  auto capability_record=SerializeCapabilities(*capability);
  if(!capability_record) return std::unexpected(L"Cannot encode the admitted capability plan");
  auto gpu=ResolveAdapter(Wide(p.gpu_name)); if(!gpu) return std::unexpected(gpu.error());
  auto user=fs::OpenDirectory(profile->path()+L"\\user");
  if(!user) return std::unexpected(SupportError(L"user",user.error()));
  auto support=InspectSupportDirectories(*profile); if(!support) return std::unexpected(support.error());
  auto &sessions=*support->directories[3];
  auto history=InspectSessionHistory(sessions.path(),1023);
  if(!history) return std::unexpected(SessionProblemText(history.error(),
      L"Session history capacity reached; preserve/archive explicitly before launching",
      L"An unfinished session needs review. No automatic rollback or new launch",true));
  std::wstring display_name=L"User";
  const auto profile_name_root=user->path()+L"\\B13EBABEBABEBABE";
  const auto name_path=profile_name_root+L"\\local-display-name.txt";
  const auto attrs=GetFileAttributesW(Native(name_path).c_str());
  if(attrs!=INVALID_FILE_ATTRIBUTES) {
    auto name_root=fs::OpenDirectory(profile_name_root); if(!name_root) return std::unexpected(name_root.error());
    auto bytes=fs::ReadFile(*name_root,L"local-display-name.txt",15); if(!bytes) return std::unexpected(bytes.error());
    std::string name(bytes->begin(),bytes->end());
    if(!mcla::portable::ValidLocalProfileName(name)) return std::unexpected(L"Stored in-game profile name is invalid; original retained");
    display_name.assign(name.begin(),name.end());
  } else if(GetLastError()!=ERROR_FILE_NOT_FOUND && GetLastError()!=ERROR_PATH_NOT_FOUND)
    return std::unexpected(L"Cannot inspect in-game profile name");
  auto id=UniqueId(); if(!id) return std::unexpected(id.error());
  // Reject known snapshot/cache obstructions before leaving a prepared session.
  // Actual copy and cache acquisition below still revalidate their own inputs.
  auto source=ValidateSaveTreeForSnapshot(*user,sessions.path()+L"\\"+*id+L"\\before-user");
  if(!source) return source;
  if(support->directories[0]) {
    auto existing_cache=InspectExistingCache(*support->directories[0],build->fingerprint());
    if(!existing_cache) return std::unexpected(existing_cache.error());
  }
  const bool recreated_support=support->missing();
  auto repaired=CreateMissingSupportDirectories(*profile,*writer,*support); if(!repaired) return repaired;
  auto directory=NewDirectory(sessions,*id); if(!directory) return std::unexpected(directory.error());
  auto state=Text(*directory,L"state.txt","prepared\n"); if(!state) return state;
  auto before=NewDirectory(*directory,L"before-user"); if(!before) return std::unexpected(before.error());
  auto snapshot=CopySaveTree(*user,*before); if(!snapshot) return std::unexpected(snapshot.error());
  auto receipt=Text(*directory,L"before-snapshot.txt",*snapshot); if(!receipt) return receipt;
  receipt=Text(*directory,L"capabilities.txt",*capability_record); if(!receipt) return receipt;
  auto config=Text(*directory,L"managed.toml",mcla::managed_config::kSentinel); if(!config) return config;
  auto diagnostics=NewDirectory(*support->directories[2],*id); if(!diagnostics) return std::unexpected(diagnostics.error());
  auto cache_path=support->directories[0]->path()+L"\\"+std::wstring(build->fingerprint().begin(),build->fingerprint().end());
  if(!CreateDirectoryW(Native(cache_path).c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)
    return std::unexpected(L"Cannot prepare build-specific cache");
  auto cache=fs::OpenDirectory(cache_path); if(!cache) return std::unexpected(cache.error());
  {
    // M10-003: seed this build's shader store from the other stores of this
    // installation (library profiles; local only, never blocks the launch).
    std::vector<std::wstring> store_roots;
    for(const auto &other:p.library.entries) store_roots.push_back(Wide(other.root));
    const auto seed=SeedShaderStore(*cache,store_roots,StoreSeedEnabled(store.directory()));
    const auto seed_line=shader_store::SummaryLine(seed);
    auto seed_receipt=Text(*directory,kStoreSeedFile,seed_line+"\n"); if(!seed_receipt) return seed_receipt;
    OutputDebugStringA(("MCLA launcher: "+seed_line+"\n").c_str());
  }
  const auto flag=[](std::wstring_view name,std::wstring_view value) { return L"--"+std::wstring(name)+L"="+std::wstring(value); };
  const auto boolean=[&](std::wstring_view name,bool value) { return flag(name,value?L"true":L"false"); };
  std::vector<std::wstring> args{
    flag(L"game_data_root",game->path()),flag(L"user_data_root",user->path()),
    flag(L"cache_root",cache->path()),flag(L"metadata_root",support->directories[5]->path()),
    flag(L"update_data_root",support->directories[6]->path()),flag(L"log_file",directory->path()+L"\\mcla.log"),
    flag(L"mcla_diagnostics_root",diagnostics->path()),flag(L"mcla_managed_launch_config",directory->path()+L"\\managed.toml"),
    // KI-097 (l122): the l122+ SDK selects by d3d12_adapter_luid and ignores
    // the index; the index stays only so an older build launched from this
    // launcher keeps its previous (index) behaviour.
    flag(L"local_user_display_name",display_name),flag(L"d3d12_adapter",std::to_wstring(gpu->index)),
    flag(L"d3d12_adapter_luid",[&] { const auto t=FormatAdapterLuid(gpu->luid); return std::wstring(t.begin(),t.end()); }()),
    flag(L"resolution_scale",std::to_wstring(target.scale)),
    flag(L"draw_resolution_scale_x",std::to_wstring(target.scale)),
    flag(L"draw_resolution_scale_y",std::to_wstring(target.scale)),
    boolean(L"vsync",capability->vsync),boolean(L"fullscreen",p.fullscreen),
    std::wstring(GpuBackendArgument(platform::RunningUnderWine())),L"--xam_user_signin_state=1",L"--input_backend=sdl",L"--mnk_mode=false",
    flag(L"video_mode_width",std::to_wstring(target.guest_width)),
    flag(L"video_mode_height",std::to_wstring(target.guest_height)),
    flag(L"video_mode_refresh_rate",std::to_wstring(capability->guest_refresh_hz)),
    L"--mcla_diagnostics_enabled=true",L"--mcla_crash_reporter_dialog=true"};
  for(const auto &argument:TimingLaunchArguments(*capability)) args.push_back(argument);
#ifdef MCLA_LAUNCHER_CONTROLLER_TESTING
  args.push_back(L"--mcla_launcher_fixture=true");
#endif
#ifdef MCLA_LAUNCHER_HOST_LIFECYCLE_TEST
  args.push_back(L"--mcla_lifecycle_probe=true");
  args.push_back(L"--mcla_crash_reporter_dialog=false");
#endif
  const auto build_hash=build->fingerprint();
  auto provenance=Text(*directory,L"launch-receipt.txt","MCLA-MANAGED-SESSION-V1\nprofile "+entry->id+
      "\nbuild "+build_hash+"\ngame "+verified_game->fingerprint()+"\ntiming "+std::string(capability->timing==TimingMode::Unlocked?kUnlockedTimingKey:kStockTimingKey)+"\ngpu "+Utf8(Wide(p.gpu_name))+
      "\nadapter "+std::to_string(gpu->index)+AdapterReceiptLines(*gpu)+"\nscale "+std::to_string(target.scale)+
      "\nrender_target "+std::to_string(target.width)+"x"+std::to_string(target.height)+
      "\nguest_mode "+std::to_string(target.guest_width)+"x"+std::to_string(target.guest_height)+
      "\nvsync "+std::to_string(capability->vsync)+"\nfullscreen "+std::to_string(p.fullscreen)+
      "\ncapability_policy "+std::to_string(kCapabilityPolicyVersion)+"\ncapability_record capabilities.txt\n");
  if(!provenance) return provenance;
  std::vector<fs::DirectoryGuard> children;
  const auto diagnostics_path=diagnostics->path();
  const report::Context report_context{build_hash,std::string(capability->timing==TimingMode::Unlocked?kUnlockedTimingKey:kStockTimingKey),
      std::to_string(target.width)+"x"+std::to_string(target.height),UtcSeconds()};
  for(auto &child:support->directories) children.push_back(std::move(*child));
  children.push_back(std::move(*before)); children.push_back(std::move(*diagnostics)); children.push_back(std::move(*cache));
  state=Text(*directory,L"state.txt","launching\n"); if(!state) return state;
  auto process=StartOwnedProcess(std::filesystem::path(build->path())/L"mcla.exe",args,directory->path());
  if(!process) return std::unexpected(process.error());
  // From here ownership cannot be lost on a failed receipt write.
  session.emplace(Session{std::move(*profile),std::move(*user),std::move(*directory),std::move(*build_root),
      std::move(*game),std::move(*writer),std::move(*build),std::move(*verified_game),std::move(children),entry->id,
      diagnostics_path,report_context,std::move(*process)});
  auto running=Text(session->directory,L"state.txt","running\npid "+std::to_string(session->process.ProcessId())+"\n");
  status=running?L"Game running. This profile is locked across builds. Closing this window leaves the game running.":
      L"Game running, but session receipt update failed. Profile lock remains held; finish the game normally.";
  if(recreated_support) status+=L" Missing support folders recreated; existing files were not replaced.";
  {
    // KI-050: name the Steam/SDL pass-through once per launch. The debugger
    // (Proton) log always gets the count; the status only when Steam set any.
    const auto passed=session->process.SteamPassThroughCount();
    const auto notice=L"Steam/SDL environment passed through: "+std::to_wstring(passed)+L" variables.";
    if(passed>0) status+=L" "+notice;
    OutputDebugStringW((L"MCLA launcher: "+notice+L"\n").c_str());
  }
  return {};
}

std::expected<void,std::wstring> LauncherController::State::Poll() {
  if(!session) return {};
  auto polled=session->process.Poll(); if(!polled) return std::unexpected(polled.error());
  if(!polled->exit_code || polled->active_job_processes!=0) return {};
  auto after=NewDirectory(session->directory,L"after-user");
  std::expected<void,std::wstring> result;
  if(!after) result=std::unexpected(after.error());
  else {
    auto snapshot=CopySaveTree(session->user,*after);
    if(!snapshot) result=std::unexpected(snapshot.error());
    else result=Text(session->directory,L"after-snapshot.txt",*snapshot);
  }
  if(result) result=Text(session->directory,L"state.txt","complete\nexit "+std::to_string(*polled->exit_code)+"\n");
  status=result?L"Session finished; before/after saves retained. Exit code "+std::to_wstring(*polled->exit_code)+L" (not a gameplay PASS).":
      L"Game stopped, but final snapshot failed. Session preserved for review; automatic relaunch blocked.";
  completion_failed=!result || *polled->exit_code!=0;
  // Post-session report prompt (M9-005): only this session's completed packages.
  pending_report.reset();
  auto packages=report::SessionPackages(PackageNames(session->diagnostics_path,L"live"),
                                        PackageNames(session->diagnostics_path,L"crash"));
  for(auto &package:packages) if(!package.crash) package.category=LiveCategory(session->diagnostics_path,package.name);
  if(!packages.empty()) {
    auto context=session->report_context;
    context.ended_utc=UtcSeconds(); context.exit_code=static_cast<int64_t>(*polled->exit_code);
    auto folder=fs::OpenDirectory(session->diagnostics_path);
    if(folder && Text(*folder,report::kReportFile,report::ReportText(context,packages)))
      pending_report=PendingReport{folder->path(),report::PromptText(packages)};
    else status+=L" Reports were recorded, but report.txt could not be written; use Open diagnostics.";
    if(!CompletePackageReports(session->diagnostics_path,packages,context))
      status+=L" Some report folders have no completed report.txt; answer in the session report.txt instead.";
  }
  session.reset();
  return result;
}

#ifdef MCLA_LAUNCHER_CONTROLLER_TESTING
void SetBuildTicketKeyForTest(std::vector<uint8_t> key) { TicketKeyForTest()=std::move(key); }
#endif
LauncherController::LauncherController(PreferenceStore store):state_(std::make_unique<State>(std::move(store))) {}
LauncherController::~LauncherController()=default;
bool LauncherController::running() const { return state_->session.has_value(); }
bool LauncherController::completion_failed() const { return state_->completion_failed; }
UiState LauncherController::Dispatch(UiAction action,const UiRequest &request) {
  auto &s=*state_;
  std::expected<void,std::wstring> result;
  uint64_t checked_expiry=0;
  const bool export_action=action==UiAction::ExportPrepare || action==UiAction::ExportConfirm || action==UiAction::ExportCancel;
  if(s.export_plan && !export_action) {
    s.status=L"Close the diagnostic preview before starting a game or changing profiles/settings."; return s.View();
  }
  if(s.session && action!=UiAction::Refresh && action!=UiAction::OpenSave && action!=UiAction::OpenDiagnostics) {
    s.status=L"Game session still owns this profile. Settings and profile changes are blocked."; return s.View();
  }
  switch(action) {
    case UiAction::ExportPrepare: result=s.PrepareExport(request); break;
    case UiAction::ExportConfirm: result=s.ConfirmExport(request); break;
    case UiAction::ExportCancel: s.CancelExport(); break;
    case UiAction::Refresh: result=s.Poll(); break;
    case UiAction::CheckLaunch: {
      std::wstring support_notice;
      auto checked=s.CheckLaunch(request,support_notice);
      if(!checked) result=std::unexpected(checked.error());
      else {
        checked_expiry=*checked;
        const auto description=CheckedSettingsDescription(request.render_target,request.timing);
        s.status=std::wstring(description.begin(),description.end())+support_notice;
      }
      break;
    }
    case UiAction::VerifyRoots: result=s.VerifyRoots(request); break;
    case UiAction::SaveSettings: result=s.Settings(request); if(result) s.status=L"Local settings saved outside the build."; break;
    case UiAction::SelectProfile: {
      auto next=SelectProfile(s.store.preferences().library,request.selected_profile_id);
      if(!next) { result=std::unexpected(L"Select a valid profile explicitly"); break; }
      auto p=s.store.preferences(); p.library=std::move(*next); result=s.store.Save(p);
      if(result) s.status=L"Profile selected. No saves copied, merged or created.";
      break;
    }
    case UiAction::RegisterManaged:
      result=s.Register(request.profile_root,request.profile_label);
      if(result) s.status=L"Existing managed profile registered. Select it explicitly before playing.";
      break;
    case UiAction::CreateProfile: {
      auto entry=CreateManagedProfile(s.store.preferences(),request.profile_root,U16(request.profile_label),s.store.directory());
      if(!entry) result=std::unexpected(entry.error());
      else result=s.Register(Wide(entry->root),request.profile_label);
      if(result) s.status=L"New empty profile created and registered. Select it explicitly.";
      break;
    }
    case UiAction::ImportLegacy:
      result=s.Import(request); if(result) s.status=L"Complete legacy user tree copied to a NEW profile; original retained. Select the new profile explicitly."; break;
    case UiAction::RenameLabel: {
      if(!ValidLabel(U16(request.profile_label))) { result=std::unexpected(L"Enter a valid library label"); break; }
      auto p=s.store.preferences();
      auto entry=std::find_if(p.library.entries.begin(),p.library.entries.end(),[&](const auto &e) { return e.id==p.library.selected_id; });
      if(entry==p.library.entries.end()) { result=std::unexpected(L"Select a profile first"); break; }
      entry->label=U16(request.profile_label); result=s.store.Save(p);
      if(result) s.status=L"Library label changed. Profile ID, XUID, save path and in-game name are unchanged.";
      break;
    }
    case UiAction::RenameInGameName:
      result=s.RenameName(request.in_game_name);
      if(result) s.status=L"In-game name saved with before/after archives. Save paths and XUID are unchanged.";
      break;
    case UiAction::DuplicateProfile: case UiAction::RestoreSnapshot:
      result=s.Branch(request,action==UiAction::RestoreSnapshot);
      if(result) s.status=L"New independent profile registered. Original unchanged; select the new profile explicitly to use it.";
      break;
    case UiAction::Play:
      result=s.Settings(request); if(result) result=s.Start(); break;
    case UiAction::OpenReportFolder: {
      if(!s.pending_report) { result=std::unexpected(L"No session reports are waiting"); break; }
      auto dir=fs::OpenDirectory(s.pending_report->folder);
      if(!dir) { result=std::unexpected(dir.error()); break; }
      s.pending_report.reset();
#ifndef MCLA_LAUNCHER_CONTROLLER_TESTING
      if(reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr,L"open",dir->path().c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
        result=std::unexpected(L"Cannot open the report folder");
#endif
      break;
    }
    case UiAction::OpenSave: case UiAction::OpenDiagnostics: {
      const auto *entry=Selected(s.store.preferences());
      if(!entry) { result=std::unexpected(L"No profile selected"); break; }
      auto dir=fs::OpenDirectory(Wide(entry->root)+(action==UiAction::OpenSave?L"\\user":L"\\diagnostics"));
      if(!dir) { result=std::unexpected(dir.error()); break; }
      if(reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr,L"open",dir->path().c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
        result=std::unexpected(L"Cannot open selected directory");
      break;
    }
  }
  if(result && (action==UiAction::CreateProfile || action==UiAction::ImportLegacy ||
      action==UiAction::DuplicateProfile || action==UiAction::RestoreSnapshot)) {
    try {
      auto remembered=s.RememberCollectionParent();
      if(!remembered) s.status+=L" Warning: profile operation succeeded, but the collection-folder hint was not saved. "+remembered.error();
    } catch(const std::exception &) {
      s.status+=L" Warning: profile operation succeeded, but the collection-folder hint could not be saved.";
    }
  }
  if(!result) s.status=result.error();
  if(export_action) {
    if(!result) {
      s.CancelExport(); s.export_result.complete=false; s.export_result.status=result.error();
    }
    if(action!=UiAction::ExportCancel) s.status=s.export_result.status;
  }
  auto view=s.View();
  if(action==UiAction::CheckLaunch && !s.session) {
    view.readiness=result?LaunchReadiness::Ready:LaunchReadiness::Blocked;
    view.readiness_reason=s.status;
    view.eligibility_expires_utc=result?checked_expiry:0;
  }
  if(action==UiAction::VerifyRoots) {
    view.verification_failed=!result;
    // Read-only verification must not erase unsaved form edits or persist them.
    view.build_root=request.build_root; view.game_root=request.game_root;
    view.gpu_name=request.gpu_name; view.render_target=request.render_target;
    view.vsync=request.vsync; view.fullscreen=request.fullscreen; view.timing=request.timing;
    view.in_game_name=request.in_game_name;
  }
  return view;
}
}
