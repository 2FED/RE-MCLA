#include "mcla_launcher_controller_win.h"
#include "mcla_launcher_build_win.h"
#include "mcla_launcher_capabilities.h"
#include "mcla_managed_config_policy.h"
#include "mcla_diagnostic_trigger.h"
#include "mcla_session_report.h"
#include "mcla_host_platform_win.h"
#include "mcla_launcher_gpu_policy.h"
#include "mcla_launcher_process_win.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#include "mcla_test_owned_temp_win.h"

#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#if !defined(MCLA_LAUNCHER_CONTROLLER_TESTING)
#error This synthetic integration fixture requires the nonshipping controller test seam.
#endif

namespace {
using namespace mcla::launcher;
unsigned checks = 0, failures = 0;
void Check(bool pass, const char *label) {
  ++checks;
  if (!pass) { ++failures; std::cerr << "FAIL " << label << '\n'; }
}
std::u16string U16(const std::filesystem::path &p) { return p.u16string(); }
bool NewFile(const std::filesystem::path &path, std::string_view contents) {
  HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
      FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return false;
  DWORD written = 0;
  const bool result = WriteFile(file, contents.data(), static_cast<DWORD>(contents.size()), &written, nullptr) &&
      written == contents.size() && FlushFileBuffers(file);
  CloseHandle(file);
  return result;
}
std::string Read(const std::filesystem::path &path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}
std::map<std::string,std::string> RecordFields(std::string_view text,std::string_view magic) {
  if(!text.starts_with(magic) || text.empty() || text.back()!='\n') return {};
  text.remove_prefix(magic.size());
  std::map<std::string,std::string> result;
  while(!text.empty()) {
    const auto end=text.find('\n'), space=text.find(' ');
    if(end==text.npos || space==text.npos || space==0 || space>=end ||
        !result.emplace(text.substr(0,space),text.substr(space+1,end-space-1)).second) return {};
    text.remove_prefix(end+1);
  }
  return result;
}
std::expected<std::string, std::wstring> HashFile(const std::filesystem::path &path) {
  BCRYPT_ALG_HANDLE algorithm = nullptr;
  BCRYPT_HASH_HANDLE hash = nullptr;
  if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
    return std::unexpected(L"fixture hash algorithm failed");
  if (BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0) < 0) {
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return std::unexpected(L"fixture hash allocation failed");
  }
  std::ifstream input(path, std::ios::binary);
  std::array<unsigned char, 65536> buffer{};
  bool good = input.is_open();
  uint64_t count = 0;
  while (good && input) {
    input.read(reinterpret_cast<char *>(buffer.data()), buffer.size());
    const auto read = input.gcount();
    count += static_cast<uint64_t>(read);
    if (count > 128ull * 1024 * 1024 || (read && BCryptHashData(hash, buffer.data(), static_cast<ULONG>(read), 0) < 0))
      good = false;
  }
  good &= input.eof();
  std::array<unsigned char, 32> digest{};
  good &= BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) >= 0;
  BCryptDestroyHash(hash);
  BCryptCloseAlgorithmProvider(algorithm, 0);
  if (!good) return std::unexpected(L"fixture executable hashing failed");
  std::string output;
  for (const auto byte : digest) { output += "0123456789ABCDEF"[byte >> 4]; output += "0123456789ABCDEF"[byte & 15]; }
  return output;
}

