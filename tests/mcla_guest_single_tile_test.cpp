// M11 l122 guest single tile: the pure rule, budget, guard and line parts
// (src/mcla_guest_single_tile.h, the l122 additions of
// src/mcla_guest_tiling.h), and the host transcription of sub_8217A470
// (src/mcla_guest_single_tile.cpp) compared line by line with the generated
// function (MCLA_GST_GENERATED_DIR, MCLA_GST_SOURCE_DIR).

#include "mcla_guest_single_tile.h"
#include "mcla_guest_tiling.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <string>
#include <vector>

#ifndef MCLA_GST_GENERATED_DIR
#error "MCLA_GST_GENERATED_DIR (generated/default) is set by CMake"
#endif
#ifndef MCLA_GST_SOURCE_DIR
#error "MCLA_GST_SOURCE_DIR (src) is set by CMake"
#endif

namespace {
int checks = 0;
void Check(bool value, const char *message) {
  if (!value) {
    std::fprintf(stderr, "FAIL: %s\n", message);
    std::exit(1);
  }
  ++checks;
}

bool Has(const std::string &text, const std::string &part) {
  return text.find(part) != std::string::npos;
}

namespace gst = mcla::guest_single_tile;
namespace gt = mcla::guest_tiling;
using gst::Guard;

// --- the rule (l118 guest note section 2, corrected for 1x) ---------------------
void TestRuleTable() {
  // 1x: 80x16 tiles, 16 per row, 1024 rows: one tile. The surface is the row
  // count (1024), not the image height: 16 x 64 = 1024 EDRAM tiles (the l118
  // table's "16 x 46 = 736" assumed a clamp the code does not have).
  constexpr gst::RowsLayout one = gst::Rows(1280, 720, 1, 0, gst::kStockBudget);
  static_assert(one.tile_width == 80 && one.tile_height == 16 && one.per_row == 16);
  static_assert(one.rows == 1024 && one.count == 1);
  static_assert(one.surface_width == 1280 && one.surface_height == 1024 &&
                one.edram_tiles == 1024);
  // 2x stock: 80x8, 16 per row, 512 rows: two tiles (512 + 208).
  constexpr gst::RowsLayout two = gst::Rows(1280, 720, 2, 0, gst::kStockBudget);
  static_assert(two.tile_width == 80 && two.tile_height == 8 && two.per_row == 16);
  static_assert(two.rows == 512 && two.count == 2 && 720 - two.rows == 208);
  static_assert(two.surface_width == 1280 && two.surface_height == 512 &&
                two.edram_tiles == 1024);
  // 4x: 40x8, 32 per row, 256 rows: three tiles.
  constexpr gst::RowsLayout four = gst::Rows(1280, 720, 4, 0, gst::kStockBudget);
  static_assert(four.tile_width == 40 && four.per_row == 32 && four.rows == 256 &&
                four.count == 3 && four.surface_height == 256 && four.edram_tiles == 1024);
  // 2x with the raised budget: 736 rows, one tile, 1280x736, 1472 tiles each
  // for colour and depth: 2944 in all, more than the console's 2048 but within
  // the 12-bit register base field (depth base 1472, end 2944 <= 4096).
  constexpr gst::RowsLayout single = gst::Rows(1280, 720, 2, 0, gst::kSingleTileBudget);
  static_assert(single.rows == 736 && single.count == 1);
  static_assert(single.surface_width == 1280 && single.surface_height == 736 &&
                single.edram_tiles == 16 * 92 && single.edram_tiles == 1472);
  static_assert(2 * single.edram_tiles == 2944 && 2944 > gst::kConsoleEdramTiles &&
                2944 <= gst::kBaseFieldTiles);
  // 1472 is the smallest budget with 736 rows (1471 gives 704: two tiles), and
  // the budget is exactly the surface size: no EDRAM tile is left unused.
  static_assert(gst::Rows(1280, 720, 2, 0, gst::kSingleTileBudget - 1).rows == 704 &&
                gst::Rows(1280, 720, 2, 0, gst::kSingleTileBudget - 1).count == 2);
  static_assert(gst::Rows(1280, 720, 2, 0, 1535).rows == 736 &&
                gst::Rows(1280, 720, 2, 0, 1536).rows == 768);
  // 4x in one tile would need 5888: never.
  static_assert((1280 / 40) * (736 / 8) * 2 == 5888);
  // The pure rule agrees with the l107 rule for every budget it is used with.
  for (int samples : {1, 2, 4}) {
    for (int w : {640, 960, 1280}) {
      for (int h : {360, 540, 720}) {
        for (uint32_t budget : {gst::kStockBudget, gst::kSingleTileBudget}) {
          const gst::RowsLayout l = gst::Rows(w, h, samples, 0, budget);
          const gt::TileRule r = gt::GameTileRule(w, h, samples, false, 0, budget);
          Check(l.rows == r.span && l.count == r.count, "Rows agrees with GameTileRule");
        }
      }
    }
  }
  Check(gt::GameTileRule(1280, 720, 2, false, 0).count == 2 &&
            gt::GameTileRule(1280, 720, 2, false, 0, gst::kSingleTileBudget).count == 1,
        "the default budget argument is the game's 1024");
  // 960x540 (the 1080p target's guest mode) is one tile either way.
  static_assert(gst::Rows(960, 540, 2, 0, gst::kStockBudget).count == 1);
}

void TestBudget() {
  static_assert(gst::RowsBudget(true, 2, 1280, 720, 0) == gst::kSingleTileBudget);
  static_assert(gst::RowsBudget(false, 2, 1280, 720, 0) == gst::kStockBudget, "key off");
  static_assert(gst::RowsBudget(true, 1, 1280, 720, 0) == gst::kStockBudget, "1x");
  static_assert(gst::RowsBudget(true, 4, 1280, 720, 0) == gst::kStockBudget, "paused 4x");
  static_assert(gst::RowsBudget(true, 2, 960, 540, 0) == gst::kStockBudget, "960x540");
  static_assert(gst::RowsBudget(true, 2, 1280, 721, 0) == gst::kStockBudget, "height");
  static_assert(gst::RowsBudget(true, 2, 1279, 720, 0) == gst::kStockBudget, "width");
  static_assert(gst::RowsBudget(true, 2, 1280, 720, 16) == gst::kStockBudget, "overlap");
  static_assert(gst::kStockBudget == gt::kTileBudget, "one stock budget");
}

void TestGuard() {
  static_assert(gst::Decide(false, false, false) == Guard::kOff &&
                gst::Decide(false, true, true) == Guard::kOff);
  static_assert(gst::Decide(true, false, false) == Guard::kRefusedMissing &&
                gst::Decide(true, false, true) == Guard::kRefusedMissing);
  static_assert(gst::Decide(true, true, false) == Guard::kRefusedSdkOff);
  static_assert(gst::Decide(true, true, true) == Guard::kActive);
  Check(std::string(gst::GuardName(Guard::kOff)) == "off" &&
            std::string(gst::GuardName(Guard::kActive)) == "active" &&
            std::string(gst::GuardName(Guard::kRefusedMissing)) == "refused_sdk_cvar_missing" &&
            std::string(gst::GuardName(Guard::kRefusedSdkOff)) == "refused_sdk_cvar_off",
        "guard names");
  static_assert(gst::SdkValueOn("true") && gst::SdkValueOn("1") && gst::SdkValueOn("extended"));
  static_assert(!gst::SdkValueOn("false") && !gst::SdkValueOn("0") && !gst::SdkValueOn("") &&
                !gst::SdkValueOn("standard") && !gst::SdkValueOn("TRUE"));
  // Only the scene pass handed 2 samples, and only while active.
  static_assert(gst::UseHostBegin(Guard::kActive, true, 2));
  static_assert(!gst::UseHostBegin(Guard::kActive, true, 4) &&
                !gst::UseHostBegin(Guard::kActive, true, 1) &&
                !gst::UseHostBegin(Guard::kActive, false, 2) &&
                !gst::UseHostBegin(Guard::kOff, true, 2) &&
                !gst::UseHostBegin(Guard::kRefusedMissing, true, 2) &&
                !gst::UseHostBegin(Guard::kRefusedSdkOff, true, 2));
  Check(gst::kExtendedEdramCvar == "gpu_edram_extended" && gst::kCvar == "mcla_guest_single_tile" &&
            gst::kKey == "guest_single_tile",
        "names");
  Check(gst::GuardLine(Guard::kActive, true, "true") ==
            "MCLA_GTILE1 v=1 key=guest_single_tile requested=1 sdk_cvar=gpu_edram_extended "
            "registered=1 sdk_value=true active=1 result=active budget=1472",
        "guard line: active");
  Check(gst::GuardLine(Guard::kRefusedMissing, false, "") ==
            "MCLA_GTILE1 v=1 key=guest_single_tile requested=1 sdk_cvar=gpu_edram_extended "
            "registered=0 sdk_value= active=0 result=refused_sdk_cvar_missing budget=1024",
        "guard line: refused, the SDK has no cvar");
  Check(Has(gst::GuardLine(Guard::kRefusedSdkOff, true, "false"),
            "registered=1 sdk_value=false active=0 result=refused_sdk_cvar_off budget=1024"),
        "guard line: refused, the SDK cvar is off");
}

void TestLine() {
  gt::Observation o;
  o.tiles = 2;
  o.msaa = 2;
  o.game_msaa = 2;
  o.width = 1280;
  o.height = 720;
  o.mode = 2;
  o.sd = 0;
  o.force4 = 0;
  o.first_span = 512;
  o.rule_tiles = 2;
  const std::string stock = gt::Line(o, 0, gt::Where::kScene, 1);
  Check(stock ==
            "MCLA_GTILE v=1 tiles=2 msaa=2 surface=1280x720 forced4x=0 requested_msaa=0 "
            "applied=0 where=scene game_msaa=2 mode=2 sd=0 force4=0 tile_span=512 "
            "rule_tiles=2 rule_ok=1 calls=1",
        "key off: the l107 line, nothing appended");
  gt::Observation s = o;
  s.tiles = 1;
  s.first_span = 720;
  s.rule_tiles = 1;
  s.budget = gst::kSingleTileBudget;
  s.single_tile = true;
  Check(gt::Line(s, 0, gt::Where::kScene, 3) ==
            "MCLA_GTILE v=1 tiles=1 msaa=2 surface=1280x720 forced4x=0 requested_msaa=0 "
            "applied=0 where=scene game_msaa=2 mode=2 sd=0 force4=0 tile_span=720 "
            "rule_tiles=1 rule_ok=1 calls=3 single_tile=1 budget=1472",
        "key active, scene: one tile, budget 1472");
  gt::Observation shadow = o;
  shadow.budget = gst::kStockBudget;
  Check(Has(gt::Line(shadow, 0, gt::Where::kShadow, 1), "where=shadow") &&
            Has(gt::Line(shadow, 0, gt::Where::kShadow, 1), "calls=1 single_tile=0 budget=1024"),
        "key active, another caller: the stock budget is reported");
  Check(!(s == o), "the budget is part of the observation (a change writes a line)");

  gt::State st;
  Check(!Has(gt::StateJson(st), "single_tile"), "F10: nothing added while the key is off");
  st.single_tile = Guard::kActive;
  st.host_begin_calls = 5;
  st.raised_calls = 4;
  const std::string json = gt::StateJson(st);
  Check(Has(json, ", \"single_tile\": {\"guard\": \"active\", \"host_begin_calls\": 5, "
                  "\"raised_calls\": 4}}") &&
            json.back() == '}',
        "F10: the single-tile block");
  st.single_tile = Guard::kRefusedSdkOff;
  Check(Has(gt::StateJson(st), "\"guard\": \"refused_sdk_cvar_off\""), "F10: refused");
}

// --- the transcription against the generated function --------------------------
std::string ReadFile(const std::string &path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream text;
  text << in.rdbuf();
  return text.str();
}

std::string Trim(const std::string &line) {
  size_t b = 0;
  while (b < line.size() && (line[b] == ' ' || line[b] == '\t')) {
    ++b;
  }
  size_t e = line.size();
  while (e > b && (line[e - 1] == ' ' || line[e - 1] == '\t' || line[e - 1] == '\r')) {
    --e;
  }
  return line.substr(b, e - b);
}

std::vector<std::string> Lines(const std::string &text) {
  std::vector<std::string> out;
  std::istringstream in(text);
  std::string line;
  while (std::getline(in, line)) {
    out.push_back(Trim(line));
  }
  return out;
}

// The generated body from the prologue line to its final `return;`.
std::vector<std::string> GeneratedBody(const std::string &g2) {
  const std::string head = "DEFINE_REX_FUNC(sub_8217A470) {";
  const size_t begin = g2.find(head);
  Check(begin != std::string::npos, "sub_8217A470 is in unit 2");
  const size_t end = g2.find("DEFINE_REX_FUNC(", begin + head.size());
  const std::vector<std::string> all =
      Lines(g2.substr(begin, end == std::string::npos ? std::string::npos : end - begin));
  std::vector<std::string> body;
  bool in = false;
  for (const auto &line : all) {
    if (line == "REX_FUNC_PROLOGUE(0x8217A470);") {
      in = true;
    }
    if (in) {
      body.push_back(line);
    }
  }
  while (!body.empty() && body.back() != "return;") {
    body.pop_back();  // the closing brace and blank lines
  }
  return body;
}

void TestTranscription() {
  const std::string g2 = ReadFile(std::string(MCLA_GST_GENERATED_DIR) + "/mcla_recomp.2.cpp");
  const std::string host = ReadFile(std::string(MCLA_GST_SOURCE_DIR) + "/mcla_guest_single_tile.cpp");
  const std::vector<std::string> gen = GeneratedBody(g2);
  Check(gen.size() > 800 && gen.front() == "REX_FUNC_PROLOGUE(0x8217A470);" &&
            gen.back() == "return;",
        "the generated body (prologue .. return)");

  std::vector<std::string> mine;
  {
    bool in = false;
    for (const auto &line : Lines(host)) {
      if (line == "// TRANSCRIPTION-END") {
        in = false;
      }
      if (in) {
        mine.push_back(line);
      }
      if (line == "// TRANSCRIPTION-BEGIN") {
        in = true;
      }
    }
  }
  // The transcription opens with "//@" block annotations (skipped by the
  // comparison below); the first transcribed line is the prologue.
  size_t first = 0;
  while (first < mine.size() && mine[first].rfind("//@", 0) == 0) {
    ++first;
  }
  Check(first < mine.size() && mine[first] == "REX_FUNC_PROLOGUE(0x8217A470);",
        "the transcription starts at the prologue (after its annotations)");

  // Walk both: annotations skipped, one change block replacing one line.
  const std::string original_r5 =
      "ctx.r5.u64 = __builtin_rotateleft64(ctx.r11.u32 | (ctx.r11.u64 << 32), 10) & 0xFFFFFC00;";
  size_t gi = 0;
  int changes = 0;
  size_t compared = 0;
  for (size_t hi = 0; hi < mine.size(); ++hi) {
    const std::string &line = mine[hi];
    if (line.rfind("//@", 0) == 0) {
      continue;
    }
    if (line == "// MCLA-CHANGE-BEGIN 1") {
      ++changes;
      // The replaced generated line: the shift at 0x8217A688, in the row
      // block (after the label 0x8217A680, `addi r8,r28,159`, `li r9,160`).
      Check(gi >= 6 && gen[gi - 1] == "// rlwinm r5,r11,10,0,21" &&
                gen[gi - 3] == "// li r9,160" && gen[gi - 5] == "// addi r8,r28,159" &&
                gen[gi - 6] == "rex::ppc::SetGuestProgramCounter(ctx, 0x8217A680);",
            "the change sits at 0x8217A688 in the row rule");
      Check(gi < gen.size() && gen[gi] == original_r5, "it replaces the budget shift");
      bool keeps_original = false;
      bool uses_budget = false;
      for (++hi; hi < mine.size() && mine[hi] != "// MCLA-CHANGE-END"; ++hi) {
        keeps_original = keeps_original || mine[hi] == original_r5;
        uses_budget = uses_budget || Has(mine[hi], "RowsBudget(active, ctx.r18.s32, "
                                                   "ctx.r28.s32, ctx.r25.s32, ctx.r27.s32)");
      }
      Check(hi < mine.size(), "the change block is closed");
      Check(keeps_original && uses_budget,
            "the change keeps the original expression for the stock budget");
      ++gi;  // one generated line replaced
      continue;
    }
    if (gi >= gen.size() || line != gen[gi]) {
      std::fprintf(stderr, "transcription line %zu differs from generated line %zu:\n  %s\n  %s\n",
                   hi, gi, line.c_str(), gi < gen.size() ? gen[gi].c_str() : "<end>");
      Check(false, "the transcription equals the generated function");
    }
    ++gi;
    ++compared;
  }
  Check(changes == 1, "exactly one change block");
  Check(gi == gen.size() && compared + 1 == gen.size(),
        "every generated line is transcribed (all but the one replaced)");
  // The column rule keeps its own shift (not changed).
  size_t column_shifts = 0;
  for (const auto &line : mine) {
    column_shifts += line == "// rlwinm r5,r10,10,0,21" ? 1 : 0;
  }
  Check(column_shifts == 1, "the column rule's shift is transcribed unchanged");
}

// Generated facts the rule and the design rely on.
void TestGeneratedFacts() {
  const std::string g2 = ReadFile(std::string(MCLA_GST_GENERATED_DIR) + "/mcla_recomp.2.cpp");
  const std::vector<std::string> gen = GeneratedBody(g2);
  auto in_order = [&](const std::vector<std::string> &want, const char *what) {
    size_t at = 0;
    for (const auto &w : want) {
      while (at < gen.size() && gen[at] != w) {
        ++at;
      }
      if (at == gen.size()) {
        std::fprintf(stderr, "missing: %s\n", w.c_str());
      }
      Check(at < gen.size(), what);
      ++at;
    }
  };
  in_order({"// mr r18,r6", "// mr r31,r7", "// mr r27,r8", "loc_8217A5B0:", "// cmpwi cr6,r18,1",
            "// li r10,80", "// li r10,80", "// li r10,40", "// li r11,16", "// li r11,8"},
           "tile size from the sample count (0x8217A5B0..0x8217A5E8)");
  in_order({"loc_8217A680:", "// addi r8,r28,159", "// li r9,160", "// rlwinm r5,r11,10,0,21",
            "// divwu r11,r8,r9", "// divw r31,r3,r10", "// divw r8,r5,r31",
            "// rlwinm r8,r8,0,0,26", "// subf r11,r4,r8", "// subf r5,r27,r8",
            "// add r11,r11,r25", "// divw r11,r11,r5", "// stw r11,-104(r16)"},
           "the row rule and the count store (0x8217A680..0x8217A6FC)");
  in_order({"loc_8217A700:", "// addi r11,r7,159", "// addi r10,r8,31", "// divwu r11,r11,r9",
            "// rlwinm r26,r10,0,0,26", "// rlwinm r24,r9,5,0,26"},
           "the surface: padded width x (rows rounded to 32), no clamp to the height");
  in_order({"loc_8217A7AC:", "// lwz r3,-25232(r23)", "// stw r11,164(r1)", "// li r5,2",
            "// lwz r10,56(r11)", "// stw r3,180(r1)", "// stw r19,200(r1)",
            "// stw r10,192(r1)", "// li r5,3", "// lwz r10,56(r6)"},
           "colour (type 2) then depth (type 3, +180 = colour) through vtable +56");
  in_order({"loc_8217A87C:", "// lwz r8,-104(r16)", "loc_8217A8DC:", "// subf r6,r27,r26",
            "// cmpw cr6,r25,r9", "// mr r9,r25"},
           "row rectangles: [0, i(r-o), w, min(..+r, h)] with r = the surface rows r26");
  in_order({"// lwz r5,-104(r16)", "// bl 0x8241be78", "// bl 0x82416540", "return;"},
           "the D3D tiling begin with the stored count");
  // The rows in the rectangles are r26 (the 32-rounded surface rows), equal
  // to r8 because rows are already a multiple of 32.
  static_assert((gst::Rows(1280, 720, 2, 0, gst::kSingleTileBudget).rows & 31) == 0);
}

}  // namespace

int main() {
  TestRuleTable();
  TestBudget();
  TestGuard();
  TestLine();
  TestTranscription();
  TestGeneratedFacts();
  std::printf("mcla_guest_single_tile_test: %d checks passed\n", checks);
  return 0;
}
