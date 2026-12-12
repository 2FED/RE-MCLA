#pragma once

#include "mcla_launcher_capabilities.h"
#include <nlohmann/json.hpp>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace mcla::launcher::diagnostic_export {

struct ExportMetadataInput {
  std::string_view profile_id, session_receipt, session_state, manifest, diagnostic_state, capabilities;
  // Optional private log tail of the package. Only the per-minute frame-pacing,
  // draw, GPU-busy and replay counter lines are parsed into numbers (M9-005);
  // no other text from it can reach the report.
  std::string_view log_tail;
};
inline constexpr size_t kMaximumExportLogTailBytes = 1024 * 1024;
inline constexpr size_t kMaximumPerformanceMinutes = 10;
struct MetadataProjection {
  std::string report_json;
  std::string state_sha256;
  uint64_t state_bytes = 0;
};

inline constexpr size_t kMaximumExportJsonBytes = 1024 * 1024;
inline constexpr size_t kMaximumExportReceiptBytes = 16384;

namespace detail {
using Json = nlohmann::json;
inline void Require(bool ok) { if (!ok) throw std::runtime_error("unsupported export metadata"); }

inline std::optional<uint32_t> Decimal(std::string_view text) {
  if (text.empty() || text.size() > 10 || (text.size() > 1 && text.front() == '0')) return {};
  uint64_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9') return {};
    value = value * 10 + static_cast<unsigned>(c - '0');
    if (value > std::numeric_limits<uint32_t>::max()) return {};
  }
  return static_cast<uint32_t>(value);
}

// Validate UTF-8 without replacement characters or permissive decoder fallback.
// Text is consumed only for validation/vendor classification, never copied out.
inline bool SafeUtf8(std::string_view text, size_t maximum) {
  if (text.empty() || text.size() > maximum) return false;
  for (size_t i = 0; i < text.size();) {
    const auto first = static_cast<unsigned char>(text[i++]);
    if (first < 0x80) { if (first < 0x20 || first == 0x7f) return false; continue; }
    unsigned continuation = 0; uint32_t value = 0, minimum = 0;
    if (first >= 0xc2 && first <= 0xdf) { continuation = 1; value = first & 0x1f; minimum = 0x80; }
    else if (first >= 0xe0 && first <= 0xef) { continuation = 2; value = first & 0x0f; minimum = 0x800; }
    else if (first >= 0xf0 && first <= 0xf4) { continuation = 3; value = first & 0x07; minimum = 0x10000; }
    else return false;
    if (text.size() - i < continuation) return false;
    for (unsigned j = 0; j < continuation; ++j) {
      const auto next = static_cast<unsigned char>(text[i++]);
      if ((next & 0xc0) != 0x80) return false;
      value = (value << 6) | (next & 0x3f);
    }
    if (value < minimum || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff) ||
        (value >= 0x80 && value <= 0x9f)) return false;
  }
  return true;
}

inline bool Version(std::string_view text) {
  if (text.empty() || text.size() > 23) return false;
  unsigned count = 0;
  while (true) {
    const auto dot = text.find('.');
    const auto component = text.substr(0, dot);
    const auto value = Decimal(component);
    if (!value || *value > 65535 || ++count > 4) return false;
    if (dot == text.npos) return count == 4;
    text.remove_prefix(dot + 1);
  }
}

inline Json ParseJson(std::string_view bytes) {
  Require(!bytes.empty() && bytes.size() <= kMaximumExportJsonBytes && bytes.find('\0') == bytes.npos);
  size_t events = 0;
  std::vector<std::optional<std::set<std::string>>> containers;
  const auto callback = [&](int depth, Json::parse_event_t event, Json &parsed) {
    Require(depth <= 16 && ++events <= 8192);
    if (event == Json::parse_event_t::object_start || event == Json::parse_event_t::array_start) {
      Require(containers.size() < 16);
      containers.push_back(event == Json::parse_event_t::object_start ?
          std::optional<std::set<std::string>>(std::in_place) : std::nullopt);
    } else if (event == Json::parse_event_t::object_end || event == Json::parse_event_t::array_end) {
      Require(!containers.empty()); containers.pop_back();
    } else if (event == Json::parse_event_t::key) {
      Require(!containers.empty() && containers.back().has_value() && parsed.is_string());
      const auto &key = parsed.get_ref<const std::string &>();
      Require(key.size() <= 128 && key.find('\0') == key.npos && containers.back()->insert(key).second);
    } else if (event == Json::parse_event_t::value && parsed.is_string()) {
      // Even ignored private strings may not conceal embedded NULs.
      Require(parsed.get_ref<const std::string &>().find('\0') == std::string::npos);
    }
    return true;
  };
  auto result = Json::parse(bytes.begin(), bytes.end(), callback, true, false);
  Require(result.is_object());
  return result;
}

