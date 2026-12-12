// M11 l107 guest tiling and scene MSAA (MCLA_GTILE v=1). See
// mcla_guest_tiling.h for the guest layout and its generated-code citations,
// and docs/evidence/M11-l107-guest-tiling-and-msaa-20261117.md (RE,
// mechanism, risks).
//
// One strong override; it calls the ORIGINAL:
//   sub_8217A470 (BeginTiledRendering; from the scene begin, the SD pass and
//     the shadow / depth collector pass): before the original, with
//     mcla_guest_msaa_scene 1 or 2 (default 0, off) and a call from one of
//     the two renderer passes whose sample count r6 is higher, lowers r6 to
//     the request. After the original (always) it reads the tile count and
//     rectangles the game stored and the renderer bytes that decide the
//     count, and writes one MCLA_GTILE line per caller at the first call and
//     whenever the observation changes (at most 32 lines per caller).
// With the cvar at its default no guest memory or register is written; the
// only effect is the reads and the lines.
// l122: with mcla_guest_single_tile (default off) AND the SDK's extended
// EDRAM cvar on, the scene call handed 2 samples runs
// MclaGuestBeginTiledHost (mcla_guest_single_tile.cpp, the original with the
// row budget raised for 1280x720) instead of the original. With the key off
// the guard returns kOff without reading any SDK cvar, no line is added and
// the original runs exactly as before.

#include "mcla_guest_tiling.h"

#include "mcla_guest_msaa.h"
#include "mcla_init.h"
#include "mcla_logging.h"

#include <rex/cvar.h>

#include <atomic>
#include <mutex>
#include <string>

