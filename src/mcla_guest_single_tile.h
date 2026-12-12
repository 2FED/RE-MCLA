#pragma once

// M11 l122 guest single tile (default off; owner key guest_single_tile, host
// init-only bool mcla_guest_single_tile): the pure parts. The host
// transcription of BeginTiledRendering sub_8217A470 is in
// mcla_guest_single_tile.cpp, the caller decision in mcla_guest_tiling.cpp;
// tests/mcla_guest_single_tile_test.cpp checks the rule below and compares the
// transcription line by line with the generated function. Design, the EDRAM
// trace and what is not verified:
// docs/evidence/M11-l122-guest-single-tile-20261212.md.
//
// The game's EDRAM rule (sub_8217A470, rows mode 0x8217A680..0x8217A6FC, our
// reading of generated/default/mcla_recomp.2.cpp):
//   tile = 80x16 pixels at <= 1 sample, 80x8 at 2, 40x8 otherwise
//          (0x8217A5B0..0x8217A5E8; r10 = tile width, r11 = tile height);
//   r5 = tile height << 10 (`rlwinm r5,r11,10,0,21` at 0x8217A688): the
//        budget of 1024 EDRAM tiles is this immediate shift;
//   padded = (width + 159) / 160 * 160; per_row = padded / tile width;
//   rows = (r5 / per_row) & ~31 (`divw`, `rlwinm r8,r8,0,0,26`);
//   count = (rows - 2 overlap + height - 1) / (rows - overlap), stored at
//        0x827D42A4 (`stw r11,-104(r16)`);
//   surface (0x8217A700..0x8217A720) = padded x ((rows + 31) & ~31): the
//        surface height is the row count, NOT clamped to the image height.
// With the budget raised to 1472 for the 1280x720 scene at 2 samples: rows =
// 8 x 1472 / 16 = 736, one tile, surface 1280x736 = 16 x 92 = 1472 EDRAM
// tiles for colour and 1472 for depth (2944 > 2048: needs the SDK's extended
// EDRAM, kExtendedEdramCvar).

#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