inline const Json &Object(const Json &parent, const char *name) {
  const auto &value = parent.at(name); Require(value.is_object()); return value;
}
inline std::string_view Text(const Json &parent, const char *name, size_t maximum) {
  const auto &value = parent.at(name); Require(value.is_string());
  const auto &text = value.get_ref<const std::string &>();
  Require(SafeUtf8(text, maximum)); return text;
}
inline bool Boolean(const Json &parent, const char *name) {
  const auto &value = parent.at(name); Require(value.is_boolean()); return value.get<bool>();
}
inline uint64_t Unsigned(const Json &parent, const char *name, uint64_t maximum) {
  const auto &value = parent.at(name); Require(value.is_number_unsigned());
  const auto number = value.get<uint64_t>(); Require(number <= maximum); return number;
}
inline std::map<std::string, std::string> Receipt(std::string_view bytes) {
  constexpr std::string_view header = "MCLA-MANAGED-SESSION-V1\n";
  Require(bytes.size() <= kMaximumExportReceiptBytes && bytes.starts_with(header) &&
          bytes.back() == '\n' && bytes.find_first_of(std::string_view("\r\0", 2)) == bytes.npos);
  bytes.remove_prefix(header.size());
  std::map<std::string, std::string> fields;
  while (!bytes.empty()) {
    const auto end = bytes.find('\n'); Require(end != bytes.npos);
    const auto line = bytes.substr(0, end); const auto space = line.find(' ');
    Require(space != line.npos && space > 0 && space + 1 < line.size());
    const auto key = line.substr(0, space), value = line.substr(space + 1);
    Require(key.size() <= 32 && value.size() <= 1024 && fields.emplace(key, value).second);
    bytes.remove_prefix(end + 1);
  }
  constexpr std::array<std::string_view, 9> required{
      "profile","build","game","timing","gpu","adapter","scale","vsync","fullscreen"};
  constexpr std::array<std::string_view, 7> optional{
      "render_target","guest_mode","capability_policy","capability_record",
      "adapter_luid","adapter_vendor","adapter_device"};
  for (const auto key : required) Require(fields.contains(std::string(key)));
  for (const auto &[key,value] : fields) {
    (void)value; bool allowed = false;
    for (const auto name : required) allowed |= key == name;
    for (const auto name : optional) allowed |= key == name;
    Require(allowed);
  }
  Require(fields.contains("render_target") == fields.contains("guest_mode"));
  Require(fields.contains("capability_policy") == fields.contains("capability_record"));
  // KI-097: the three adapter identity lines come together or not at all.
  Require(fields.contains("adapter_luid") == fields.contains("adapter_vendor") &&
          fields.contains("adapter_luid") == fields.contains("adapter_device"));
  return fields;
}
inline std::string_view Vendor(std::string_view gpu) {
  if (gpu == "NVIDIA" || gpu.starts_with("NVIDIA ")) return "NVIDIA";
  if (gpu == "AMD" || gpu.starts_with("AMD ")) return "AMD";
  if (gpu == "Intel" || gpu.starts_with("Intel ") || gpu.starts_with("Intel(R) ")) return "Intel";
  return "other";
}
inline std::string_view Reason(std::string_view reason) {
  if (reason == "f10") return "f10";
  if (reason == "unexpected-guest-exit") return "unexpected-guest-exit";
  // M9-010 controller triggers.
  if (reason == "wheel-r2") return "wheel-r2";
  if (reason == "wheel-l2") return "wheel-l2";
  if (reason == "pad") return "pad";
  return "other";
}
// Number after `key` within `line`, or nullopt. Digits and one '.' only; the
// value is range-checked by the caller.
inline std::optional<double> NumberAfter(std::string_view line, std::string_view key) {
  const auto at = line.find(key);
  if (at == line.npos) return std::nullopt;
  size_t i = at + key.size();
  const size_t begin = i;
  bool dot = false;
  while (i < line.size() && ((line[i] >= '0' && line[i] <= '9') || (line[i] == '.' && !dot))) {
    dot |= line[i] == '.';
    ++i;
  }
  if (i == begin || i - begin > 15) return std::nullopt;
  try { return std::stod(std::string(line.substr(begin, i - begin))); } catch (...) { return std::nullopt; }
}
// Per-minute counters the GPU plugin logs (frame pacing, draws, GPU busy, CP
// replay). Each record groups consecutive distinct kinds; only the last
// kMaximumPerformanceMinutes records are kept. Numbers only, bounded ranges.
inline Json PerformanceSummary(std::string_view log) {
  struct Minute { std::optional<double> fps, p50, p95, over50, gpu, draws, replay; bool pacing = false; };
  std::vector<Minute> minutes;
  Minute current;
  bool open = false;
  const auto bounded = [](std::optional<double> v, double max) { return v && *v >= 0 && *v <= max ? v : std::nullopt; };
  const auto flush = [&]() { if (open && current.pacing) minutes.push_back(current); current = {}; open = false; };
  while (!log.empty()) {
    const auto end = log.find('\n');
    const auto line = log.substr(0, end);
    log.remove_prefix(end == log.npos ? log.size() : end + 1);
    if (line.size() > 2048) continue;
    if (line.find("MCLA frame pacing/min: ") != line.npos) {
      if (current.pacing) flush();
      current.pacing = true; open = true;
      const auto paren = line.find('(');
      if (paren != line.npos) current.fps = bounded(NumberAfter(line.substr(paren), "("), 10000);
      current.p50 = bounded(NumberAfter(line, " p50 "), 1e9);
      current.p95 = bounded(NumberAfter(line, " p95 "), 1e9);
      current.over50 = bounded(NumberAfter(line, ">50ms "), 1e7);
    } else if (line.find("MCLA draws per frame/min: ") != line.npos) {
      if (current.draws) flush();
      open = true;
      current.draws = bounded(NumberAfter(line, " p50 "), 1e7);
    } else if (line.find("MCLA gpu busy/min: ") != line.npos) {
      if (current.gpu) flush();
      open = true;
      current.gpu = bounded(NumberAfter(line, "submissions, "), 1e6);
    } else if (line.find("MCLA replay/min: ") != line.npos) {
      if (current.replay || current.pacing) flush();
      open = true;
      current.replay = bounded(NumberAfter(line, " replay "), 1e12);
    }
  }
  flush();
  if (minutes.size() > kMaximumPerformanceMinutes)
    minutes.erase(minutes.begin(), minutes.end() - kMaximumPerformanceMinutes);
  Json result = Json::array();
  const auto round = [](double v) { return std::round(v * 10.0) / 10.0; };
  for (const auto &m : minutes) {
    Json item = Json::object();
    if (m.fps) item["fps"] = round(*m.fps);
    if (m.p50) item["frame_p50_ms"] = round(*m.p50 / 1000.0);
    if (m.p95) item["frame_p95_ms"] = round(*m.p95 / 1000.0);
    if (m.over50) item["frames_over_50ms"] = static_cast<uint64_t>(*m.over50);
    if (m.gpu) item["gpu_busy_ms_per_frame"] = round(*m.gpu);
    if (m.draws) item["draws_p50"] = static_cast<uint64_t>(*m.draws);
    if (m.replay) item["cp_replay_ms_per_minute"] = round(*m.replay / 1000.0);
    result.push_back(std::move(item));
  }
  return result;
}
} // namespace detail