// Ephemeral RSA-2048 fixture key for synthetic build tickets (M9-005). It
// never reaches disk, the network or production; the real key is not used.
struct FixtureSigner {
  BCRYPT_ALG_HANDLE algorithm = nullptr;
  BCRYPT_KEY_HANDLE key = nullptr;
  std::vector<uint8_t> public_blob;
  FixtureSigner() {
    ULONG length = 0;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_RSA_ALGORITHM, nullptr, 0) < 0 ||
        BCryptGenerateKeyPair(algorithm, &key, 2048, 0) < 0 || BCryptFinalizeKeyPair(key, 0) < 0 ||
        BCryptExportKey(key, nullptr, BCRYPT_RSAPUBLIC_BLOB, nullptr, 0, &length, 0) < 0) return;
    public_blob.resize(length);
    if (BCryptExportKey(key, nullptr, BCRYPT_RSAPUBLIC_BLOB, public_blob.data(), length, &length, 0) < 0)
      public_blob.clear();
  }
  ~FixtureSigner() {
    if (key) BCryptDestroyKey(key);
    if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
  }
  FixtureSigner(const FixtureSigner &) = delete;
  FixtureSigner &operator=(const FixtureSigner &) = delete;
  std::string Sign(std::string_view payload) const {
    BCRYPT_ALG_HANDLE sha = nullptr;
    std::array<unsigned char, 32> digest{};
    if (BCryptOpenAlgorithmProvider(&sha, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return {};
    const bool hashed = BCryptHash(sha, nullptr, 0, reinterpret_cast<PUCHAR>(const_cast<char *>(payload.data())),
        static_cast<ULONG>(payload.size()), digest.data(), static_cast<ULONG>(digest.size())) >= 0;
    BCryptCloseAlgorithmProvider(sha, 0);
    BCRYPT_PKCS1_PADDING_INFO padding{BCRYPT_SHA256_ALGORITHM};
    std::array<unsigned char, 256> signature{};
    ULONG length = 0;
    if (!hashed || BCryptSignHash(key, &padding, digest.data(), static_cast<ULONG>(digest.size()), signature.data(),
        static_cast<ULONG>(signature.size()), &length, BCRYPT_PAD_PKCS1) < 0 || length != signature.size()) return {};
    std::string envelope(payload);
    envelope += "--SIGNATURE--\n";
    for (const auto byte : signature) { envelope += "0123456789ABCDEF"[byte >> 4]; envelope += "0123456789ABCDEF"[byte & 15]; }
    return envelope + '\n';
  }
};

// The copied fixture executable is not an MCLA host. It accepts only the
// controller's nonshipping switch, validates routing, writes a harmless marker
// in its synthetic user tree, then waits for an explicit fixture-owned signal.
int FakeChild(int argc, wchar_t **argv) {
  std::map<std::wstring, std::wstring> args;
  for (int i = 1; i < argc; ++i) {
    std::wstring_view arg(argv[i]);
    const auto equals = arg.find(L'=');
    if (!arg.starts_with(L"--") || equals == arg.npos ||
        !args.emplace(arg.substr(2, equals - 2), arg.substr(equals + 1)).second) return 81;
  }
  if (args[L"mcla_launcher_fixture"] != L"true") return 82;
  const auto path = [&](const wchar_t *name) { return std::filesystem::path(args[name]); };
  const auto sentinel = path(L"mcla_managed_launch_config");
  const mcla::managed_config::RequiredPaths roots{U16(path(L"game_data_root")), U16(path(L"user_data_root")),
      U16(path(L"cache_root")), U16(path(L"update_data_root")), U16(path(L"metadata_root")),
      U16(path(L"log_file")), U16(path(L"mcla_diagnostics_root"))};
  if (mcla::managed_config::Validate(U16(sentinel), roots)) return 83;
  HANDLE pin = CreateFileW(sentinel.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
      FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
  if (pin == INVALID_HANDLE_VALUE) return 84;
  std::array<char, mcla::managed_config::kSentinel.size() + 1> bytes{};
  DWORD count = 0;
  const bool valid_sentinel = ReadFile(pin, bytes.data(), static_cast<DWORD>(bytes.size()), &count, nullptr) &&
      mcla::managed_config::IsSentinel({bytes.data(), count});
  const auto finish = [&] (int code) { CloseHandle(pin); return code; };
  if (!valid_sentinel) return finish(85);
  const auto cwd = std::filesystem::current_path();
  if (cwd != sentinel.parent_path() || path(L"log_file").parent_path() != cwd) return finish(86);
  const auto profile = cwd.parent_path().parent_path();
  if (cwd.parent_path().filename() != L"sessions" ||
      path(L"user_data_root") != profile / L"user" ||
      path(L"cache_root").parent_path() != profile / L"cache" ||
      path(L"metadata_root") != profile / L"metadata" ||
      path(L"update_data_root") != profile / L"metadata/update" ||
      path(L"mcla_diagnostics_root").parent_path() != profile / L"diagnostics") return finish(92);
  const std::array<std::wstring_view, 11> allowed{L"APPDATA", L"HOMEDRIVE", L"HOMEPATH", L"LOCALAPPDATA",
      L"PATH", L"ProgramData", L"SystemRoot", L"TEMP", L"TMP", L"USERPROFILE", L"WINDIR"};
  // KI-050/KI-053 fixture: SteamDeck reaches the child only through the
  // launcher's Wine pass-through (the matrix forces Wine and sets it).
  const bool proton = GetEnvironmentVariableW(L"SteamDeck", nullptr, 0) != 0;
  wchar_t *environment = GetEnvironmentStringsW();
  if (!environment) return finish(87);
  bool safe = true;
  for (const wchar_t *entry = environment; *entry; entry += wcslen(entry) + 1) {
    const std::wstring_view text(entry);
    const auto key = text.substr(0, text.find(L'='));
    bool known = false;
    for (const auto name : allowed) known |= name == key;
    if (proton) for (const auto name : SteamPassThroughNames()) known |= name == key;
    safe &= known;
  }
  FreeEnvironmentStringsW(environment);
  if (!safe) return finish(88);
  if (proton) {
    std::array<wchar_t, 256> value{};
    const DWORD length = GetEnvironmentVariableW(L"SDL_GAMECONTROLLERCONFIG", value.data(), static_cast<DWORD>(value.size()));
    if (std::wstring_view(value.data(), length) != L"fixture,Steam Virtual Gamepad,platform:Windows=x," ||
        GetEnvironmentVariableW(L"SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD", value.data(),
                                static_cast<DWORD>(value.size())) != 1 || value[0] != L'1') return finish(98);
  }
  // KI-097 (l122): the process-independent LUID travels next to the index.
  if (args[L"d3d12_adapter"] != L"0" || args[L"d3d12_adapter_luid"] != L"00000000:0000F1F1" ||
      args[L"resolution_scale"] != L"2" ||
      args[L"draw_resolution_scale_x"] != L"2" || args[L"draw_resolution_scale_y"] != L"2" ||
      args[L"video_mode_width"] != L"1280" || args[L"video_mode_height"] != L"720" ||
      args[L"vsync"] != L"true" || args[L"fullscreen"] != L"false" ||
      args[L"gpu_backend"] != L"d3d12") return finish(89);
  // Exact ordered command line with session-specific root values masked, so
  // the parent can compare a Windows and a Proton launch argument by argument.
  std::string ordered;
  for (int i = 1; i < argc; ++i) {
    const std::wstring_view arg(argv[i]);
    const auto key = arg.substr(2, arg.find(L'=') - 2);
    const bool root = key.ends_with(L"_root") || key == L"log_file" || key == L"mcla_managed_launch_config";
    const auto shown = root ? std::wstring(arg.substr(0, arg.find(L'=') + 1)) + L"<path>" : std::wstring(arg);
    for (const wchar_t c : shown) ordered += c < 0x80 ? static_cast<char>(c) : '?';
    ordered += '\n';
  }
  if (!NewFile(cwd / L"fixture-args.txt", ordered)) return finish(99);
  // Stock (30 FPS) emits no vblank override: the exact stock command line.
  // Only the M9-005 ticket-grant fixture runs Unlocked; its record says so.
  const bool unlocked = args.contains(L"mcla_guest_vblank_hz");
  if (unlocked && args[L"mcla_guest_vblank_hz"] != L"240") return finish(95);
  const auto caps=RecordFields(Read(cwd/L"capabilities.txt"),"MCLA-LAUNCHER-CAPABILITIES-V1\n");
  const auto receipt=RecordFields(Read(cwd/L"launch-receipt.txt"),"MCLA-MANAGED-SESSION-V1\n");
  const auto field=[&](std::string key,std::string value) {
    const auto found=caps.find(key); return found!=caps.end() && found->second==value;
  };
  if(caps.size()!=(unlocked?19u:17u) || !field("timing",unlocked?"unlocked":"stock") || !field("vsync","on") ||
      (unlocked && (!field("guest_vblank_hz","240") || !field("admission","ticket-grant"))) ||
      !field("guest_refresh_hz","60") || args[L"video_mode_refresh_rate"]!=L"60" ||
      !field("render_target","2560x1440") || !field("guest_mode","1280x720") ||
      !field("draw_scale","2x2") || !field("host_state_observed","false") ||
      !field("fps_measured","false") || !field("settings_scope","resolved-launch-arguments") ||
      !receipt.contains("build") || !receipt.contains("game") ||
      receipt.find("adapter")==receipt.end() || receipt.at("adapter")!="0" ||
      receipt.find("adapter_luid")==receipt.end() || receipt.at("adapter_luid")!="00000000:0000F1F1" ||
      receipt.find("adapter_vendor")==receipt.end() || receipt.at("adapter_vendor")!="0x10DE" ||
      receipt.find("adapter_device")==receipt.end() || receipt.at("adapter_device")!="0x2D59" ||
      !field("build",receipt.at("build")) || !field("game",receipt.at("game"))) return finish(94);
  // One completed F10-style package without a manifest (pre-M9-010), one
  // completed wheel-L2 package (M9-010) and one unfinished package.
  const auto live = path(L"mcla_diagnostics_root") / L"live";
  if (!CreateDirectoryW(live.c_str(), nullptr) ||
      !CreateDirectoryW((live / L"live-fixture-1").c_str(), nullptr) ||
      !CreateDirectoryW((live / L"live-fixture-2.partial").c_str(), nullptr) ||
      !CreateDirectoryW((live / L"live-fixture-3").c_str(), nullptr) ||
      !NewFile(live / L"live-fixture-3" / L"manifest.json",
               "{\n  \"kind\": \"live\",\n  \"reason\": \"wheel-l2\",\n"
               "  \"trigger\": {\"category\": \"wheel\", \"source\": \"wheel-l2\"}\n}\n")) return finish(96);
  // Per-package report.txt: package 3 as the game writes it (pending line),
  // package 4 already answered by the tester, package 1 without one.
  mcla::diagnostics::PackageReportFacts facts;
  facts.package = "live-fixture-3"; facts.kind = "live"; facts.category = "wheel";
  facts.source = "wheel-l2"; facts.wheel = "unknown";
  if (!NewFile(live / L"live-fixture-3" / L"report.txt", mcla::diagnostics::BuildPackageReportText(facts)) ||
      !CreateDirectoryW((live / L"live-fixture-4").c_str(), nullptr) ||
      !NewFile(live / L"live-fixture-4" / L"report.txt", "TESTER ANSWERS KEPT\n")) return finish(97);
  if (!NewFile(path(L"user_data_root") / L"fixture-save.bin", "FIXTURE_SAVE_ONLY\n") ||
      !NewFile(cwd / L"fixture-ready.txt", "ROOTS_ENV_SETTINGS_SENTINEL_PASS\n")) return finish(90);
  const auto started = GetTickCount64();
  do {
    if (Read(cwd / L"finish.signal") == "FINISH_FIXTURE\n") return finish(0);
    Sleep(5);
  } while (GetTickCount64() - started < 10000);
  return finish(91);
}

UiRequest Settings(const Preferences &p) {
  UiRequest r;
  r.build_root = std::filesystem::path(p.build_root).wstring();
  r.game_root = std::filesystem::path(p.game_root).wstring();
  r.gpu_name = L"Fixture"; r.render_target = 1440; r.vsync = true; r.fullscreen = false;
  r.selected_profile_id = p.library.selected_id;
  return r;
}
std::filesystem::path OnlySession(const std::filesystem::path &profile) {
  std::filesystem::path result;
  for (const auto &entry : std::filesystem::directory_iterator(profile / L"sessions")) {
    if (!entry.is_directory()) continue;  // KI-064 fixture: stray plain files
    if (!result.empty()) return {};
    result = entry.path();
  }
  return result;
}
std::set<std::filesystem::path> Children(const std::filesystem::path &directory) {
  std::set<std::filesystem::path> result;
  for (const auto &entry : std::filesystem::directory_iterator(directory)) result.insert(entry.path());
  return result;
}

// A separate matrix avoids borrowing the earlier single-build controller case:
// both build inventories are independently valid and have different identities.
bool CrossBuildMatrix(const std::filesystem::path &root,
                      const std::filesystem::path &build_a,
                      const std::filesystem::path &game) {
  const auto build_b = root / L"build-b";
  for (const auto &path : {build_b, root / L"matrix-store-a",
                          root / L"matrix-store-b", root / L"matrix-profiles"})
    if (!CreateDirectoryW(path.c_str(), nullptr)) return false;
  if (!CopyFileW((build_a / L"mcla.exe").c_str(), (build_b / L"mcla.exe").c_str(), TRUE) ||
      !NewFile(build_b / L"mcla_crash_handler.exe", "second build fixture\n")) return false;
  const auto host_hash = HashFile(build_b / L"mcla.exe");
  const auto helper_hash = HashFile(build_b / L"mcla_crash_handler.exe");
  if (!host_hash || !helper_hash) return false;
  const std::string manifest = "MCLA-DEV-BUILD-V1\n" + *host_hash + " " +
      std::to_string(std::filesystem::file_size(build_b / L"mcla.exe")) + " mcla.exe\n" +
      *helper_hash + " " + std::to_string(std::filesystem::file_size(build_b / L"mcla_crash_handler.exe")) +
      " mcla_crash_handler.exe\n";
  if (!NewFile(build_b / L"mcla-build.manifest", manifest)) return false;
  const auto hash_a = HashFile(build_a / L"mcla-build.manifest");
  const auto hash_b = HashFile(build_b / L"mcla-build.manifest");
  if (!hash_a || !hash_b) return false;
  Check(*hash_a != *hash_b, "cross-build matrix uses distinct build fingerprints");

  auto store_a = OpenPreferenceStore((root / L"matrix-store-a").wstring());
  auto store_b = OpenPreferenceStore((root / L"matrix-store-b").wstring());
  if (!store_a || !store_b) return false;
  Preferences p;
  p.build_root = U16(build_a); p.game_root = U16(game); p.gpu_name = u"Fixture";
  p.render_target = 1440;
  auto profile_a = CreateManagedProfile(p, (root / L"matrix-profiles").wstring(), u"Matrix A", store_a->directory());
  if (!profile_a) return false;
  p.library.entries.push_back(*profile_a); p.library.selected_id = profile_a->id;
  auto profile_b = CreateManagedProfile(p, (root / L"matrix-profiles").wstring(), u"Matrix B", store_a->directory());
  if (!profile_b) return false;
  p.library.entries.push_back(*profile_b);
  auto second_preferences = p; second_preferences.build_root = U16(build_b);
  if (!store_a->Save(p) || !store_b->Save(second_preferences)) return false;
  const std::filesystem::path root_a(profile_a->root), root_b(profile_b->root);
  if (!NewFile(root_a / L"user/a-only.bin", "A_ONLY\n") ||
      !NewFile(root_b / L"user/b-only.bin", "B_ONLY\n")) return false;
  LauncherController a(std::move(*store_a)), b(std::move(*store_b));
  const auto request_a = Settings(p), request_b = Settings(second_preferences);
  const auto verified_a = a.Dispatch(UiAction::VerifyRoots, request_a);
  const auto verified_b = b.Dispatch(UiAction::VerifyRoots, request_b);
  Check(verified_a.status.find(std::wstring(hash_a->begin(), hash_a->end())) != std::wstring::npos &&
        verified_b.status.find(std::wstring(hash_b->begin(), hash_b->end())) != std::wstring::npos,
        "both distinct matrix build inventories pass production verification");
  Check(a.Dispatch(UiAction::Play, request_a).running, "matrix build A starts profile A");
  if (!a.running()) return false;
  const auto session_a = OnlySession(root_a);
  if (session_a.empty()) return false;
  const auto blocked = b.Dispatch(UiAction::Play, request_b);
  Check(!blocked.running && !b.running() && OnlySession(root_a) == session_a &&
        blocked.status.find(L"writer lock unavailable") != std::wstring::npos,
        "different valid build B cannot acquire profile A or create another session");
  UiRequest select_b; select_b.selected_profile_id = profile_b->id;
  const auto selected_b = b.Dispatch(UiAction::SelectProfile, select_b);
  Check(selected_b.library.selected_id == profile_b->id &&
        std::filesystem::is_empty(root_b / L"sessions") &&
        Read(root_b / L"user/b-only.bin") == "B_ONLY\n" &&
        !std::filesystem::exists(root_b / L"user/a-only.bin"),
        "matrix folder selection changes pointer only without moving saves");
  Check(b.Dispatch(UiAction::Play, request_b).running && a.running(),
        "different builds may run independent profiles simultaneously");
  if (!b.running()) return false;
  const auto session_b = OnlySession(root_b);
  if (session_b.empty()) return false;
  const auto started = GetTickCount64();
  bool ready = false;
  do {
    ready = Read(session_a / L"fixture-ready.txt") == "ROOTS_ENV_SETTINGS_SENTINEL_PASS\n" &&
            Read(session_b / L"fixture-ready.txt") == "ROOTS_ENV_SETTINGS_SENTINEL_PASS\n";
    if (ready) break;
    a.Dispatch(UiAction::Refresh, {}); b.Dispatch(UiAction::Refresh, {});
    if (!a.running() || !b.running()) break;
    Sleep(5);
  } while (GetTickCount64() - started < 5000);
  Check(ready, "both simultaneous children independently verify profile-local routing");
  if (!ready) return false;
  Check(Read(root_a / L"user/a-only.bin") == "A_ONLY\n" &&
        Read(root_b / L"user/b-only.bin") == "B_ONLY\n" &&
        !std::filesystem::exists(root_a / L"user/b-only.bin") &&
        !std::filesystem::exists(root_b / L"user/a-only.bin"),
        "simultaneous profiles retain distinct private save markers");
  const auto receipt_a = Read(session_a / L"launch-receipt.txt");
  const auto receipt_b = Read(session_b / L"launch-receipt.txt");
  Check(receipt_a.find("profile " + profile_a->id + "\nbuild " + *hash_a + "\n") != std::string::npos &&
        receipt_b.find("profile " + profile_b->id + "\nbuild " + *hash_b + "\n") != std::string::npos,
        "simultaneous receipts bind each exact profile and different build");
  Check(Children(root_a / L"diagnostics").size() == 1 && Children(root_b / L"diagnostics").size() == 1 &&
        std::filesystem::exists(root_a / L"diagnostics" / session_a.filename()) &&
        std::filesystem::exists(root_b / L"diagnostics" / session_b.filename()) &&
        std::filesystem::exists(root_a / L"cache" / std::wstring(hash_a->begin(), hash_a->end())) &&
        std::filesystem::exists(root_b / L"cache" / std::wstring(hash_b->begin(), hash_b->end())),
        "simultaneous diagnostic and cache roots remain profile/build scoped");
  if (!NewFile(session_a / L"finish.signal", "FINISH_FIXTURE\n") ||
      !NewFile(session_b / L"finish.signal", "FINISH_FIXTURE\n")) return false;
  const auto finishing = GetTickCount64();
  while ((a.running() || b.running()) && GetTickCount64() - finishing < 10000) {
    a.Dispatch(UiAction::Refresh, {}); b.Dispatch(UiAction::Refresh, {}); Sleep(5);
  }
  Check(!a.running() && !b.running() && !a.completion_failed() && !b.completion_failed(),
        "both independent profile sessions complete their owned jobs normally");
  Check(Read(session_a / L"state.txt") == "complete\nexit 0\n" &&
        Read(session_b / L"state.txt") == "complete\nexit 0\n" &&
        Read(session_a / L"after-user/a-only.bin") == "A_ONLY\n" &&
        Read(session_b / L"after-user/b-only.bin") == "B_ONLY\n" &&
        !std::filesystem::exists(session_a / L"after-user/b-only.bin") &&
        !std::filesystem::exists(session_b / L"after-user/a-only.bin"),
        "independent final snapshots preserve the correct profile lineage");
  return true;
}

std::optional<std::map<std::filesystem::path,std::string>> FixtureInventory(
    const std::filesystem::path &root) {
  std::map<std::filesystem::path,std::string> result;
  size_t count=0;
  for(const auto &entry:std::filesystem::recursive_directory_iterator(root)) {
    if(++count>4096) return std::nullopt;
    const auto relative=entry.path().lexically_relative(root);
    // Inventory the fixture link itself without traversing its target.
    if(entry.is_symlink()) result.emplace(relative,"symlink:"+std::filesystem::read_symlink(entry.path()).generic_string());
    else if(entry.is_directory()) result.emplace(relative,"directory");
    else if(entry.is_regular_file()) {
      // Persistent lock handles are deliberately exclusive. Their pathname and
      // size still detect creation/removal without bypassing the held lock.
      if(entry.path().filename()==L".mcla-writer.lock")
        result.emplace(relative,"lock:"+std::to_string(entry.file_size()));
      else {
        auto hash=HashFile(entry.path()); if(!hash) return std::nullopt;
        result.emplace(relative,*hash);
      }
    } else return std::nullopt;
  }
  return result;
}

bool SupportDirectoryMatrix(const std::filesystem::path &root,
                            const std::filesystem::path &build,
                            const std::filesystem::path &game,
                            const std::filesystem::path &bad_build) {
  const auto matrix=root/L"support-repair";
  for(const auto &path:{matrix,matrix/L"store",matrix/L"profiles",matrix/L"preserved"})
    if(!CreateDirectoryW(path.c_str(),nullptr)) return false;
  auto store=OpenPreferenceStore((matrix/L"store").wstring()); if(!store) return false;
  Preferences p; p.build_root=U16(build); p.game_root=U16(game); p.gpu_name=u"Fixture"; p.render_target=1440;
  auto entry=CreateManagedProfile(p,(matrix/L"profiles").wstring(),u"Repair",store->directory());
  if(!entry) return false;
  p.library.entries.push_back(*entry); p.library.selected_id=entry->id;
  if(!store->Save(p)) return false;
  const std::filesystem::path profile(entry->root);
  if(!NewFile(profile/L"user/preserved.bin","UNCHANGED_USER\n")) return false;
  LauncherController controller(std::move(*store));
  const auto request=Settings(p);
  const auto move=[](const auto &a,const auto &b) {
    return MoveFileExW(a.c_str(),b.c_str(),MOVEFILE_WRITE_THROUGH)!=FALSE;
  };
  const auto check=[&](LaunchReadiness expected,const UiRequest &r) {
    const auto before=FixtureInventory(matrix);
    const auto view=controller.Dispatch(UiAction::CheckLaunch,r);
    const auto after=FixtureInventory(matrix);
    Check(view.readiness==expected,"support matrix has expected readiness");
    Check(before && after && *before==*after,"support preflight never repairs or saves anything");
    return view;
  };
  const auto reject=[&](const UiRequest &r) {
    check(LaunchReadiness::Blocked,r);
    const auto before=FixtureInventory(profile);
    const auto view=controller.Dispatch(UiAction::Play,r);
    const auto after=FixtureInventory(profile);
    Check(!view.running && !controller.running() && before && after && *before==*after,
          "blocked Start creates no technical directories session or changed profile data");
  };
  unsigned ordinal=0;
  for(const auto *name:{L"cache",L"logs",L"diagnostics",L"backups",L"metadata\\update",L"metadata"}) {
    const auto path=profile/name, preserved=matrix/L"preserved"/std::to_wstring(++ordinal);
    if(!move(path,preserved)) return false;
    auto ready=check(LaunchReadiness::Ready,request);
    Check(ready.status.find(L"recreated on START GAME")!=std::wstring::npos,
          "each missing technical directory is explained rather than blocking launch");
    if(!NewFile(path,"OBSTRUCTION_RETAINED\n")) return false;
    reject(request);
    Check(Read(path)=="OBSTRUCTION_RETAINED\n","support obstruction is never replaced");
    if(!move(path,matrix/L"preserved"/(std::to_wstring(ordinal)+L"-file")) || !move(preserved,path)) return false;
  }
  // Exercise an actual directory reparse if supported by this Windows host.
  const auto reparse_target=matrix/L"preserved/reparse-target";
  if(!CreateDirectoryW(reparse_target.c_str(),nullptr) || !NewFile(reparse_target/L"sentinel.txt","DO_NOT_TOUCH\n")) return false;
  if(!move(profile/L"logs",matrix/L"preserved/reparse-original")) return false;
  if(CreateSymbolicLinkW((profile/L"logs").c_str(),reparse_target.c_str(),SYMBOLIC_LINK_FLAG_DIRECTORY|2)) {
    reject(request);
    Check(Read(reparse_target/L"sentinel.txt")=="DO_NOT_TOUCH\n","reparse target remains untouched");
    if(!move(profile/L"logs",matrix/L"preserved/rejected-reparse")) return false;
  } else {
    const auto error=GetLastError();
    Check(error==ERROR_PRIVILEGE_NOT_HELD,"reparse fixture unavailable only for known Windows privilege restriction");
    std::cout << "SKIP support directory symlink fixture: Win32 " << error << '\n';
  }
  if(!move(matrix/L"preserved/reparse-original",profile/L"logs")) return false;
  // All optional roots missing at once; retained originals are outside profile.
  for(const auto *name:{L"cache",L"logs",L"diagnostics",L"backups",L"metadata"})
    if(!move(profile/name,matrix/L"preserved"/name)) return false;
  check(LaunchReadiness::Ready,request);
  if(!NewFile(profile/L"metadata","LATE_OBSTRUCTION\n")) return false;
  reject(request);
  Check(!std::filesystem::exists(profile/L"cache") && !std::filesystem::exists(profile/L"logs"),
        "late support obstruction prevents creation of earlier missing directories");
  if(!move(profile/L"metadata",matrix/L"preserved/late-obstruction")) return false;
  for(const auto *name:{L"user",L"sessions",L"managed-profile.dat",L".mcla-writer.lock"}) {
    const auto path=profile/name, preserved=matrix/L"preserved"/name;
    if(!move(path,preserved)) return false;
    reject(request);
    Check(!std::filesystem::exists(path),"mandatory missing root or identity is not recreated");
    if(!move(preserved,path)) return false;
  }
  for(const auto *name:{L"pending-operation.dat",L"import-in-progress.dat"}) {
    if(!NewFile(profile/name,"UNCERTAIN_OPERATION\n")) return false;
    reject(request);
    if(!move(profile/name,matrix/L"preserved"/name)) return false;
  }
  const auto unfinished=profile/L"sessions/11111111111111111111111111111111";
  if(!CreateDirectoryW(unfinished.c_str(),nullptr) || !NewFile(unfinished/L"state.txt","running\n")) return false;
  reject(request);
  if(!move(unfinished,matrix/L"preserved/unfinished")) return false;
  const auto marker=profile/L"managed-profile.dat";
  if(!move(marker,matrix/L"preserved/original-marker") ||
     !NewFile(marker,"MCLA managed profile v1\n11111111111111111111111111111111\n")) return false;
  reject(request);
  if(!move(marker,matrix/L"preserved/rejected-marker") || !move(matrix/L"preserved/original-marker",marker)) return false;
  const auto name_root=profile/L"user/B13EBABEBABEBABE";
  if(!CreateDirectoryW(name_root.c_str(),nullptr) || !NewFile(name_root/L"local-display-name.txt","BAD\nNAME")) return false;
  reject(request);
  if(!move(name_root/L"local-display-name.txt",matrix/L"preserved/rejected-name")) return false;
  {
    auto guard=fs::OpenDirectory(profile.wstring()); if(!guard) return false;
    auto lock=fs::AcquireWriterLock(*guard,true); if(!lock) return false;
    reject(request);
  }
  auto invalid=request; invalid.build_root=bad_build.wstring(); reject(invalid);
  invalid=request; invalid.game_root=bad_build.wstring(); reject(invalid);
  invalid=request; invalid.gpu_name=L"Unavailable"; reject(invalid);
  invalid=request; invalid.render_target=1080; reject(invalid);
  invalid=request; invalid.vsync=false; reject(invalid);
  const auto hardlink=profile/L"user/unsafe-link.bin";
  if(!CreateHardLinkW(hardlink.c_str(),(profile/L"user/preserved.bin").c_str(),nullptr)) return false;
  reject(request);
  // Drop only the fixture-created extra hardlink, not source content.
  if(!DeleteFileW(hardlink.c_str())) return false;
  const auto ads=profile/L"user/ads-fixture.bin";
  if(!NewFile(ads,"BASE\n") || !NewFile(std::filesystem::path(ads.wstring()+L":private"),"PRIVATE\n")) return false;
  reject(request);
  if(!move(ads,matrix/L"preserved/rejected-ads")) return false;
  check(LaunchReadiness::Ready,request);
  // Changes after Ready must be rechecked by Play, not silently repaired.
  if(!NewFile(profile/L"logs","AFTER_CHECK_OBSTRUCTION\n")) return false;
  const auto raced_before=FixtureInventory(profile);
  const auto raced=controller.Dispatch(UiAction::Play,request);
  Check(!raced.running && raced_before==FixtureInventory(profile),"Start rechecks changes after prior Ready before any repair");
  if(!move(profile/L"logs",matrix/L"preserved/after-check-obstruction")) return false;
  // Reappearing nonempty support folder must be retained; Start rechecks.
  if(!CreateDirectoryW((profile/L"backups").c_str(),nullptr) ||
     !NewFile(profile/L"backups/existing.txt","RETAINED_HISTORY\n")) return false;
  // KI-064: a plain file in sessions does not block START either.
  if(!NewFile(profile/L"sessions/stray-archive.zip","PK stray archive\n")) return false;
  const auto started=controller.Dispatch(UiAction::Play,request);
  Check(started.running && controller.running(),"Start automatically recreates safe missing support directories");
  if(!started.running) return true; // Preserve RED evidence; no fake child exists.
  const auto session=OnlySession(profile);
  const auto began=GetTickCount64();
  while(Read(session/L"fixture-ready.txt").empty() && GetTickCount64()-began<5000) Sleep(5);
  Check(Read(session/L"fixture-ready.txt")=="ROOTS_ENV_SETTINGS_SENTINEL_PASS\n","repaired layout reaches actual bounded fixture child");
  for(const auto *name:{L"cache",L"logs",L"diagnostics",L"backups",L"metadata",L"metadata\\update"})
    Check(std::filesystem::is_directory(profile/name),"all repaired technical directories exist");
  if(!NewFile(session/L"finish.signal","FINISH_FIXTURE\n")) return false;
  while(controller.running() && GetTickCount64()-began<8000) {
    Sleep(5); controller.Dispatch(UiAction::Refresh,{});
  }
  Check(!controller.running() && !controller.completion_failed(),"repaired profile completes normal fixture session");
  Check(Read(profile/L"user/preserved.bin")=="UNCHANGED_USER\n" &&
        Read(profile/L"backups/existing.txt")=="RETAINED_HISTORY\n",
        "repair preserves original user bytes and nonempty existing technical content");
  auto ready=check(LaunchReadiness::Ready,request);
  Check(ready.status.find(L"recreated on START GAME")==std::wstring::npos,
        "repaired layout is idempotently Ready without stale repair notice");
  Check(ready.status.find(L"(ignored 1 file(s) in sessions)")!=std::wstring::npos &&
        Read(profile/L"sessions/stray-archive.zip")=="PK stray archive\n",
        "START and the session left the stray sessions file alone (KI-064)");
  return true;
}

bool ReadOnlyPreflightMatrix(const std::filesystem::path &root,
                           const std::filesystem::path &build,
                           const std::filesystem::path &game,
                           const std::filesystem::path &bad_build) {
  const auto matrix=root/L"preflight";
  const auto build_before=FixtureInventory(build), game_before=FixtureInventory(game);
  if(!build_before || !game_before) return false;
  for(const auto &path:{matrix,matrix/L"store",matrix/L"profiles",matrix/L"bad-game"})
    if(!CreateDirectoryW(path.c_str(),nullptr)) return false;
  if(!NewFile(matrix/L"bad-game/default.xex","wrong")) return false;
  auto store=OpenPreferenceStore((matrix/L"store").wstring()); if(!store) return false;
  Preferences p; p.build_root=U16(build); p.game_root=U16(game); p.gpu_name=u"Fixture"; p.render_target=1440;
  auto profile=CreateManagedProfile(p,(matrix/L"profiles").wstring(),u"Preflight",store->directory());
  if(!profile) return false;
  p.library.entries.push_back(*profile); p.library.selected_id=profile->id;
  if(!store->Save(p)) return false;
  const std::filesystem::path profile_root(profile->root);
  if(!NewFile(profile_root/L"user/preserved.bin","PREFLIGHT_ORIGINAL\n")) return false;
  LauncherController controller(std::move(*store));
  auto request=Settings(p); request.fullscreen=true; // Unsaved draft must stay unsaved.
  const auto run_check=[&](const UiRequest &r,LaunchReadiness expected,const char *label) {
    auto before=FixtureInventory(matrix);
    const auto view=controller.Dispatch(UiAction::CheckLaunch,r);
    auto after=FixtureInventory(matrix);
    Check(view.readiness==expected && !view.readiness_reason.empty() &&
          !view.running && !controller.running(),label);
    Check(before && after && *before==*after,
          "preflight preserves every fixture file directory preference and save without new output");
    return view;
  };
  Check(controller.Dispatch(UiAction::Refresh,{}).readiness==LaunchReadiness::Unchecked,
        "ordinary refresh does not invent readiness");
  const auto ready=run_check(request,LaunchReadiness::Ready,"valid exact-profile preflight is Ready without a child");
  Check(ready.status.find(L"Stock timing | VSync On | render 2560 x 1440 | guest refresh 60 Hz.")!=ready.status.npos &&
      ready.status.find(L"not measured FPS")!=ready.status.npos,
      "checked UI status names resolved settings without an observed FPS claim");
  Check(!ready.fullscreen && request.fullscreen && std::filesystem::is_empty(profile_root/L"sessions"),
        "read-only preflight uses drafts without persisting them or creating a session");
  Check(controller.Dispatch(UiAction::Refresh,{}).readiness==LaunchReadiness::Unchecked,
        "readiness is not persisted across unrelated controller responses");
  auto invalid=request; invalid.timing=TimingMode::Unlocked;
  const auto unlocked=run_check(invalid,LaunchReadiness::Blocked,"unlocked on an unverified build is Blocked");
  Check(unlocked.status.find(L"Unlocked FPS is not verified for this build")!=unlocked.status.npos ||
        unlocked.readiness_reason.find(L"Unlocked FPS is not verified for this build")!=unlocked.readiness_reason.npos,
        "unlocked refusal names the reason instead of falling back to stock");
  invalid=request; invalid.selected_profile_id.clear();
  run_check(invalid,LaunchReadiness::Blocked,"missing acknowledged request profile is Blocked");
  invalid=request; invalid.selected_profile_id="11111111111111111111111111111111";
  run_check(invalid,LaunchReadiness::Blocked,"different request profile cannot borrow selected profile readiness");
  invalid=request; invalid.gpu_name=L"Unavailable fixture GPU";
  run_check(invalid,LaunchReadiness::Blocked,"unavailable exact GPU is Blocked");
  invalid=request; invalid.vsync=false;
  run_check(invalid,LaunchReadiness::Blocked,"unsupported stock VSync Off is Blocked");
  invalid=request; invalid.render_target=999;
  run_check(invalid,LaunchReadiness::Blocked,"unknown render target is Blocked");
  for(const auto id:{1080u,2160u}) {
    invalid=request; invalid.render_target=id;
    const auto rejected=run_check(invalid,LaunchReadiness::Blocked,"valid but unproven build cannot admit new targets");
    Check(rejected.readiness_reason.find(L"render-target-tested build")!=std::wstring::npos,
          "new target rejection identifies exact-build capability gate");
    const auto before=FixtureInventory(profile_root);
    const auto stopped=controller.Dispatch(UiAction::Play,invalid);
    const auto after=FixtureInventory(profile_root);
    Check(!stopped.running && before && after && *before==*after &&
          stopped.status.find(L"render-target-tested build")!=std::wstring::npos,
          "Play independently rejects unproven target before profile or session writes");
  }
  {
    // KI-045: the owner admission file in the local settings directory admits
    // the exact listed build for 2160p and Unlocked; nothing else changes.
    const auto fingerprint=HashFile(build/L"mcla-build.manifest"); if(!fingerprint) return false;
    const auto list=matrix/L"store"/L"owner-admitted-builds.txt";
    if(!NewFile(list,"MCLA-OWNER-ADMITTED-BUILDS-V1\n"+std::string(64,'D')+" other\n"+*fingerprint+" fixture\n")) return false;
    auto owner=request; owner.render_target=2160;
    const auto admitted=run_check(owner,LaunchReadiness::Ready,"owner-listed build admits 2160p in the read-only check");
    Check(admitted.status.find(L"Owner-admitted build")!=std::wstring::npos,"check names the owner admission");
    owner=request; owner.timing=TimingMode::Unlocked;
    run_check(owner,LaunchReadiness::Ready,"owner-listed build admits Unlocked");
    const auto stock=run_check(request,LaunchReadiness::Ready,"stock on an owner-listed build is unchanged");
    Check(stock.status.find(L"Owner-admitted")==std::wstring::npos,"ungated stock check does not claim owner admission");
    Check(stock.status.find(L"Owner admission file ignored")==std::wstring::npos,"valid list adds no ignored notice");
    // Owner incident 2026-10-29: a hand-edited file (BOM, CRLF, no final LF)
    // still admits; a malformed one admits nothing and says why.
    if(!MoveFileExW(list.c_str(),(matrix/L"preserved-owner-list.txt").c_str(),MOVEFILE_WRITE_THROUGH) ||
       !NewFile(list,"\xEF\xBB\xBFMCLA-OWNER-ADMITTED-BUILDS-V1\r\n"+std::string(64,'D')+" other\r\n"+*fingerprint+" l33-sunc")) return false;
    owner=request; owner.render_target=2160;
    const auto edited=run_check(owner,LaunchReadiness::Ready,"hand-edited owner list (BOM, CRLF, no final LF) admits 2160p");
    Check(edited.status.find(L"Owner-admitted build")!=std::wstring::npos &&
          edited.status.find(L"ignored")==std::wstring::npos,"hand-edited list is not reported as ignored");
    if(!MoveFileExW(list.c_str(),(matrix/L"edited-owner-list.txt").c_str(),MOVEFILE_WRITE_THROUGH) ||
       !NewFile(list,"MCLA-OWNER-ADMITTED-BUILDS-V1\n"+*fingerprint+"\n"+std::string(63,'D')+"G\n")) return false;
    const auto malformed=run_check(owner,LaunchReadiness::Blocked,"malformed owner list admits nothing");
    Check(malformed.status.find(L"Owner admission file ignored: not a 64-character uppercase hex fingerprint (line 3).")!=std::wstring::npos &&
          malformed.readiness_reason.find(L"(line 3)")!=std::wstring::npos,
          "refused gated check names the ignored owner list and its line");
    const auto malformed_stock=run_check(request,LaunchReadiness::Ready,"stock check with a malformed owner list stays Ready");
    Check(malformed_stock.status.find(L"Owner admission file ignored")!=std::wstring::npos,
          "stock check still reports the ignored owner list");
    if(!MoveFileExW(list.c_str(),(matrix/L"rejected-owner-list.txt").c_str(),MOVEFILE_WRITE_THROUGH) ||
       !NewFile(list,"MCLA-OWNER-ADMITTED-BUILDS-V1\n"+std::string(64,'D')+"\n")) return false;
    run_check(owner,LaunchReadiness::Blocked,"owner list without this build admits nothing");
    if(!MoveFileExW(list.c_str(),(matrix/L"other-owner-list.txt").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
    run_check(owner,LaunchReadiness::Blocked,"without the owner list 2160p is refused again");
  }
  controller.Dispatch(UiAction::SaveSettings,Settings(p));
  invalid=request; invalid.build_root=bad_build.wstring();
  run_check(invalid,LaunchReadiness::Blocked,"malformed build inventory is Blocked");
  invalid=request; invalid.game_root=(matrix/L"bad-game").wstring();
  run_check(invalid,LaunchReadiness::Blocked,"wrong game inventory is Blocked");
  {
    auto guard=fs::OpenDirectory(profile_root.wstring()); if(!guard) return false;
    auto writer=fs::AcquireWriterLock(*guard); if(!writer) return false;
    const auto busy=run_check(request,LaunchReadiness::Blocked,"busy profile is Blocked without snapshot or session");
    Check(busy.readiness_reason.find(L"writer lock")!=std::wstring::npos,
          "busy profile failure identifies exclusive writer admission");
  }
  run_check(request,LaunchReadiness::Ready,"released profile lock permits a fresh Ready check");
  if(!MoveFileExW((profile_root/L".mcla-writer.lock").c_str(),(matrix/L"preserved-lock").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  run_check(request,LaunchReadiness::Blocked,"missing profile lock is Blocked and never recreated by Check");
  if(!MoveFileExW((matrix/L"preserved-lock").c_str(),(profile_root/L".mcla-writer.lock").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  if(!MoveFileExW((profile_root/L"logs").c_str(),(matrix/L"preserved-logs").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  const auto repairable=run_check(request,LaunchReadiness::Ready,"missing technical child is Ready without preflight repair");
  Check(repairable.status.find(L"recreated on START GAME")!=std::wstring::npos,
        "readiness explains deferred support-directory creation");
  if(!MoveFileExW((matrix/L"preserved-logs").c_str(),(profile_root/L"logs").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  if(!NewFile(profile_root/L"pending-operation.dat","fixture pending\n")) return false;
  run_check(request,LaunchReadiness::Blocked,"pending profile operation is Blocked without clearing marker");
  if(!MoveFileExW((profile_root/L"pending-operation.dat").c_str(),(matrix/L"preserved-pending.dat").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  const auto unfinished=profile_root/L"sessions/11111111111111111111111111111111";
  if(!CreateDirectoryW(unfinished.c_str(),nullptr) || !NewFile(unfinished/L"state.txt","running\n")) return false;
  const auto unfinished_view=run_check(request,LaunchReadiness::Blocked,"unfinished session is Blocked and retained");
  Check(unfinished_view.readiness_reason.find(L"unfinished session")!=std::wstring::npos &&
        unfinished_view.readiness_reason.find(L"11111111111111111111111111111111")!=std::wstring::npos,
        "unfinished session refusal names the session entry");
  if(!MoveFileExW(unfinished.c_str(),(matrix/L"preserved-unfinished").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  {
    // KI-064: a plain file in sessions (e.g. an archive another tool created
    // there) is not a session: Check skips it, says so and never touches it.
    const auto stray_file=profile_root/L"sessions/stray-archive.zip";
    if(!NewFile(stray_file,"PK stray archive\n")) return false;
    const auto stray=run_check(request,LaunchReadiness::Ready,"a plain file in sessions does not block the check (KI-064)");
    Check(stray.status.find(L"(ignored 1 file(s) in sessions)")!=std::wstring::npos,
          "check reports the ignored file in sessions");
    Check(Read(stray_file)=="PK stray archive\n","ignored sessions file is left unchanged");
    // A stray subdirectory is still a session record without state.txt.
    const auto stray_dir=profile_root/L"sessions/stray-folder";
    if(!CreateDirectoryW(stray_dir.c_str(),nullptr)) return false;
    const auto stray_record=run_check(request,LaunchReadiness::Blocked,"a subdirectory without state.txt is still Blocked");
    Check(stray_record.readiness_reason.find(L"unfinished session")!=std::wstring::npos &&
          stray_record.readiness_reason.find(L"stray-folder")!=std::wstring::npos,
          "unfinished session refusal names the stray subdirectory");
    if(!MoveFileExW(stray_dir.c_str(),(matrix/L"preserved-stray-folder").c_str(),MOVEFILE_WRITE_THROUGH) ||
       !MoveFileExW(stray_file.c_str(),(matrix/L"preserved-stray-archive.zip").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
    const auto clean=run_check(request,LaunchReadiness::Ready,"sessions without stray entries is Ready again");
    Check(clean.status.find(L"file(s) in sessions")==std::wstring::npos,"no ignored-file note without stray files");
  }
  const auto marker=profile_root/L"managed-profile.dat";
  if(!MoveFileExW(marker.c_str(),(matrix/L"preserved-marker.dat").c_str(),MOVEFILE_WRITE_THROUGH) ||
      !NewFile(marker,"MCLA managed profile v1\n11111111111111111111111111111111\n")) return false;
  run_check(request,LaunchReadiness::Blocked,"changed managed profile identity is Blocked without adoption");
  if(!MoveFileExW(marker.c_str(),(matrix/L"rejected-marker.dat").c_str(),MOVEFILE_WRITE_THROUGH) ||
      !MoveFileExW((matrix/L"preserved-marker.dat").c_str(),marker.c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  const auto name_root=profile_root/L"user/B13EBABEBABEBABE";
  if(!CreateDirectoryW(name_root.c_str(),nullptr) ||
      !NewFile(name_root/L"local-display-name.txt","INVALID\nNAME")) return false;
  run_check(request,LaunchReadiness::Blocked,"invalid persisted in-game name is Blocked without rewriting");
  if(!MoveFileExW((name_root/L"local-display-name.txt").c_str(),
      (matrix/L"rejected-name.txt").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  const auto reject_start=[&](const char *label) {
    const auto before=FixtureInventory(profile_root/L"user");
    // Play may save settings, unlike Check. Use the original persisted settings;
    // this assertion covers no session preparation or save mutation on failure.
    const auto view=controller.Dispatch(UiAction::Play,Settings(p));
    const auto after=FixtureInventory(profile_root/L"user");
    Check(!view.running && !controller.running() &&
          std::filesystem::is_empty(profile_root/L"sessions") &&
          before && after && *before==*after,label);
  };
  const auto linked_source=matrix/L"hardlink-source.bin";
  const auto linked_user=profile_root/L"user/hardlink-fixture.bin";
  if(!NewFile(linked_source,"HARDLINK_FIXTURE\n") ||
      !CreateHardLinkW(linked_user.c_str(),linked_source.c_str(),nullptr)) return false;
  run_check(request,LaunchReadiness::Blocked,"hardlinked save is Blocked before claiming snapshot eligibility");
  reject_start("hardlinked save rejects actual Play before session preparation without changing saves");
  if(!MoveFileExW(linked_user.c_str(),(matrix/L"rejected-hardlink.bin").c_str(),MOVEFILE_WRITE_THROUGH)) return false;

  const auto ads_user=profile_root/L"user/ads-fixture.bin";
  const std::filesystem::path ads_stream(ads_user.wstring()+L":fixture");
  if(!NewFile(ads_user,"ADS_DEFAULT_FIXTURE\n") || !NewFile(ads_stream,"ADS_PRIVATE_FIXTURE\n")) return false;
  run_check(request,LaunchReadiness::Blocked,"alternate-stream save is Blocked before claiming snapshot eligibility");
  reject_start("alternate-stream save rejects actual Play before session preparation without changing saves");
  Check(Read(ads_stream)=="ADS_PRIVATE_FIXTURE\n","rejected save alternate stream remains byte-identical");
  if(!MoveFileExW(ads_user.c_str(),(matrix/L"rejected-ads.bin").c_str(),MOVEFILE_WRITE_THROUGH)) return false;

  const auto fingerprint=HashFile(build/L"mcla-build.manifest"); if(!fingerprint) return false;
  const auto obstructed_cache=profile_root/L"cache"/std::wstring(fingerprint->begin(),fingerprint->end());
  if(!NewFile(obstructed_cache,"NOT_A_CACHE_DIRECTORY\n")) return false;
  run_check(request,LaunchReadiness::Blocked,"regular file at build-specific cache is Blocked without replacement");
  reject_start("cache obstruction rejects actual Play before session preparation without changing saves");
  if(!MoveFileExW(obstructed_cache.c_str(),(matrix/L"rejected-cache-file.bin").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  run_check(request,LaunchReadiness::Ready,"fresh check after explicit fixture recovery is Ready");
  const auto build_after=FixtureInventory(build), game_after=FixtureInventory(game);
  Check(build_after && game_after && *build_before==*build_after && *game_before==*game_after,
        "all read-only checks preserve immutable build and game inventories");
  return true;
}
bool ExportControllerMatrix(const std::filesystem::path &root, LauncherController &controller,
                            const UiRequest &saved_request, const ProfileEntry &profile,
                            const ProfileEntry &other, const std::filesystem::path &session) {
  const auto matrix=root/L"export-controller", destination=matrix/L"destination";
  const auto draft_build=matrix/L"draft-build", draft_game=matrix/L"draft-game";
  const std::filesystem::path profile_root(profile.root), other_root(other.root);
  const auto diagnostic_session=profile_root/L"diagnostics"/session.filename();
  const auto live=diagnostic_session/L"live", package=live/L"live-20261011T120000Z-123-1";
  const auto foreign=other_root/L"diagnostics"/session.filename()/L"live"/package.filename();
  const auto crash=diagnostic_session/L"crash"/L"crash-20261011T120000Z-123";
  for(const auto &path:{destination,draft_build,draft_game,package,foreign,crash,package/L"nested"})
    std::filesystem::create_directories(path);
  const std::string diagnostic="{\"schema\":\"mcla-diagnostic-state-v1\",\"reason\":\"f10\","
      "\"process\":{\"private\":\"CONTROLLER_PRIVATE_SENTINEL\"}}\n";
  if(!NewFile(package/L"state.json",diagnostic)) return false;
  const auto state_hash=HashFile(package/L"state.json"); if(!state_hash) return false;
  const std::string manifest="{\"schema\":\"mcla-diagnostic-package-v1\",\"kind\":\"live\","
      "\"platform\":\"windows\",\"mcla_version\":\"0.19.0.0\",\"reason\":\"f10\","
      "\"capture\":{\"frame\":false},\"artifacts\":[{\"name\":\"state.json\",\"sha256\":\""+
      *state_hash+"\",\"bytes\":"+std::to_string(diagnostic.size())+"},{\"name\":\"log-tail.txt\"},"
      "{\"name\":\"save-metadata.json\"},{\"name\":\"save-files-private.json\"}]}\n";
  if(!NewFile(package/L"manifest.json",manifest) ||
      !NewFile(package/L"log-tail.txt","CONTROLLER_PRIVATE_SENTINEL\n")) return false;
  const auto settings_root=root/L"store-a";
  const auto settings_before=FixtureInventory(settings_root), source_before=FixtureInventory(profile_root);
  const auto other_before=FixtureInventory(other_root);
  if(!settings_before || !source_before || !other_before) return false;
  auto request=saved_request;
  request.build_root=draft_build.wstring(); request.game_root=draft_game.wstring();
  request.gpu_name=L"UNSAVED_GPU_SENTINEL"; request.render_target=720; request.fullscreen=true;
  request.export_request.package_path=package.wstring();
  request.export_request.destination_parent=destination.wstring();
  const auto no_output=[&] { return std::filesystem::is_empty(destination); };
  const auto unchanged=[&] {
    const auto settings_after=FixtureInventory(settings_root), source_after=FixtureInventory(profile_root);
    const auto other_after=FixtureInventory(other_root);
    return settings_after && source_after && other_after && *settings_before==*settings_after &&
        *source_before==*source_after && *other_before==*other_after;
  };
  auto preview=controller.Dispatch(UiAction::ExportPrepare,request);
  Check(preview.export_result.ready && !preview.export_result.complete && no_output(),
        "controller prepares metadata preview without publishing a directory");
  if(!preview.export_result.ready) { std::wcerr<<preview.export_result.status<<L'\n'; return false; }
  Check(!preview.export_result.report_json.empty() && !preview.export_result.inventory_text.empty() &&
        !preview.export_result.confirmation_token.empty() &&
        preview.export_result.report_json.find("CONTROLLER_PRIVATE_SENTINEL")==std::string::npos &&
        preview.export_result.report_json.find("UNSAVED_GPU_SENTINEL")==std::string::npos,
        "controller preview exposes only sanitized historical metadata and exact inventory");
  Check(preview.build_root==saved_request.build_root && preview.game_root==saved_request.game_root &&
        preview.render_target==saved_request.render_target && preview.fullscreen==saved_request.fullscreen,
        "export does not save or substitute unsaved Setup drafts");
  Check(unchanged(),"preparing preview leaves settings sources and other profile byte-identical");
  for(const auto action:{UiAction::Play,UiAction::RenameLabel,UiAction::RenameInGameName,
      UiAction::SelectProfile,UiAction::SaveSettings}) {
    auto blocked_request=request; blocked_request.selected_profile_id=other.id;
    blocked_request.profile_label=L"MUST_NOT_RENAME"; blocked_request.in_game_name=L"MustNotRename";
    const auto blocked=controller.Dispatch(action,blocked_request);
    Check(blocked.export_result.ready && !blocked.running && !controller.running() &&
          blocked.library.selected_id==profile.id && no_output(),
          "open export preview blocks Play rename profile selection and settings mutation");
  }
  const auto canceled=controller.Dispatch(UiAction::ExportCancel,request);
  Check(!canceled.export_result.ready && canceled.export_result.confirmation_token.empty() && no_output() && unchanged(),
        "Cancel releases preview without output or settings/source changes");

  // Existing directories reach controller path classification, rather than only
  // failing because a fabricated source path does not exist.
  for(const auto &path:{matrix,foreign,crash,diagnostic_session,live,package/L"nested"}) {
    auto invalid=request; invalid.export_request.package_path=path.wstring();
    const auto rejected=controller.Dispatch(UiAction::ExportPrepare,invalid);
    Check(!rejected.export_result.ready && !rejected.export_result.complete && no_output(),
          "controller rejects outside cross-profile crash parent or nested package selections");
  }
  for(const auto &path:{draft_build,draft_game,profile_root,other_root,settings_root,
      std::filesystem::path(saved_request.build_root),std::filesystem::path(saved_request.game_root)}) {
    auto invalid=request; invalid.export_request.destination_parent=path.wstring();
    const auto rejected=controller.Dispatch(UiAction::ExportPrepare,invalid);
    Check(!rejected.export_result.ready && no_output(),
          "export destination cannot overlap saved or unsaved protected roots");
  }
  {
    auto invalid=request; invalid.selected_profile_id=other.id;
    Check(!controller.Dispatch(UiAction::ExportPrepare,invalid).export_result.ready && no_output(),
          "prepare requires currently selected managed profile identity");
    invalid=request; invalid.export_request.package_path=(package/L".."/package.filename()).wstring();
    Check(!controller.Dispatch(UiAction::ExportPrepare,invalid).export_result.ready && no_output(),
          "noncanonical traversal spelling rejected even when it would reach the same package");
  }
  for(unsigned change=0;change<6;++change) {
    const auto prepared=controller.Dispatch(UiAction::ExportPrepare,request);
    Check(prepared.export_result.ready,"fresh preview required before each stale confirmation test");
    if(!prepared.export_result.ready) return false;
    auto stale=request; stale.export_request.confirmation_token=prepared.export_result.confirmation_token;
    if(change==0) stale.export_request.confirmation_token=std::string(64,'0');
    if(change==1) stale.build_root=saved_request.build_root;
    if(change==2) stale.game_root=saved_request.game_root;
    if(change==3) stale.export_request.package_path=foreign.wstring();
    if(change==4) stale.export_request.destination_parent=matrix.wstring();
    if(change==5) stale.selected_profile_id=other.id;
    const auto rejected=controller.Dispatch(UiAction::ExportConfirm,stale);
    Check(!rejected.export_result.ready && !rejected.export_result.complete &&
          rejected.export_result.confirmation_token.empty() && no_output(),
          "changed token draft root package destination or selected identity invalidates confirmation");
    auto old=request; old.export_request.confirmation_token=prepared.export_result.confirmation_token;
    Check(!controller.Dispatch(UiAction::ExportConfirm,old).export_result.complete && no_output(),
          "invalidated preview cannot be reused with the original token");
  }
  Check(unchanged(),"all denied export operations preserve preferences source and independent profile");
  preview=controller.Dispatch(UiAction::ExportPrepare,request);
  if(!preview.export_result.ready) return false;
  auto confirm=request; confirm.export_request.confirmation_token=preview.export_result.confirmation_token;
  const auto complete=controller.Dispatch(UiAction::ExportConfirm,confirm);
  Check(complete.export_result.complete && !complete.export_result.ready && !complete.running &&
        complete.export_result.destination==preview.export_result.destination,
        "explicit confirmation saves the exact preview destination without starting a child");
  if(!complete.export_result.complete) { std::wcerr<<complete.export_result.status<<L'\n'; return false; }
  const std::filesystem::path output(complete.export_result.destination);
  const auto files=Children(output);
  Check(Children(destination).size()==1 && files==std::set<std::filesystem::path>{output/L"report.json",output/L"EXPORT-COMPLETE.txt"} &&
        Read(output/L"report.json")==preview.export_result.report_json &&
        Read(output/L"EXPORT-COMPLETE.txt")==preview.export_result.inventory_text,
        "controller publishes exactly two byte-identical preview files and no private artifacts");
  Check(unchanged(),"successful export leaves preferences completed session save and source package unchanged");
  const auto repeated=controller.Dispatch(UiAction::ExportConfirm,confirm);
  Check(!repeated.export_result.complete && Children(destination).size()==1 && unchanged(),
        "completed export token cannot publish another directory");
  controller.Dispatch(UiAction::ExportCancel,request);
  return true;
}

// KI-044: Check stays read-only; the UI saves the checked setup with
// SaveSettings only for a current Ready result. A late check of the previous
// folder never reverts the saved new folder, and a reopened store keeps it.
bool FolderChoiceMatrix(const std::filesystem::path &root,
                        const std::filesystem::path &build_a,
                        const std::filesystem::path &game) {
  const auto matrix=root/L"folder-choice";
  const auto build_b=matrix/L"build-b";
  for(const auto &path:{matrix,build_b,matrix/L"store",matrix/L"profiles"})
    if(!CreateDirectoryW(path.c_str(),nullptr)) return false;
  if(!CopyFileW((build_a/L"mcla.exe").c_str(),(build_b/L"mcla.exe").c_str(),TRUE) ||
     !NewFile(build_b/L"mcla_crash_handler.exe","folder choice build B\n")) return false;
  const auto host=HashFile(build_b/L"mcla.exe"), helper=HashFile(build_b/L"mcla_crash_handler.exe");
  if(!host || !helper) return false;
  if(!NewFile(build_b/L"mcla-build.manifest","MCLA-DEV-BUILD-V1\n"+*host+" "+
      std::to_string(std::filesystem::file_size(build_b/L"mcla.exe"))+" mcla.exe\n"+*helper+" "+
      std::to_string(std::filesystem::file_size(build_b/L"mcla_crash_handler.exe"))+" mcla_crash_handler.exe\n")) return false;
  const auto preferences=matrix/L"store/preferences.dat";
  Preferences p; p.build_root=U16(build_a); p.game_root=U16(game); p.gpu_name=u"Fixture"; p.render_target=1440;
  {
    auto store=OpenPreferenceStore((matrix/L"store").wstring()); if(!store) return false;
    auto profile=CreateManagedProfile(p,(matrix/L"profiles").wstring(),u"Choice",store->directory());
    if(!profile) return false;
    p.library.entries.push_back(*profile); p.library.selected_id=profile->id;
    if(!store->Save(p)) return false;
    LauncherController controller(std::move(*store));
    const auto request_a=Settings(p);
    auto request_b=request_a; request_b.build_root=build_b.wstring();
    const auto saved_a=Read(preferences);
    const auto checked_b=controller.Dispatch(UiAction::CheckLaunch,request_b);
    Check(checked_b.readiness==LaunchReadiness::Ready && Read(preferences)==saved_a &&
          checked_b.build_root==build_a.wstring(),
          "Check of a newly chosen folder is read-only and reports the saved folder");
    const auto saved=controller.Dispatch(UiAction::SaveSettings,request_b);
    Check(saved.build_root==build_b.wstring() && Read(preferences)!=saved_a,
          "saving the checked setup persists the new folder");
    const auto saved_b=Read(preferences);
    const auto late=controller.Dispatch(UiAction::CheckLaunch,request_a);
    Check(late.readiness==LaunchReadiness::Ready && Read(preferences)==saved_b && late.build_root==build_b.wstring(),
          "a late check of the previous folder never reverts the saved new folder");
    const auto again=controller.Dispatch(UiAction::CheckLaunch,request_b);
    Check(again.readiness==LaunchReadiness::Ready && Read(preferences)==saved_b,
          "a second check of the new folder keeps it saved");
  }
  auto reopened=OpenPreferenceStore((matrix/L"store").wstring()); if(!reopened) return false;
  Check(std::filesystem::path(reopened->preferences().build_root)==build_b,
        "reopening the launcher keeps the newly chosen folder");
  LauncherController restarted(std::move(*reopened));
  Check(restarted.Dispatch(UiAction::Refresh,{}).build_root==build_b.wstring(),
        "restarted launcher shows the newly chosen folder");
  return true;
}

// KI-050 (M9-006): the same stock launch with Steam/SDL variables in the
// launcher environment. Forced Windows and forced Wine both pass them through.
// KI-053 is deferred (SDK without Vulkan), so both command lines are identical
// to the main launch, including --gpu_backend=d3d12.
bool ProtonLaunchMatrix(const std::filesystem::path &root,const std::filesystem::path &build,
                        const std::filesystem::path &game,const std::string &windows_args) {
  const auto matrix=root/L"proton-launch";
  for(const auto &path:{matrix,matrix/L"store",matrix/L"profiles"}) if(!CreateDirectoryW(path.c_str(),nullptr)) return false;
  auto store=OpenPreferenceStore((matrix/L"store").wstring()); if(!store) return false;
  Preferences p; p.build_root=U16(build); p.game_root=U16(game); p.gpu_name=u"Fixture"; p.render_target=1440;
  auto profile=CreateManagedProfile(p,(matrix/L"profiles").wstring(),u"Proton fixture",store->directory());
  if(!profile) return false;
  p.library.entries.push_back(*profile); p.library.selected_id=profile->id;
  if(!store->Save(p)) return false;
  const std::filesystem::path profile_root(profile->root);
  std::optional<LauncherController> controller;
  controller.emplace(std::move(*store));
  const std::array<std::pair<const wchar_t*,const wchar_t*>,3> steam{{
      {L"SteamDeck",L"1"},{L"SDL_GAMECONTROLLER_ALLOW_STEAM_VIRTUAL_GAMEPAD",L"1"},
      {L"SDL_GAMECONTROLLERCONFIG",L"fixture,Steam Virtual Gamepad,platform:Windows=x,"}}};
  for(const auto &[name,value]:steam) if(!SetEnvironmentVariableW(name,value)) return false;
  std::set<std::filesystem::path> seen;
  bool completed=true;
  for(const bool wine:{false,true}) {
    mcla::platform::SetWineOverrideForTesting(wine?1:0);
    const auto started=controller->Dispatch(UiAction::Play,Settings(p));
    std::filesystem::path session;
    for(const auto &entry:std::filesystem::directory_iterator(profile_root/L"sessions"))
      if(!seen.contains(entry.path())) session=entry.path();
    seen.insert(session);
    bool ready=false;
    const auto began=GetTickCount64();
    while(started.running && !session.empty() && GetTickCount64()-began<5000) {
      if(Read(session/L"fixture-ready.txt")=="ROOTS_ENV_SETTINGS_SENTINEL_PASS\n") { ready=true; break; }
      if(!controller->Dispatch(UiAction::Refresh,{}).running) break;
      Sleep(5);
    }
    if(!ready) std::wcerr<<started.status<<L'\n';
    const auto args=Read(session/L"fixture-args.txt");
    // The child returns 88/98 unless exactly the 3 variables arrive intact.
    Check(ready && args==windows_args && args.find("\n--gpu_backend=d3d12\n")!=args.npos,
          wine?"forced Wine: Steam/SDL variables reach the child; command line identical (d3d12, KI-053 deferred)":
               "forced Windows: Steam/SDL variables reach the child; command line identical (d3d12)");
    const auto notice=started.status.find(L" Steam/SDL environment passed through: 3 variables.");
    Check(notice!=std::wstring::npos && started.status.find(L"passed through",notice+40)==std::wstring::npos &&
          started.status.find(L"Proton:")==std::wstring::npos,
          "status names the pass-through count once, without a Proton prefix");
    if(!session.empty()) NewFile(session/L"finish.signal","FINISH_FIXTURE\n");
    const auto finishing=GetTickCount64();
    while(controller->running() && GetTickCount64()-finishing<10000) { controller->Dispatch(UiAction::Refresh,{}); Sleep(5); }
    completed&=ready && !controller->running() && Read(session/L"state.txt")=="complete\nexit 0\n";
    // The fake child creates this exact marker with CREATE_NEW; remove only it
    // so the second launch of the same profile can write it again.
    DeleteFileW((profile_root/L"user"/L"fixture-save.bin").c_str());
  }
  mcla::platform::SetWineOverrideForTesting(-1);
  for(const auto &[name,value]:steam) SetEnvironmentVariableW(name,nullptr);
  Check(completed,"both Proton-matrix sessions complete normally");
  controller.reset();
  // KI-051 through the real controller: an empty saved GPU shows the default
  // adapter of the real inventory (or stays empty without one).
  {
    auto empty_store=OpenPreferenceStore((matrix/L"store").wstring()); if(!empty_store) return false;
    auto prefs=empty_store->preferences(); prefs.gpu_name.clear();
    if(!empty_store->Save(prefs)) return false;
    LauncherController fresh(std::move(*empty_store));
    const auto view=fresh.Dispatch(UiAction::Refresh,{});
    const bool listed=std::find(view.gpu_names.begin(),view.gpu_names.end(),view.gpu_name)!=view.gpu_names.end();
    Check(view.gpu_names.empty()?view.gpu_name.empty():listed,
          "empty saved GPU defaults to an adapter of the real inventory");
  }
  return completed;
}

// M9-005: a build whose signed ticket carries `capabilities unlocked,1440p`
// offers Unlocked on CHECK SETUP and START GAME; ungranted gated options stay
// refused with the unchanged texts, and an invalid ticket refuses admission.
bool TicketGrantMatrix(const std::filesystem::path &root,
                       const std::filesystem::path &build_a,
                       const std::filesystem::path &game) {
  const auto matrix=root/L"ticket-grant";
  const auto granted=matrix/L"granted-build", forged=matrix/L"forged-build", unknown=matrix/L"unknown-token-build";
  for(const auto &path:{matrix,granted,forged,unknown,matrix/L"store",matrix/L"profiles"})
    if(!CreateDirectoryW(path.c_str(),nullptr)) return false;
  FixtureSigner signer, other;
  if(signer.public_blob.empty() || other.public_blob.empty()) return false;
  const auto stage=[&](const std::filesystem::path &build,const std::string &ticket) {
    if(ticket.empty() || !CopyFileW((build_a/L"mcla.exe").c_str(),(build/L"mcla.exe").c_str(),TRUE) ||
       !NewFile(build/L"mcla_crash_handler.exe","ticket grant fixture\n") ||
       !NewFile(build/L"mcla-test-build.ticket",ticket)) return false;
    const auto host=HashFile(build/L"mcla.exe"), helper=HashFile(build/L"mcla_crash_handler.exe"),
        signed_ticket=HashFile(build/L"mcla-test-build.ticket");
    if(!host || !helper || !signed_ticket) return false;
    // Basename order: '-' < '.' < '_'.
    return NewFile(build/L"mcla-build.manifest","MCLA-DEV-BUILD-V1\n"+
        *signed_ticket+" "+std::to_string(ticket.size())+" mcla-test-build.ticket\n"+
        *host+" "+std::to_string(std::filesystem::file_size(build/L"mcla.exe"))+" mcla.exe\n"+
        *helper+" "+std::to_string(std::filesystem::file_size(build/L"mcla_crash_handler.exe"))+" mcla_crash_handler.exe\n");
  };
  const auto host=HashFile(build_a/L"mcla.exe"); if(!host) return false;
  const std::string row="MCLA-TEST-BUILD-V2\n"+*host+" 1893456000\n";
  if(!stage(granted,signer.Sign(row+"capabilities unlocked,1440p\n")) ||
     !stage(forged,other.Sign(row+"capabilities unlocked,1440p\n")) ||
     !stage(unknown,signer.Sign(row+"capabilities unlocked,60fps\n"))) return false;
  auto store=OpenPreferenceStore((matrix/L"store").wstring()); if(!store) return false;
  Preferences p; p.build_root=U16(granted); p.game_root=U16(game); p.gpu_name=u"Fixture"; p.render_target=1440;
  auto profile=CreateManagedProfile(p,(matrix/L"profiles").wstring(),u"Ticket grant",store->directory());
  if(!profile) return false;
  p.library.entries.push_back(*profile); p.library.selected_id=profile->id;
  if(!store->Save(p)) return false;
  const std::filesystem::path profile_root(profile->root);
  LauncherController controller(std::move(*store));
  // Without the fixture key the ticket does not authenticate: refused, not ignored.
  {
    const auto unkeyed=controller.Dispatch(UiAction::CheckLaunch,Settings(p));
    Check(unkeyed.readiness==LaunchReadiness::Blocked && unkeyed.readiness_reason.find(L"Build ticket refused")!=std::wstring::npos,
          "a ticket that does not authenticate refuses admission");
  }
  SetBuildTicketKeyForTest(signer.public_blob);
  const std::wstring notice=L"Admitted by the signed build ticket.";
  const auto check=[&](TimingMode timing,uint32_t target,LaunchReadiness expected,const char *label) {
    auto request=Settings(p); request.timing=timing; request.render_target=target;
    const auto view=controller.Dispatch(UiAction::CheckLaunch,request);
    Check(view.readiness==expected && !controller.running(),label);
    return view;
  };
  for(const auto target:{720u,1440u}) {
    const auto stock=check(TimingMode::Stock,target,LaunchReadiness::Ready,"granted build: stock 720p/1440p Ready");
    Check(stock.status.find(notice)==std::wstring::npos,"ungated stock check does not claim the ticket grant");
  }
  for(const auto target:{1080u,2160u}) {
    const auto refused=check(TimingMode::Stock,target,LaunchReadiness::Blocked,"ungranted 1080p/2160p stay Blocked");
    Check(refused.readiness_reason.find(L"1080p/2160p require the render-target-tested build")!=std::wstring::npos,
          "ungranted target keeps the unchanged refusal text");
  }
  for(const auto target:{720u,1440u}) {
    const auto unlocked=check(TimingMode::Unlocked,target,LaunchReadiness::Ready,"granted Unlocked is Ready at 720p/1440p");
    Check(unlocked.status.find(notice)!=std::wstring::npos,"CHECK SETUP names the signed build ticket");
    Check(unlocked.status.find(L"Owner-admitted")==std::wstring::npos,"grant is not reported as owner admission");
  }
  const auto unlocked_1080=check(TimingMode::Unlocked,1080,LaunchReadiness::Blocked,"Unlocked at ungranted 1080p is Blocked");
  Check(unlocked_1080.readiness_reason.find(L"render-target-tested build")!=std::wstring::npos,
        "Unlocked grant never implies a render target");
  {
    auto request=Settings(p); request.timing=TimingMode::Unlocked; request.build_root=forged.wstring();
    const auto view=controller.Dispatch(UiAction::CheckLaunch,request);
    Check(view.readiness==LaunchReadiness::Blocked && view.readiness_reason.find(L"Build ticket refused")!=std::wstring::npos,
          "a ticket signed by another key refuses admission");
    request.timing=TimingMode::Stock;
    Check(controller.Dispatch(UiAction::CheckLaunch,request).readiness==LaunchReadiness::Blocked,
          "an unauthenticated ticket refuses even stock instead of being ignored");
    request.build_root=unknown.wstring();
    const auto token=controller.Dispatch(UiAction::CheckLaunch,request);
    Check(token.readiness==LaunchReadiness::Blocked && token.readiness_reason.find(L"capability token")!=std::wstring::npos,
          "an unknown capability token makes the ticket invalid");
  }
  // START GAME on the granted build records the grant in capabilities.txt.
  auto play=Settings(p); play.timing=TimingMode::Unlocked;
  const auto started=controller.Dispatch(UiAction::Play,play);
  Check(started.running && controller.running(),"granted Unlocked starts the synthetic child");
  if(!controller.running()) { std::wcerr<<started.status<<L'\n'; SetBuildTicketKeyForTest({}); return false; }
  const auto session=OnlySession(profile_root);
  bool ready=false;
  const auto began=GetTickCount64();
  do {
    if(Read(session/L"fixture-ready.txt")=="ROOTS_ENV_SETTINGS_SENTINEL_PASS\n") { ready=true; break; }
    if(!controller.Dispatch(UiAction::Refresh,{}).running) break;
    Sleep(5);
  } while(GetTickCount64()-began<5000);
  Check(ready,"child accepts the granted Unlocked arguments and record");
  const auto record=Read(session/L"capabilities.txt");
  const auto caps=RecordFields(record,"MCLA-LAUNCHER-CAPABILITIES-V1\n");
  Check(caps.size()==19 && caps.at("timing")=="unlocked" && caps.at("guest_vblank_hz")=="240" &&
        caps.at("admission")=="ticket-grant" && caps.at("render_target")=="2560x1440",
        "capabilities.txt records admission ticket-grant");
  Check(record.ends_with("\nadmission ticket-grant\n"),"grant is the record's last key");
  if(!session.empty() && !NewFile(session/L"finish.signal","FINISH_FIXTURE\n")) return false;
  const auto finishing=GetTickCount64();
  while(controller.running() && GetTickCount64()-finishing<10000) { controller.Dispatch(UiAction::Refresh,{}); Sleep(5); }
  Check(!controller.running() && !controller.completion_failed() && Read(session/L"state.txt")=="complete\nexit 0\n",
        "ticket-granted session completes normally");
  SetBuildTicketKeyForTest({});
  return ready;
}

bool CollectionParentMatrix(const std::filesystem::path &root,
                            const std::filesystem::path &build,
                            const std::filesystem::path &game) {
  const auto matrix=root/L"collection-hint", local=matrix/L"store";
  const auto a=matrix/L"collection-a", b=matrix/L"collection-b", c=matrix/L"collection-c";
  for(const auto &path:{matrix,local,a,b,c}) if(!CreateDirectoryW(path.c_str(),nullptr)) return false;
  auto store=OpenPreferenceStore(local.wstring()); if(!store) return false;
  Preferences p; p.build_root=U16(build); p.game_root=U16(game); p.gpu_name=u"Fixture";
  auto original=CreateManagedProfile(p,a.wstring(),u"Original",store->directory()); if(!original) return false;
  p.library.entries.push_back(*original); p.library.selected_id=original->id;
  auto external=CreateManagedProfile(p,c.wstring(),u"Register later",store->directory()); if(!external) return false;
  if(!store->Save(p)) return false;
  const std::filesystem::path original_root(original->root);
  const auto hint=local/L"collection-parent.dat";
  auto controller=std::make_unique<LauncherController>(std::move(*store));
  const auto readonly_hint=[&](const std::wstring &expected,const char *label) {
    const auto before=FixtureInventory(matrix);
    const auto view=controller->Dispatch(UiAction::Refresh,{});
    controller->Dispatch(UiAction::CheckLaunch,Settings(p));
    const auto after=FixtureInventory(matrix);
    Check(view.collection_parent==expected,label);
    Check(before && after && *before==*after,"collection hint Refresh and Check never create repair or save files");
  };
  readonly_hint(a.wstring(),"old preferences without optional hint infer acknowledged profile collection not user folder");
  Check(!std::filesystem::exists(hint),"fallback does not migrate old preferences or auto-save a hint");
  UiRequest create; create.profile_root=b.wstring(); create.profile_label=L"Created in B";
  const auto created=controller->Dispatch(UiAction::CreateProfile,create);
  Check(created.library.entries.size()==2 && created.library.selected_id==original->id &&
      created.collection_parent==b.wstring() && std::filesystem::exists(hint),
      "explicit create remembers canonical collection without changing selected profile");
  if(created.library.entries.size()!=2 || !std::filesystem::exists(hint)) return false;
  const auto saved_hint=Read(hint), saved_preferences=Read(local/L"preferences.dat");
  controller.reset();
  auto reopened=OpenPreferenceStore(local.wstring()); if(!reopened) return false;
  Check(reopened->preferences().library.entries.size()==2 &&
      reopened->preferences().library.selected_id==original->id && Read(local/L"preferences.dat")==saved_preferences,
      "hint sidecar survives ordinary version-one preference reload without schema or byte changes");
  controller=std::make_unique<LauncherController>(std::move(*reopened));
  readonly_hint(b.wstring(),"remembered collection wins over selected profile fallback after reopen");
  UiRequest failed=create; failed.profile_root=c.wstring(); failed.profile_label=L"";
  controller->Dispatch(UiAction::CreateProfile,failed);
  controller->Dispatch(UiAction::DuplicateProfile,failed);
  failed.profile_label=L"Failed import"; failed.legacy_source_root=(matrix/L"missing/user").wstring();
  controller->Dispatch(UiAction::ImportLegacy,failed);
  failed.legacy_source_root=(matrix/L"missing-snapshot").wstring();
  controller->Dispatch(UiAction::RestoreSnapshot,failed);
  Check(Read(hint)==saved_hint,"failed create duplicate import and restore never remember requested parent");
  UiRequest registration; registration.profile_root=std::filesystem::path(external->root).wstring();
  registration.profile_label=L"External existing";
  const auto registered=controller->Dispatch(UiAction::RegisterManaged,registration);
  Check(registered.library.entries.size()==3 && registered.collection_parent==b.wstring() && Read(hint)==saved_hint,
      "registering arbitrary existing root does not change collection hint");
  if(!MoveFileExW(hint.c_str(),(matrix/L"preserved-valid-hint.dat").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  const auto utf8=[](const std::filesystem::path &path) {
    const auto encoded=path.u8string(); return std::string(encoded.begin(),encoded.end());
  };
  const std::string prefix="MCLA-COLLECTION-PARENT-V1\n";
  const std::vector<std::string> invalid_hints{
      "unknown version",prefix+std::string(1,static_cast<char>(0xff)),
      prefix+utf8(matrix/L"missing"),prefix+utf8(original_root/L"user"),
      prefix+utf8(build),prefix+utf8(local),prefix+"C:\\"};
  unsigned index=0;
  for(const auto &bytes:invalid_hints) {
    if(!NewFile(hint,bytes)) return false;
    readonly_hint(a.wstring(),"malformed unavailable nested or protected hint is ignored in favor of valid fallback");
    if(!MoveFileExW(hint.c_str(),(matrix/(L"rejected-hint-"+std::to_wstring(index++)+L".dat")).c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  }
  const auto linked=matrix/L"linked-hint-source.dat";
  if(!NewFile(linked,saved_hint) || !CreateHardLinkW(hint.c_str(),linked.c_str(),nullptr)) return false;
  readonly_hint(a.wstring(),"unsafe hardlinked hint is ignored without modification");
  if(!MoveFileExW(hint.c_str(),(matrix/L"rejected-linked-hint.dat").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  const auto marker=original_root/L"managed-profile.dat";
  if(!MoveFileExW(marker.c_str(),(matrix/L"preserved-managed-marker.dat").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  readonly_hint(L"","missing managed marker prevents fallback from unacknowledged selected root");
  if(!MoveFileExW((matrix/L"preserved-managed-marker.dat").c_str(),marker.c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  // A failed optional hint write must not misreport completed profile creation.
  if(!CreateDirectoryW(hint.c_str(),nullptr)) return false;
  const auto warned=controller->Dispatch(UiAction::CreateProfile,create);
  Check(warned.library.entries.size()==4 && warned.status.find(L"profile operation succeeded")!=std::wstring::npos &&
      std::filesystem::is_directory(hint) && warned.library.selected_id==original->id,
      "hint publication failure preserves successful creation and reports explicit warning");
  if(!MoveFileExW(hint.c_str(),(matrix/L"rejected-hint-directory").c_str(),MOVEFILE_WRITE_THROUGH)) return false;
  UiRequest copy; copy.profile_root=c.wstring(); copy.profile_label=L"Copy to C";
  const auto copied=controller->Dispatch(UiAction::DuplicateProfile,copy);
  Check(copied.library.entries.size()==5 && copied.collection_parent==c.wstring() &&
      copied.library.selected_id==original->id && std::filesystem::exists(hint),
      "successful duplicate remembers new collection while preserving selected source");
  return true;
}
} // namespace

int wmain(int argc, wchar_t **argv) {
  for (int i = 1; i < argc; ++i)
    if (std::wstring_view(argv[i]) == L"--mcla_launcher_fixture=true") return FakeChild(argc, argv);
  if (argc != 1) return 2;
  std::array<unsigned char, 16> random{};
  if (BCryptGenRandom(nullptr, random.data(), static_cast<ULONG>(random.size()), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) return 2;
  std::wstring name = L"mcla-controller-test-";
  for (const auto b : random) { name += L"0123456789abcdef"[b >> 4]; name += L"0123456789abcdef"[b & 15]; }
  const auto root = std::filesystem::temp_directory_path() / name;
  if (!CreateDirectoryW(root.c_str(), nullptr)) return 2;
  const mcla::test::OwnedTempFixture cleanup(root.wstring(), L"mcla-controller-test-");
  std::wcout << L"Owned synthetic controller fixture (removed on exit): " << root.wstring() << L'\n';
  const auto build = root / L"build", game = root / L"game", bad_build = root / L"bad-build";
  for (const auto &path : {build, game, bad_build, root / L"store-a", root / L"store-b", root / L"store-c", root / L"profiles"})
    if (!CreateDirectoryW(path.c_str(), nullptr)) return 2;
  std::array<wchar_t, 32768> executable{};
  const DWORD length = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
  if (!length || length >= executable.size() ||
      !CopyFileW(std::wstring(executable.data(), length).c_str(), (build / L"mcla.exe").c_str(), TRUE)) return 2;
  const auto hash = HashFile(build / L"mcla.exe");
  if (!hash) return 2;
  const std::string manifest = "MCLA-DEV-BUILD-V1\n" + *hash + " " +
      std::to_string(std::filesystem::file_size(build / L"mcla.exe")) + " mcla.exe\n" +
      "BA7816BF8F01CFEA414140DE5DAE2223B00361A396177A9CB410FF61F20015AD 3 mcla_crash_handler.exe\n";
  if (!NewFile(build / L"mcla_crash_handler.exe", "abc") ||
      !NewFile(build / L"mcla-build.manifest", manifest) ||
      !NewFile(game / L"default.xex", "abc") ||
      !NewFile(bad_build / L"mcla-build.manifest", "MALFORMED_FIXTURE_BUILD\n")) return 2;
  auto store_a = OpenPreferenceStore((root / L"store-a").wstring());
  auto store_b = OpenPreferenceStore((root / L"store-b").wstring());
  auto store_c = OpenPreferenceStore((root / L"store-c").wstring());
  if (!store_a || !store_b || !store_c) return 2;
  Preferences p;
  p.build_root = U16(build); p.game_root = U16(game); p.gpu_name = u"Fixture";
  p.render_target = 1440;
  auto main_profile = CreateManagedProfile(p, (root / L"profiles").wstring(), u"Main fixture", store_a->directory());
  if (!main_profile) { std::wcerr << main_profile.error() << L'\n'; return 2; }
  p.library.entries.push_back(*main_profile);
  p.library.selected_id = main_profile->id;
  auto other_profile = CreateManagedProfile(p, (root / L"profiles").wstring(), u"Other fixture", store_a->directory());
  if (!other_profile) return 2;
  p.library.entries.push_back(*other_profile);
  if (!store_a->Save(p) || !store_b->Save(p)) return 2;
  auto malformed = p;
  malformed.build_root = U16(bad_build);
  malformed.library.selected_id = other_profile->id;
  if (!store_c->Save(malformed)) return 2;
  const std::filesystem::path main_root(main_profile->root), other_root(other_profile->root);
  LauncherController first(std::move(*store_a)), contender(std::move(*store_b)), rejected(std::move(*store_c));
  const auto request = Settings(p);
  const auto prefs_before_verify = Read(root / L"store-a/preferences.dat");
  auto verify_request=request; verify_request.fullscreen=!request.fullscreen;
  const auto verified=first.Dispatch(UiAction::VerifyRoots,verify_request);
  Check(!verified.verification_failed,"successful explicit verification reports structured success");
  const auto manifest_hash=HashFile(build / L"mcla-build.manifest");
  Check(manifest_hash && verified.status.find(std::wstring(manifest_hash->begin(),manifest_hash->end()))!=std::wstring::npos &&
      !first.running() && std::filesystem::is_empty(main_root / L"sessions"), "read-only verify exposes exact build identity without child or session");
  Check(verified.fullscreen==verify_request.fullscreen && Read(root / L"store-a/preferences.dat")==prefs_before_verify,
      "verify retains unsaved form settings without persisting them");
  auto bad_verify=request; bad_verify.build_root=bad_build.wstring();
  const auto verify_failed=first.Dispatch(UiAction::VerifyRoots,bad_verify);
  Check(verify_failed.verification_failed,"failed explicit verification invalidates previous UI readiness");
  Check(verify_failed.status.find(L"Integrity verified")==std::wstring::npos && !first.running() &&
      Read(root / L"store-a/preferences.dat")==prefs_before_verify, "rejected verify does not claim integrity or mutate preferences");
  const auto initial = first.Dispatch(UiAction::Play, request);
  Check(initial.running && first.running(), "real controller starts only the synthetic self-child");
  Check(initial.status.find(L"passed through") == std::wstring::npos,
        "no Steam/SDL variables in the launcher environment: no pass-through notice");
  Check(initial.readiness==LaunchReadiness::Running &&
        first.Dispatch(UiAction::CheckLaunch,request).readiness==LaunchReadiness::Running,
        "owned running session overrides readiness and refuses another preflight");
  if (!first.running()) { std::wcerr << initial.status << L'\n'; return 1; }
  const auto session = OnlySession(main_root);
  Check(!session.empty(), "one exact session created");
  if (session.empty()) return 1;
  bool ready = false;
  const auto began = GetTickCount64();
  do {
    if (Read(session / L"fixture-ready.txt") == "ROOTS_ENV_SETTINGS_SENTINEL_PASS\n") { ready = true; break; }
    const auto ui = first.Dispatch(UiAction::Refresh, {});
    if (!ui.running) { std::wcerr << ui.status << L'\n'; break; }
    Sleep(5);
  } while (GetTickCount64() - began < 5000);
  Check(ready, "child independently verifies exact roots environment settings and comment sentinel");
  if (!ready) return 1;
  const auto windows_args = Read(session / L"fixture-args.txt");
  Check(windows_args.find("\n--gpu_backend=d3d12\n--xam_user_signin_state=1\n") != windows_args.npos,
        "stock command line keeps --gpu_backend=d3d12 in place on Windows");
  const auto blocked = contender.Dispatch(UiAction::Play, request);
  Check(!blocked.running && !contender.running(), "second controller cannot write same profile");
  Check(OnlySession(main_root) == session, "lock rejection does not create another session");
  auto changed = request; changed.render_target = 720; changed.vsync = false;
  const auto settings_blocked = first.Dispatch(UiAction::SaveSettings, changed);
  Check(settings_blocked.running && settings_blocked.render_target == 1440 && settings_blocked.vsync,
        "settings cannot change during owned session");
  UiRequest change_profile; change_profile.selected_profile_id = other_profile->id;
  const auto selection_blocked = first.Dispatch(UiAction::SelectProfile, change_profile);
  Check(selection_blocked.running && selection_blocked.library.selected_id == main_profile->id,
        "profile selection blocked while session owns save");
  UiRequest live_rename; live_rename.profile_label = L"Must not apply"; live_rename.in_game_name = L"MustNotApply";
  const auto live_label = first.Dispatch(UiAction::RenameLabel, live_rename);
  const auto live_name = first.Dispatch(UiAction::RenameInGameName, live_rename);
  Check(live_label.running && live_name.running && live_label.library.entries.front().label == main_profile->label &&
      live_name.in_game_name == L"User" && std::filesystem::is_empty(main_root / L"backups"),
      "both rename actions are blocked while owned child holds the profile");
  const auto bad = rejected.Dispatch(UiAction::Play, Settings(malformed));
  Check(!bad.running && !rejected.running() && std::filesystem::is_empty(other_root / L"sessions"),
        "malformed build rejected before child/session creation");
  Check(std::filesystem::is_empty(other_root / L"user"), "unselected other profile remains untouched");
  const HANDLE attempted = CreateFileW((build / L"mcla.exe").c_str(), GENERIC_WRITE,
      FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(attempted == INVALID_HANDLE_VALUE, "verified build remains pinned through owned child");
  if (attempted != INVALID_HANDLE_VALUE) CloseHandle(attempted);
  const HANDLE config_write = CreateFileW((session / L"managed.toml").c_str(), GENERIC_WRITE,
      FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(config_write == INVALID_HANDLE_VALUE, "fake child retains immutable sentinel like managed host");
  if (config_write != INVALID_HANDLE_VALUE) CloseHandle(config_write);
  Check(NewFile(session / L"finish.signal", "FINISH_FIXTURE\n"), "explicit owned fixture finish signal");
  const auto finishing = GetTickCount64();
  while (first.running() && GetTickCount64() - finishing < 10000) {
    first.Dispatch(UiAction::Refresh, {});
    Sleep(5);
  }
  Check(!first.running(), "controller waits for all job children then finishes");
  const auto final = first.Dispatch(UiAction::Refresh, {});
  if (first.running()) { std::wcerr << final.status << L'\n'; return 1; }
  Check(!first.completion_failed(), "successful fixture reports no finalization failure");
  Check(Read(session / L"state.txt") == "complete\nexit 0\n", "complete session exact normal-exit receipt");
  {
    // M9-005 post-session report: only completed packages of this session.
    const auto diagnostics = main_root / L"diagnostics" / session.filename();
    const auto report = Read(diagnostics / L"report.txt");
    Check(!final.report_folder.empty() &&
          std::filesystem::equivalent(std::filesystem::path(final.report_folder), diagnostics),
          "finished session with a package offers its own diagnostics folder");
    Check(final.report_prompt.starts_with(L"3 reports were recorded in this session (1 wheel report).") &&
          final.report_prompt.find(L"has its own report.txt") != std::wstring::npos,
          "prompt counts only the completed packages and the wheel report");
    Check(report.starts_with("MCLA-R TEST REPORT\n") && report.find("\nmode stock\n") != report.npos &&
          report.find("\nrender_target 2560x1440\n") != report.npos &&
          report.find("  live/live-fixture-1  general\n  live/live-fixture-3  wheel\n"
                      "  live/live-fixture-4  general\n") != report.npos &&
          report.find(".partial") == report.npos &&
          report.find("\nexit_code 0\n") != report.npos,
          "report.txt is prefilled with build facts and the package list");
    const auto receipt_build = RecordFields(Read(session / L"launch-receipt.txt"), "MCLA-MANAGED-SESSION-V1\n");
    const std::string facts = "build " + (receipt_build.contains("build") ? receipt_build.at("build") : std::string("?")) +
        "\nmode stock\nrender_target 2560x1440\n";
    const auto created = Read(diagnostics / L"live/live-fixture-1/report.txt");
    const auto filled = Read(diagnostics / L"live/live-fixture-3/report.txt");
    Check(created.starts_with("MCLA-R TEST REPORT\n") && created.find("\npackage live-fixture-1\nkind live\ncategory general\n" +
          facts) != created.npos && created.find("\nexit_code 0\n") != created.npos,
          "launcher creates a per-package report.txt where the game wrote none");
    Check(filled.find("\nsource wheel-l2\n") != filled.npos && filled.find("\nwindow unknown\n" + facts) != filled.npos &&
          filled.find(std::string(report::kPendingSessionLine)) == filled.npos,
          "launcher fills the game's pending line with the session facts");
    Check(Read(diagnostics / L"live/live-fixture-4/report.txt") == "TESTER ANSWERS KEPT\n" &&
          !std::filesystem::exists(diagnostics / L"live/live-fixture-2.partial/report.txt"),
          "tester text is never overwritten and unfinished packages get no report");
    const auto opened = first.Dispatch(UiAction::OpenReportFolder, {});
    Check(opened.report_folder.empty() && opened.report_prompt.empty(), "opening the folder clears the prompt");
    first.Dispatch(UiAction::OpenReportFolder, {});
    Check(Read(diagnostics / L"report.txt") == report && Read(diagnostics / L"live/live-fixture-3/report.txt") == filled,
          "a second open neither rewrites nor duplicates the reports");
  }
  Check(Read(session / L"before-snapshot.txt") == "MCLA-SAVE-SNAPSHOT-V1\n" &&
      Read(session / L"after-snapshot.txt").find("F ") != std::string::npos,
      "before and after full-tree snapshot manifests retained");
  Check(std::filesystem::is_empty(session / L"before-user") &&
      Read(session / L"after-user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n" &&
      Read(main_root / L"user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n", "snapshots preserve actual fixture user change");
  const auto provenance = Read(session / L"launch-receipt.txt");
  Check(provenance.find("profile " + main_profile->id + "\n") != provenance.npos &&
      provenance.find("\ngame ") != provenance.npos && provenance.find("\nscale 2\n") != provenance.npos &&
      provenance.find("\nvsync 1\n") != provenance.npos, "receipt binds profile game and effective settings");
  Check(provenance.find("\ncapability_policy 1\ncapability_record capabilities.txt\n")!=provenance.npos,
        "session explicitly references the versioned capability contract");
  const auto capability_fields=RecordFields(Read(session/L"capabilities.txt"),"MCLA-LAUNCHER-CAPABILITIES-V1\n");
  Check(capability_fields.size()==17 && capability_fields.at("fixed60_available")=="false" &&
      capability_fields.at("world_validation")=="not-certified-by-policy",
      "capability receipt makes no unsupported timing or world certification claim");
  Check(Read(build / L"mcla-build.manifest") == manifest && Read(game / L"default.xex") == "abc" &&
      HashFile(build / L"mcla.exe") == hash, "immutable synthetic build/game unchanged");
  Check(!std::filesystem::exists(build / L"mcla.toml") && !std::filesystem::exists(build / L"logs"),
        "nothing writes legacy config or build-local logs");
  auto final_profile = fs::OpenDirectory(main_root.wstring());
  if (final_profile) {
    auto released = fs::AcquireWriterLock(*final_profile);
    Check(released.has_value(), "profile writer lock released only after completed owned job");
  } else Check(false, "profile remains accessible");
  Check(std::filesystem::is_empty(other_root / L"user") && std::filesystem::is_empty(other_root / L"sessions"),
        "separate profile has no imported saves or sessions");
  const auto prefs_before_vsync = Read(root / L"store-a/preferences.dat");
  auto unsupported = request; unsupported.vsync = false;
  const auto vsync_rejected = first.Dispatch(UiAction::Play, unsupported);
  Check(!vsync_rejected.running && vsync_rejected.vsync && OnlySession(main_root) == session,
        "unvalidated VSync Off is rejected before another session or child");
  Check(!prefs_before_vsync.empty() && Read(root / L"store-a/preferences.dat") == prefs_before_vsync,
        "rejected VSync Off leaves authoritative preferences unchanged");

  Check(ExportControllerMatrix(root,first,request,*main_profile,*other_profile,session),
        "controller diagnostic export preview-confirm-cancel matrix completed");

  UiRequest rename_label; rename_label.profile_label = L"Renamed fixture label";
  const auto labeled = first.Dispatch(UiAction::RenameLabel, rename_label);
  const auto unchanged_identity = [&](const UiState &state) {
    if (state.library.selected_id != main_profile->id || state.library.entries.size() != 2) return false;
    for (const auto &entry : state.library.entries)
      if (entry.id == main_profile->id)
        return entry.root == main_profile->root && entry.label == u"Renamed fixture label";
    return false;
  };
  Check(unchanged_identity(labeled), "library rename changes label only, retaining selected ID and root");
  Check(labeled.in_game_name == L"User" && Read(main_root / L"user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n" &&
      !std::filesystem::exists(main_root / L"user/B13EBABEBABEBABE") && std::filesystem::is_empty(main_root / L"backups"),
      "library rename does not change the in-game name or user content");
  UiRequest invalid_name; invalid_name.in_game_name = L"../not allowed";
  const auto invalid_rename = first.Dispatch(UiAction::RenameInGameName, invalid_name);
  Check(invalid_rename.in_game_name == L"User" && unchanged_identity(invalid_rename) &&
      std::filesystem::is_empty(main_root / L"backups") &&
      !std::filesystem::exists(main_root / L"user/B13EBABEBABEBABE"), "invalid in-game rename rejected before user/archive writes");
  UiRequest rename_name; rename_name.in_game_name = L"FixtureName";
  const auto renamed = first.Dispatch(UiAction::RenameInGameName, rename_name);
  Check(renamed.in_game_name == L"FixtureName" && unchanged_identity(renamed),
        "in-game rename updates displayed name without changing ID root or library label");
  Check(Read(main_root / L"user/B13EBABEBABEBABE/local-display-name.txt") == "FixtureName" &&
      Read(main_root / L"user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n", "rename writes stable XUID name while preserving save marker");
  std::filesystem::path archive;
  size_t archive_count = 0;
  for (const auto &entry : std::filesystem::directory_iterator(main_root / L"backups")) {
    ++archive_count; archive = entry.path();
  }
  Check(archive_count == 1 && archive.filename().wstring().starts_with(L"rename-"), "successful rename retains one explicit archive");
  if (archive_count == 1) {
    Check(Read(archive / L"before-user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n" &&
        !std::filesystem::exists(archive / L"before-user/B13EBABEBABEBABE") &&
        Read(archive / L"after-user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n" &&
        Read(archive / L"after-user/B13EBABEBABEBABE/local-display-name.txt") == "FixtureName",
        "rename archives retain complete before and after user content");
    const auto before_rename = Read(archive / L"before-snapshot.txt"), after_rename = Read(archive / L"after-snapshot.txt");
    Check(before_rename == Read(session / L"after-snapshot.txt") &&
        after_rename.starts_with("MCLA-SAVE-SNAPSHOT-V1\n") && after_rename != before_rename,
        "rename snapshots bind prior save inventory and the changed complete tree");
    Check(Read(archive / L"rename-receipt.txt") == "MCLA-PROFILE-NAME-V1\nprofile " + main_profile->id +
        "\nold User\nnew FixtureName\n" && Read(archive / L"completed.txt").starts_with("rename\n") &&
        !std::filesystem::exists(main_root / L"pending-operation.dat"), "successful rename publishes receipt and completes pending operation");
  }
  UiRequest branch; branch.profile_label = L"Duplicate fixture"; branch.profile_root = (root / L"profiles").wstring();
  const auto duplicated = first.Dispatch(UiAction::DuplicateProfile, branch);
  Check(duplicated.library.entries.size() == 3 && duplicated.library.selected_id == main_profile->id,
        "duplicate registers one new profile without changing selected source");
  if (duplicated.library.entries.size() != 3) { std::wcerr << duplicated.status << L'\n'; return 1; }
  const auto duplicate_entry = duplicated.library.entries.back();
  const std::filesystem::path duplicate_root(duplicate_entry.root);
  Check(ValidOpaqueId(duplicate_entry.id) && duplicate_entry.id != main_profile->id && duplicate_entry.root != main_profile->root,
        "duplicate has its own opaque identity and independent root");
  Check(Read(duplicate_root / L"user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n" &&
      Read(duplicate_root / L"user/B13EBABEBABEBABE/local-display-name.txt") == "FixtureName" &&
      std::filesystem::is_empty(duplicate_root / L"sessions") && std::filesystem::is_empty(duplicate_root / L"backups"),
      "duplicate copies full current user tree but not source session or rename history");
  Check(Read(duplicate_root / L"import-receipt.txt") == Read(archive / L"after-snapshot.txt") &&
      Read(duplicate_root / L"branch-receipt.txt").find("\nmode duplicate\nsource-profile " + main_profile->id +
          "\nnew-profile " + duplicate_entry.id + "\n") != std::string::npos,
      "duplicate binds complete copied inventory and both identities");
  branch.profile_label = L"Empty snapshot restore";
  branch.legacy_source_root = (session / L"before-user").wstring();
  const auto restored = first.Dispatch(UiAction::RestoreSnapshot, branch);
  Check(restored.collection_parent==(root/L"profiles").wstring() &&
      std::filesystem::exists(root/L"store-a/collection-parent.dat"),
      "successful snapshot restore remembers its destination collection");
  Check(restored.library.entries.size() == 4 && restored.library.selected_id == main_profile->id,
        "restore registers an independent branch while keeping original selected");
  if (restored.library.entries.size() != 4) { std::wcerr << restored.status << L'\n'; return 1; }
  const auto restore_entry = restored.library.entries.back();
  const std::filesystem::path restore_root(restore_entry.root);
  Check(ValidOpaqueId(restore_entry.id) && restore_entry.id != main_profile->id && restore_entry.id != duplicate_entry.id &&
      restore_entry.root != main_profile->root && std::filesystem::is_empty(restore_root / L"user") &&
      std::filesystem::is_empty(restore_root / L"sessions") && std::filesystem::is_empty(restore_root / L"backups"),
      "empty before-session snapshot restores into a new empty identity without history");
  Check(Read(main_root / L"user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n" &&
      Read(main_root / L"user/B13EBABEBABEBABE/local-display-name.txt") == "FixtureName" &&
      Read(restore_root / L"import-receipt.txt") == "MCLA-SAVE-SNAPSHOT-V1\n",
      "restoring an empty snapshot never overwrites current original user data");
  const auto before_outside = Children(root / L"profiles");
  branch.profile_label = L"Must reject outside snapshot"; branch.legacy_source_root = (other_root / L"user").wstring();
  const auto outside = first.Dispatch(UiAction::RestoreSnapshot, branch);
  Check(outside.library.entries.size() == 4 && outside.library.selected_id == main_profile->id &&
      Children(root / L"profiles") == before_outside, "arbitrary source outside selected profile is rejected before creating a branch");

  // Fresh fixture-only forged archive: the receipt describes the genuine
  // before-rename tree, but this copy has one changed byte. Original evidence
  // remains intact and all failed destinations are preserved.
  const auto forged = main_root / L"backups/rename-11111111111111111111111111111111";
  if (!CreateDirectoryW(forged.c_str(), nullptr) || !CreateDirectoryW((forged / L"before-user").c_str(), nullptr) ||
      !NewFile(forged / L"before-user/fixture-save.bin", "GIXTURE_SAVE_ONLY\n") ||
      !NewFile(forged / L"before-snapshot.txt", Read(archive / L"before-snapshot.txt"))) return 2;
  const auto before_forged = Children(root / L"profiles");
  branch.profile_label = L"Must reject forged snapshot"; branch.legacy_source_root = (forged / L"before-user").wstring();
  const auto mismatched = first.Dispatch(UiAction::RestoreSnapshot, branch);
  Check(mismatched.library.entries.size() == 4 && mismatched.library.selected_id == main_profile->id,
        "changed snapshot byte rejects registration and preserves selected library identity");
  const auto after_forged = Children(root / L"profiles");
  std::filesystem::path incomplete;
  size_t new_incomplete = 0;
  for (const auto &path : after_forged) if (!before_forged.contains(path)) { ++new_incomplete; incomplete = path; }
  Check(new_incomplete == 1, "failed snapshot verification preserves exactly one incomplete destination");
  if (new_incomplete == 1) {
    Check(!std::filesystem::exists(incomplete / L"managed-profile.dat") &&
        std::filesystem::exists(incomplete / L"import-in-progress.dat") &&
        Read(incomplete / L"user/fixture-save.bin") == "GIXTURE_SAVE_ONLY\n",
        "failed restore never publishes completed profile marker or deletes rejected copy");
  }
  Check(Read(forged / L"before-user/fixture-save.bin") == "GIXTURE_SAVE_ONLY\n" &&
      Read(main_root / L"user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n", "failed restore preserves source and original live data");
  Check(NewFile(main_root / L"pending-operation.dat", "fixture-owned-incomplete-operation\n"),
        "prepare explicit incomplete-operation blocker in fixture only");
  const auto pending_blocked = first.Dispatch(UiAction::Play, request);
  Check(!pending_blocked.running && !first.running() && OnlySession(main_root) == session &&
      Read(main_root / L"pending-operation.dat") == "fixture-owned-incomplete-operation\n",
      "pending operation rejects launch without child session deletion or automatic recovery");
  Check(Read(main_root / L"user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n" &&
      Read(main_root / L"user/B13EBABEBABEBABE/local-display-name.txt") == "FixtureName" &&
      std::filesystem::is_empty(other_root / L"user") && std::filesystem::is_empty(other_root / L"backups"),
      "blocked launch preserves renamed profile and does not affect separate profile");
  branch.profile_label = L"Must reject uncertain duplicate";
  const auto before_pending_duplicate = Children(root / L"profiles");
  const auto uncertain = first.Dispatch(UiAction::DuplicateProfile, branch);
  Check(uncertain.library.entries.size() == 4 && uncertain.library.selected_id == main_profile->id &&
      Children(root / L"profiles") == before_pending_duplicate, "pending operation prevents copying uncertain live user data");
  branch.profile_label = L"Verified recovery branch"; branch.legacy_source_root = (archive / L"after-user").wstring();
  const auto recovered = first.Dispatch(UiAction::RestoreSnapshot, branch);
  Check(recovered.library.entries.size() == 5 && recovered.library.selected_id == main_profile->id,
        "pending operation still permits restore from independently verified archived snapshot");
  if (recovered.library.entries.size() == 5) {
    const auto &recovery_entry = recovered.library.entries.back();
    const std::filesystem::path recovery_root(recovery_entry.root);
    Check(ValidOpaqueId(recovery_entry.id) && recovery_entry.id != main_profile->id &&
        Read(recovery_root / L"user/fixture-save.bin") == "FIXTURE_SAVE_ONLY\n" &&
        Read(recovery_root / L"user/B13EBABEBABEBABE/local-display-name.txt") == "FixtureName" &&
        Read(recovery_root / L"import-receipt.txt") == Read(archive / L"after-snapshot.txt"),
        "recovery branch contains complete verified snapshot with new opaque identity");
  }
  Check(Read(main_root / L"pending-operation.dat") == "fixture-owned-incomplete-operation\n" &&
      Read(main_root / L"user/B13EBABEBABEBABE/local-display-name.txt") == "FixtureName" &&
      OnlySession(main_root) == session, "recovery never clears original blocker overwrites source or starts a child");
  Check(CrossBuildMatrix(root, build, game), "cross-build matrix completed without fixture setup failure");
  Check(ReadOnlyPreflightMatrix(root, build, game, bad_build), "read-only launch preflight matrix completed");
  Check(SupportDirectoryMatrix(root,build,game,bad_build),"support directory repair matrix completed");
  Check(CollectionParentMatrix(root,build,game),"optional collection parent hint matrix completed");
  Check(FolderChoiceMatrix(root,build,game),"folder choice persistence matrix completed");
  Check(TicketGrantMatrix(root,build,game),"signed ticket capability grant matrix completed");
  Check(ProtonLaunchMatrix(root,build,game,windows_args),"Proton launch matrix completed");
  Check(GpuBackendArgument(false)==L"--gpu_backend=d3d12" && GpuBackendArgument(true)==L"--gpu_backend=d3d12",
        "backend argument: d3d12 everywhere until a Vulkan-enabled SDK (KI-053 deferred)");
  std::cout << "Launcher controller: " << checks << " checks, " << failures << " failures\n";
  return failures ? 1 : 0;
}