REXCVAR_DEFINE_INT32(mcla_guest_msaa_scene, 0, "MCLA",
    "Draw the game's main scene (and its SD-output pass) with at most this "
    "many samples: 1 or 2 (0 = the game's own count, 4x on the 960x540 SD "
    "guest mode); 1 also sets the renderer mode +384 to 1 at creation "
    "(dev control; MCLA_GTILE)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

REXCVAR_DEFINE_BOOL(mcla_guest_collector_2x, false, "MCLA",
    "Hand the game's shadow / depth collector pass 2 samples instead of 4 "
    "while its scene runs at 2x or lower (HiDef path), so the two share a "
    "sample count (dev control; MCLA_GTILE where=shadow)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

// l122 (docs/evidence/M11-l122-guest-single-tile-20261212.md).
REXCVAR_DEFINE_BOOL(mcla_guest_single_tile, false, "MCLA",
    "Lay out the game's 1280x720 2x main scene in ONE tile (budget 1472 EDRAM "
    "tiles instead of 1024; colour + depth 2944 tiles) through a host "
    "transcription of BeginTiledRendering; refused unless the SDK's extended "
    "EDRAM cvar is on (dev control; MCLA_GTILE1, MCLA_GTILE single_tile=)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace {

namespace gt = mcla::guest_tiling;
namespace gst = mcla::guest_single_tile;

// l122: the guard, decided once at the first BeginTiledRendering call (the
// graphics plugin, which registers the SDK cvar, is loaded by then; both
// cvars are init-only). One MCLA_GTILE1 line when the key is set.
gst::Guard SingleTileGuard() {
  static const gst::Guard guard = [] {
    const bool requested = REXCVAR_GET(mcla_guest_single_tile);
    if (!requested) {
      return gst::Guard::kOff;
    }
    const bool registered = rex::cvar::GetFlagInfo(gst::kExtendedEdramCvar) != nullptr;
    const std::string text =
        registered ? rex::cvar::GetFlagByName(gst::kExtendedEdramCvar) : std::string();
    const gst::Guard g = gst::Decide(true, registered, gst::SdkValueOn(text));
    MCLA_APP_INFO("{}", gst::GuardLine(g, registered, text));
    return g;
  }();
  return guard;
}

int32_t Cvar() {
  static const int32_t value = REXCVAR_GET(mcla_guest_msaa_scene);
  return value;
}

bool CollectorCvar() {
  static const bool value = REXCVAR_GET(mcla_guest_collector_2x);
  return value;
}

// l109: the count last handed to the scene pass (-1 before the first).
std::atomic<int> g_scene_count{-1};

struct Shared {
  std::mutex mutex;
  gt::State state;  // under the mutex
};

Shared &SharedState() {
  static Shared shared;
  return shared;
}

int32_t S32(uint8_t *base, uint32_t address) {
  return static_cast<int32_t>(REX_LOAD_U32(address));
}

}  // namespace

// BeginTiledRendering: r6 = the sample count; the return address tells the
// caller.
REX_EXTERN(sub_8217A470) {
  const gt::Where where = gt::FromReturn(static_cast<uint32_t>(ctx.lr));
  const int32_t cvar = Cvar();
  const int requested = gt::RequestedCount(cvar);
  const int game_count = static_cast<int32_t>(ctx.r6.u32);
  int count = gt::AppliedCount(game_count, requested, where);
  // l109: the collector at the scene's sample count (collector_2x).
  const bool collector = CollectorCvar();
  count = gt::CollectorCount(count, collector, where,
                             g_scene_count.load(std::memory_order_relaxed));
  if (where == gt::Where::kScene) {
    g_scene_count.store(count, std::memory_order_relaxed);
  }
  const bool rewrote = count != game_count;
  if (rewrote) {
    ctx.r6.u64 = static_cast<uint64_t>(static_cast<int64_t>(count));
  }

  // The renderer bytes as the callers read them (before the original runs).
  gt::Observation o;
  const uint32_t renderer = REX_LOAD_U32(gt::kRendererPtr);
  int32_t sd_pass_mode = -1;
  if (mcla::guest_msaa::PointerPlausible(renderer)) {
    o.mode = S32(base, renderer + gt::kModeOffset);
    sd_pass_mode = S32(base, renderer + gt::kSdPassModeOffset);
    o.force4 = REX_LOAD_U8(renderer + gt::kForce4Offset);
    uint8_t tls_byte = 1;
    const uint32_t tls = REX_LOAD_U32(ctx.r13.u32);
    if (tls != 0) {
      tls_byte = REX_LOAD_U8(tls + gt::kTlsByteOffset);
    }
    o.sd = gt::EffectiveSdFlag(REX_LOAD_U8(renderer + gt::kSdFlagOffset),
                               REX_LOAD_U8(renderer + gt::kPendingOffset),
                               REX_LOAD_U8(renderer + gt::kPendingValueOffset), tls_byte);
  }
  const bool columns = (ctx.r7.u32 & 1u) != 0;
  const int overlap = static_cast<int32_t>(ctx.r8.u32);

  // l122: with the guest_single_tile key active (SDK extended EDRAM on), the
  // scene pass handed 2 samples runs the host transcription (the original
  // with the row budget raised for 1280x720 only); everything else, and
  // everything with the key off, runs the original generated function.
  const gst::Guard single_tile = SingleTileGuard();
  uint32_t budget = gt::kTileBudget;
  const bool host_begin = gst::UseHostBegin(single_tile, where == gt::Where::kScene, count);
  if (host_begin) {
    MclaGuestBeginTiledHost(ctx, base, true, budget);
  } else {
    __imp__sub_8217A470(ctx, base);
  }

  o.tiles = S32(base, gt::kTileCount);
  o.msaa = count;
  o.game_msaa = game_count;
  o.applied = rewrote;
  o.forced4x = gt::Forced4x(where, game_count, gt::BaseCount(where, o.mode, sd_pass_mode));
  gt::Rect rects[gt::kMaxTileRects];
  const int n = std::clamp(o.tiles, 0, static_cast<int>(gt::kMaxTileRects));
  for (int i = 0; i < n; ++i) {
    const uint32_t at = gt::kTileRects + static_cast<uint32_t>(i) * gt::kTileRectBytes;
    rects[i] = {S32(base, at), S32(base, at + 4), S32(base, at + 8), S32(base, at + 12)};
  }
  const gt::Cover cover = gt::CoverOf(rects, n);
  o.width = cover.width;
  o.height = cover.height;
  o.first_span = columns && n > 0 ? rects[0].x2 - rects[0].x1 : cover.first_span;
  o.rule_tiles =
      gt::GameTileRule(cover.width, cover.height, count, columns, overlap, budget).count;
  if (single_tile == gst::Guard::kActive) {
    o.budget = budget;
    o.single_tile = budget != gt::kTileBudget;
  }

  auto &s = SharedState();
  bool write = false;
  uint64_t calls = 0;
  {
    std::lock_guard guard(s.mutex);
    s.state.cvar = cvar;
    s.state.single_tile = single_tile;
    s.state.host_begin_calls += host_begin ? 1 : 0;
    s.state.raised_calls += o.single_tile ? 1 : 0;
    auto &w = s.state.where[static_cast<size_t>(where)];
    write = gt::Record(w, o, rewrote);
    calls = w.calls;
  }
  if (write) {
    MCLA_APP_INFO("{}", gt::Line(o, where == gt::Where::kShadow && collector ? 2 : requested,
                                 where, calls));
  }
}

std::string MclaGuestTilingStateJson() {
  auto &s = SharedState();
  gt::State state;
  {
    std::lock_guard guard(s.mutex);
    state = s.state;
  }
  state.cvar = Cvar();
  return gt::StateJson(state);
}

// mcla_guest_msaa.cpp: the scene 1x request also makes the creation write.
bool MclaGuestTilingRequestsCreationOne() {
  return gt::RequestsCreationOne(Cvar());
}
