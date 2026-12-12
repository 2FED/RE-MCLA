#pragma once

// M11 l122 (KI-097): process-independent identity of the launcher-selected
// D3D12 adapter (pure; no DXGI, no Win32).
//
// The launcher used to pass only --d3d12_adapter=<raw EnumAdapters1 ordinal of
// the launcher process>. On 2026-12-12 the launcher and the game process
// enumerated the two GPUs of a hybrid laptop in different orders, so the game
// opened the AMD iGPU although the NVIDIA dGPU was chosen. The adapter LUID
// (DXGI_ADAPTER_DESC1::AdapterLuid) is the same in every process, so the
// launcher now also passes --d3d12_adapter_luid=HHHHHHHH:LLLLLLLL; the l122 SDK
// selects by it (index ignored) and fails startup when no adapter has it.
//
// Text form (identical to the SDK's rex/ui/d3d12/d3d12_adapter_selection.h):
// 8 hex digits of HighPart (as unsigned), ':', 8 hex digits of LowPart; parse
// accepts either case, format writes upper case.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace mcla::launcher {

struct AdapterLuid {
  uint32_t high = 0;  // LUID::HighPart reinterpreted as unsigned
  uint32_t low = 0;   // LUID::LowPart
  friend bool operator==(const AdapterLuid &, const AdapterLuid &) = default;
};

// What the launcher resolved the saved GPU name to, in its own process.
struct AdapterIdentity {
  unsigned index = 0;  // raw EnumAdapters1 ordinal in the launcher process only
  AdapterLuid luid{};
  uint32_t vendor_id = 0;
  uint32_t device_id = 0;
};

inline constexpr std::string_view kAdapterLuidFlag = "d3d12_adapter_luid";

inline std::string FormatAdapterLuid(const AdapterLuid &luid) {
  constexpr char kDigits[] = "0123456789ABCDEF";
  std::string text(17, ':');
  for (int i = 0; i < 8; ++i) {
    text[static_cast<size_t>(i)] = kDigits[(luid.high >> (28 - 4 * i)) & 0xF];
    text[static_cast<size_t>(9 + i)] = kDigits[(luid.low >> (28 - 4 * i)) & 0xF];
  }
  return text;
}

inline std::optional<AdapterLuid> ParseAdapterLuid(std::string_view text) {
  if (text.size() != 17 || text[8] != ':') return std::nullopt;
  const auto hex = [](std::string_view part) -> std::optional<uint32_t> {
    uint32_t value = 0;
    for (char c : part) {
      uint32_t digit;
      if (c >= '0' && c <= '9') digit = static_cast<uint32_t>(c - '0');
      else if (c >= 'a' && c <= 'f') digit = static_cast<uint32_t>(c - 'a' + 10);
      else if (c >= 'A' && c <= 'F') digit = static_cast<uint32_t>(c - 'A' + 10);
      else return std::nullopt;
      value = (value << 4) | digit;
    }
    return value;
  };
  const auto high = hex(text.substr(0, 8));
  const auto low = hex(text.substr(9, 8));
  if (!high || !low) return std::nullopt;
  return AdapterLuid{*high, *low};
}

// The 8 bytes of a Win32 LUID {DWORD LowPart; LONG HighPart} in memory (x86 /
// ARM64 little endian), i.e. what memcpy(&desc.AdapterLuid) and Vulkan's
// VkPhysicalDeviceIDProperties::deviceLUID hold.
inline std::array<uint8_t, 8> AdapterLuidBytes(const AdapterLuid &luid) {
  std::array<uint8_t, 8> bytes{};
  for (int i = 0; i < 4; ++i) {
    bytes[static_cast<size_t>(i)] = static_cast<uint8_t>(luid.low >> (8 * i));
    bytes[static_cast<size_t>(4 + i)] = static_cast<uint8_t>(luid.high >> (8 * i));
  }
  return bytes;
}

// "0x10DE": PCI ids as written to the launch receipt and logs.
inline std::string FormatPciId(uint32_t id) {
  constexpr char kDigits[] = "0123456789ABCDEF";
  std::string text = "0x";
  const int digits = id > 0xFFFF ? 8 : 4;
  for (int i = digits - 1; i >= 0; --i) text.push_back(kDigits[(id >> (4 * i)) & 0xF]);
  return text;
}

// The launch receipt lines that follow "adapter <index>" (each starts with
// '\n', none ends with one). The index line stays for older receipt readers;
// it is the launcher process's ordinal and is not what the game selects by.
inline std::string AdapterReceiptLines(const AdapterIdentity &adapter) {
  return "\nadapter_luid " + FormatAdapterLuid(adapter.luid) + "\nadapter_vendor " +
         FormatPciId(adapter.vendor_id) + "\nadapter_device " + FormatPciId(adapter.device_id);
}

// The adapter the game process should treat as the launcher's choice, from the
// two SDK cvars as text. A set, well-formed LUID wins; a set but malformed one
// is reported as such (the SDK fails startup on it too); empty -> no LUID.
enum class LuidRequest { kNone, kValid, kMalformed };
inline LuidRequest ClassifyLuidCvar(std::string_view text, AdapterLuid &out) {
  if (text.empty()) return LuidRequest::kNone;
  const auto parsed = ParseAdapterLuid(text);
  if (!parsed) return LuidRequest::kMalformed;
  out = *parsed;
  return LuidRequest::kValid;
}

}  // namespace mcla::launcher