// Pure metadata projection only. Caller binds source paths/managed marker and
// verifies returned state_sha256/state_bytes against the exact consumed state
// bytes before presenting or publishing. No source authenticity is established.
inline std::expected<MetadataProjection, std::string> ProjectLiveMetadata(const ExportMetadataInput &input) {
  using namespace detail;
  try {
    Require(ValidOpaqueId(input.profile_id));
    constexpr std::string_view complete = "complete\nexit ";
    Require(input.session_state.size() <= 64 && input.session_state.starts_with(complete) && input.session_state.back() == '\n');
    Require(Decimal(input.session_state.substr(complete.size(), input.session_state.size() - complete.size() - 1)).has_value());
    const auto receipt = Receipt(input.session_receipt);
    Require(receipt.at("profile") == input.profile_id && ValidCapabilityIdentity(receipt.at("build")) &&
            ValidCapabilityIdentity(receipt.at("game")) &&
            (receipt.at("timing") == kStockTimingKey || receipt.at("timing") == kUnlockedTimingKey) &&
            receipt.at("vsync") == "1" &&
            (receipt.at("fullscreen") == "0" || receipt.at("fullscreen") == "1") &&
            SafeUtf8(receipt.at("gpu"), 800) && Decimal(receipt.at("adapter")).has_value());
    const auto scale = Decimal(receipt.at("scale")); Require(scale && *scale >= 1 && *scale <= 3);
    const RenderTargetPlan *target = nullptr;
    if (receipt.contains("render_target")) {
      for (const auto &candidate : kRenderTargets)
        if (receipt.at("render_target") == std::to_string(candidate.width) + "x" + std::to_string(candidate.height) &&
            receipt.at("guest_mode") == std::to_string(candidate.guest_width) + "x" + std::to_string(candidate.guest_height) &&
            *scale == candidate.scale) target = &candidate;
      Require(target != nullptr);
    } else Require(*scale <= 2); // The scale-only legacy schema admitted only 1/2.
    const bool has_capabilities = receipt.contains("capability_policy");
    // Guest refresh rate of the recorded plan (KI-058): the Unlocked guest
    // vblank override when the plan has one, else the stock refresh.
    uint32_t recorded_guest_refresh_hz = 0;
    if (has_capabilities) {
      Require(target && receipt.at("capability_policy") == "1" && receipt.at("capability_record") == "capabilities.txt" &&
              input.capabilities.size() <= kMaximumExportReceiptBytes);
      const auto timing = receipt.at("timing") == kUnlockedTimingKey ? TimingMode::Unlocked : TimingMode::Stock;
      // An owner-admitted session (KI-045) or a ticket-granted one (M9-005)
      // carries its admission key; the canonical re-serialization below still
      // has to match byte for byte. The export has no ticket to re-verify, so a
      // ticket-grant record is rebuilt with every token granted: an ungated
      // record claiming the grant does not re-serialize to the same bytes.
      const bool owner = input.capabilities.ends_with(
          "\nadmission " + std::string(kOwnerAdmissionKey) + "\n");
      const bool ticket = input.capabilities.ends_with(
          "\nadmission " + std::string(kTicketGrantKey) + "\n");
      const auto plan = ResolveCapabilities({receipt.at("build"), receipt.at("game"), timing, target->id, true, owner,
                                             ticket ? mcla::lease::kGrantAll : uint8_t{0}});
      Require(plan.has_value());
      const auto canonical = SerializeCapabilities(*plan);
      Require(canonical && *canonical == input.capabilities);
      recorded_guest_refresh_hz = plan->guest_vblank_hz ? plan->guest_vblank_hz : plan->guest_refresh_hz;
    } else Require(input.capabilities.empty());

    const auto manifest = ParseJson(input.manifest), state = ParseJson(input.diagnostic_state);
    Require(Text(manifest, "schema", 64) == "mcla-diagnostic-package-v1" &&
            Text(manifest, "kind", 32) == "live" && Text(manifest, "platform", 32) == "windows" &&
            Text(state, "schema", 64) == "mcla-diagnostic-state-v1");
    const auto version = Text(manifest, "mcla_version", 23); Require(Version(version));
    const auto reason = Text(manifest, "reason", 1024);
    Require(Text(state, "reason", 1024) == reason);
    const bool frame_written = Boolean(Object(manifest, "capture"), "frame");
    const auto &artifacts = manifest.at("artifacts"); Require(artifacts.is_array() && artifacts.size() >= 4 && artifacts.size() <= 6);
    constexpr std::array<std::string_view, 6> allowed{
        "state.json","log-tail.txt","save-metadata.json","save-files-private.json","frame.bmp","process-private.dmp"};
    std::set<std::string> names;
    MetadataProjection projection;
    for (const auto &artifact : artifacts) {
      Require(artifact.is_object()); const auto name = Text(artifact, "name", 64);
      bool known = false; for (const auto candidate : allowed) known |= name == candidate;
      Require(known && names.insert(std::string(name)).second);
      if (name == "state.json") {
        const auto hash = Text(artifact, "sha256", 64); Require(ValidCapabilityIdentity(hash));
        projection.state_sha256 = hash;
        projection.state_bytes = Unsigned(artifact, "bytes", kMaximumExportJsonBytes);
        Require(projection.state_bytes > 0 && projection.state_bytes == input.diagnostic_state.size());
      }
    }
    for (const auto name : {"state.json","log-tail.txt","save-metadata.json","save-files-private.json"}) Require(names.contains(name));
    Require(names.contains("frame.bmp") == frame_written && !projection.state_sha256.empty());

    // Construct every emitted field from typed scalars/enums, never a source
    // subtree. Unknown source keys and source privacy flags have no authority.
    Json report = {
      {"schema","mcla-local-diagnostic-metadata-export-v1"}, {"version",1}, {"kind","live"},
      {"mcla_version",std::string(version)}, {"reason",std::string(Reason(reason))},
      {"session_recorded",{{"build_sha256",receipt.at("build")},{"game_sha256",receipt.at("game")},
          {"timing",receipt.at("timing")},{"scale",*scale},{"vsync",true},{"fullscreen",receipt.at("fullscreen") == "1"},
          {"gpu_vendor",std::string(Vendor(receipt.at("gpu")))},{"gpu_driver","unavailable"},{"cpu","unavailable"},
          {"capabilities",has_capabilities ? "recorded-v1" : "unavailable-legacy"}}},
      {"capture",{{"frame_written",frame_written}}},
      {"disclaimers",{"local-directory-provenance-not-authenticated","settings-receipt-reported-not-observed",
          "no-measured-fps-or-world-certification","review-before-sharing"}}
    };
    if (target) {
      report["session_recorded"]["render_target"] = {{"width",target->width},{"height",target->height}};
      report["session_recorded"]["guest_mode"] = {{"width",target->guest_width},{"height",target->guest_height}};
    }
    if (has_capabilities) report["session_recorded"]["guest_refresh_hz"] = recorded_guest_refresh_hz;
    if (!input.log_tail.empty()) {
      Require(input.log_tail.size() <= kMaximumExportLogTailBytes);
      auto performance = PerformanceSummary(input.log_tail);
      if (!performance.empty()) {
        report["performance_per_minute"] = std::move(performance);
        report["disclaimers"].push_back("performance-counters-from-log-not-certified");
      }
    }
    if (state.contains("window")) {
      const auto &window = Object(state, "window");
      report["diagnostic_window"] = {{"logical_width",Unsigned(window,"logical_width",8192)},
          {"logical_height",Unsigned(window,"logical_height",8192)},
          {"physical_width",Unsigned(window,"physical_width",8192)},
          {"physical_height",Unsigned(window,"physical_height",8192)},
          {"fullscreen",Boolean(window,"fullscreen")}};
    }
    projection.report_json = report.dump(2) + "\n";
    return projection;
  } catch (const std::exception &) {
    // Never include attacker-controlled source text/paths in a UI/export error.
    return std::unexpected("Unsupported, malformed or inconsistent live diagnostic metadata; nothing projected");
  }
}

} // namespace mcla::launcher::diagnostic_export
