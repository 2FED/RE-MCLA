// KI-097 (M11 l122): pure process-independent adapter identity passed from the
// launchers to the game (LUID text, receipt lines, Vulkan LUID bytes).
#include "mcla_launcher_adapter_identity.h"
#include "mcla_vulkan_device_select.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>

namespace {
unsigned checks = 0;
unsigned failures = 0;
void Check(bool value, const char *label) {
  ++checks;
  if (!value) {
    ++failures;
    std::cerr << "FAIL " << label << '\n';
  }
}
}  // namespace

int main() {
  using namespace mcla::launcher;

  // Text form, identical to the SDK's rex/ui/d3d12/d3d12_adapter_selection.h.
  Check(FormatAdapterLuid({0x0000ABCDu, 0x12345678u}) == "0000ABCD:12345678", "LUID format");
  Check(FormatAdapterLuid({}) == "00000000:00000000", "zero LUID format");
  Check(FormatAdapterLuid({0xFFFFFFFFu, 0x1u}) == "FFFFFFFF:00000001", "negative HighPart as unsigned");
  const auto parsed = ParseAdapterLuid("0000abcd:1234567f");
  Check(parsed && parsed->high == 0x0000ABCDu && parsed->low == 0x1234567Fu, "LUID parse, lower case");
  for (const char *bad : {"", "0000ABCD12345678", "0000ABCD-12345678", "0000ABCD:1234567",
                          "0000ABCD:123456789", " 000ABCD:12345678", "0000ABCG:12345678",
                          "0x00ABCD:12345678"}) {
    Check(!ParseAdapterLuid(bad), "malformed LUID rejected");
  }
  for (uint32_t high : {0u, 1u, 0x80000000u}) {
    for (uint32_t low : {0u, 0xD2E1u, 0xFFFFFFFFu}) {
      const AdapterLuid luid{high, low};
      const auto round = ParseAdapterLuid(FormatAdapterLuid(luid));
      Check(round && *round == luid, "LUID round trip");
    }
  }

  // Cvar classification used by the game process (Vulkan mapping).
  AdapterLuid out{};
  Check(ClassifyLuidCvar("", out) == LuidRequest::kNone, "empty cvar: no LUID");
  Check(ClassifyLuidCvar("nvidia", out) == LuidRequest::kMalformed, "malformed cvar reported");
  Check(ClassifyLuidCvar("00000000:0000F3A7", out) == LuidRequest::kValid &&
            out == AdapterLuid{0u, 0xF3A7u},
        "valid cvar parsed");

  // The 8 bytes match memcpy of a Win32 LUID {DWORD LowPart; LONG HighPart},
  // which is what the KI-061 Vulkan mapping compares with deviceLUID.
  struct Win32LuidLayout {
    uint32_t low_part;
    int32_t high_part;
  };
  static_assert(sizeof(Win32LuidLayout) == 8);
  const Win32LuidLayout win32{0x0000F3A7u, -2};
  mcla::vulkan_device::Luid expected{};
  std::memcpy(expected.data(), &win32, expected.size());
  Check(AdapterLuidBytes({static_cast<uint32_t>(win32.high_part), win32.low_part}) == expected,
        "LUID bytes equal the in-memory Win32 LUID");

  // KI-097: the Vulkan rule picks the dGPU by LUID even when the ordinal the
  // launcher passed names the iGPU in the game process.
  mcla::vulkan_device::Device igpu{"AMD Radeon 860M Graphics", 0x1002, 0x1114, false, true,
                                   AdapterLuidBytes({0u, 0xD2E1u}), 512ull << 20};
  mcla::vulkan_device::Device dgpu{"NVIDIA GeForce RTX 5060 Laptop GPU", 0x10DE, 0x2D59, true,
                                   true, AdapterLuidBytes({0u, 0xF3A7u}), 8ull << 30};
  const mcla::vulkan_device::Device devices[] = {igpu, dgpu};
  mcla::vulkan_device::Adapter by_luid;
  by_luid.luid = AdapterLuidBytes({0u, 0xF3A7u});  // ids unknown in this process
  const auto choice = mcla::vulkan_device::Select(-1, by_luid, devices);
  Check(choice.index == 1 && choice.reason == mcla::vulkan_device::Reason::kLuid,
        "Vulkan mapping follows the LUID");

  // PCI ids and the receipt lines.
  Check(FormatPciId(0x10DE) == "0x10DE" && FormatPciId(0x1002) == "0x1002" &&
            FormatPciId(0x2D59) == "0x2D59" && FormatPciId(0) == "0x0000" &&
            FormatPciId(0x12345) == "0x00012345",
        "PCI id format");
  const AdapterIdentity identity{0, {0u, 0xF3A7u}, 0x10DE, 0x2D59};
  Check(AdapterReceiptLines(identity) ==
            "\nadapter_luid 00000000:0000F3A7\nadapter_vendor 0x10DE\nadapter_device 0x2D59",
        "receipt lines");
  const std::string receipt = "adapter 0" + AdapterReceiptLines(identity) + "\n";
  Check(receipt.find('\r') == std::string::npos && receipt.find("  ") == std::string::npos,
        "receipt lines are single-space key value lines");
  Check(kAdapterLuidFlag == "d3d12_adapter_luid", "flag name matches the SDK cvar");

  std::cout << "Launcher adapter identity: " << checks << " checks, " << failures
            << " failures\n";
  return failures ? 1 : 0;
}