namespace mcla::guest_single_tile {

// The host init-only bool and its owner key.
inline constexpr std::string_view kCvar = "mcla_guest_single_tile";
inline constexpr std::string_view kKey = "guest_single_tile";
// The SDK cvar that must be on before the key is honoured (the SDK's extended
// EDRAM, opt-in). ONE constant: align it with the SDK's final name.
inline constexpr std::string_view kExtendedEdramCvar = "gpu_edram_extended";

// Budgets in EDRAM tiles per tiled surface.
inline constexpr uint32_t kStockBudget = 1024;       // the immediate shift by 10
inline constexpr uint32_t kSingleTileBudget = 1472;  // smallest budget giving 736 rows
// The one case the key changes: the main scene at 2 samples, 1280x720, rows
// mode (flags bit 0 clear), no overlap (the scene begin passes `li r8,0`).
inline constexpr int kSceneWidth = 1280;
inline constexpr int kSceneHeight = 720;
inline constexpr int kSceneSamples = 2;
// The console's EDRAM and the hardware base field (12 bits) in tiles.
inline constexpr uint32_t kConsoleEdramTiles = 2048;
inline constexpr uint32_t kBaseFieldTiles = 4096;

// The budget the transcription uses at 0x8217A688. `active` is true only when
// the guard passed and the caller is the scene pass handed 2 samples (see
// UseHostBegin); every other input keeps the game's 1024.
constexpr uint32_t RowsBudget(bool active, int samples, int width, int height, int overlap) {
  return active && samples == kSceneSamples && width == kSceneWidth && height == kSceneHeight &&
                 overlap == 0
             ? kSingleTileBudget
             : kStockBudget;
}

// The game's row-mode layout for a budget, step by step as the generated code
// computes it (signed divw, unsigned divwu; a zero divisor gives 0 there and
// traps on the console: reported as count 0 here).
struct RowsLayout {
  int tile_width = 0;
  int tile_height = 0;
  int padded_width = 0;  // r24 (and r3 << 5 in the rule)
  int per_row = 0;       // r31: EDRAM tiles per surface row
  int rows = 0;          // r8: rows per tile
  int count = 0;         // stored at 0x827D42A4
  int surface_width = 0;   // r24
  int surface_height = 0;  // r26
  int edram_tiles = 0;     // one surface (colour; the depth takes as many)
};
constexpr RowsLayout Rows(int width, int height, int samples, int overlap, uint32_t budget) {
  RowsLayout l;
  l.tile_width = samples <= 1 ? 80 : samples == 2 ? 80 : 40;
  l.tile_height = samples <= 1 ? 16 : 8;
  const uint32_t units = (static_cast<uint32_t>(width) + 159u) / 160u;
  l.padded_width = static_cast<int>(units * 160u);
  l.per_row = l.padded_width / l.tile_width;
  if (l.per_row <= 0) {
    return l;
  }
  const int32_t r5 = static_cast<int32_t>(static_cast<uint32_t>(l.tile_height) * budget);
  l.rows = (r5 / l.per_row) & ~31;
  const int divisor = l.rows - overlap;
  if (divisor <= 0 || height <= 0) {
    return l;
  }
  l.count = (l.rows - 2 * overlap + height - 1) / divisor;
  l.surface_width = l.padded_width;
  l.surface_height = (l.rows + 31) & ~31;
  l.edram_tiles = (l.surface_width / l.tile_width) * (l.surface_height / l.tile_height);
  return l;
}

// The guard: the key is honoured only while the SDK's extended EDRAM is on.
enum class Guard : uint8_t {
  kOff,              // key not set (default): nothing changes, no line
  kActive,           // key set and the SDK cvar is on
  kRefusedMissing,   // key set, the SDK has no such cvar
  kRefusedSdkOff,    // key set, the SDK cvar is off
};

constexpr Guard Decide(bool requested, bool sdk_registered, bool sdk_on) {
  if (!requested) {
    return Guard::kOff;
  }
  if (!sdk_registered) {
    return Guard::kRefusedMissing;
  }
  return sdk_on ? Guard::kActive : Guard::kRefusedSdkOff;
}

inline const char *GuardName(Guard g) {
  switch (g) {
    case Guard::kActive:
      return "active";
    case Guard::kRefusedMissing:
      return "refused_sdk_cvar_missing";
    case Guard::kRefusedSdkOff:
      return "refused_sdk_cvar_off";
    default:
      return "off";
  }
}

// The SDK cvar's text as the registry returns it: a bool ("true" / "1") or,
// should the SDK follow Canary's edram_tile_count string, "extended".
constexpr bool SdkValueOn(std::string_view text) {
  return text == "true" || text == "1" || text == "extended";
}

// The host transcription replaces the original only for the scene pass when
// it is handed 2 samples (after the l107 sample-count control): the shadow /
// depth collector (4, or 2 with collector_2x), the SD pass and the paused 4x
// scene always run the original generated function.
constexpr bool UseHostBegin(Guard g, bool scene_caller, int samples) {
  return g == Guard::kActive && scene_caller && samples == kSceneSamples;
}

// One line at the first BeginTiledRendering call, only when the key is set.
inline std::string GuardLine(Guard g, bool sdk_registered, std::string_view sdk_text) {
  char text[320];
  std::snprintf(text, sizeof(text),
                "MCLA_GTILE1 v=1 key=guest_single_tile requested=%d sdk_cvar=%.*s "
                "registered=%d sdk_value=%.*s active=%d result=%s budget=%u",
                g == Guard::kOff ? 0 : 1, static_cast<int>(kExtendedEdramCvar.size()),
                kExtendedEdramCvar.data(), sdk_registered ? 1 : 0,
                static_cast<int>(sdk_text.size() > 32 ? 32 : sdk_text.size()),
                sdk_text.empty() ? "" : sdk_text.data(),
                g == Guard::kActive ? 1 : 0, GuardName(g),
                static_cast<unsigned>(g == Guard::kActive ? kSingleTileBudget : kStockBudget));
  return text;
}

}  // namespace mcla::guest_single_tile

// mcla_guest_single_tile.cpp: the transcription of sub_8217A470. `active`
// selects the raised budget for the 1280x720 2-sample rows case (RowsBudget);
// budget_used receives the budget the rule used (1024 unless raised).
// Declared without the PPC types here so pure tests need no SDK headers; the
// definition takes PPCContext & / uint8_t *.
struct PPCContext;
void MclaGuestBeginTiledHost(PPCContext &ctx, uint8_t *base, bool active, uint32_t &budget_used);
