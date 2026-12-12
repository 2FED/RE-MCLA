// l122 Stage 0 of the temporal upscaler: main-scene camera probe
// (MCLA_TAA_CAM / MCLA_TAA_UPL / MCLA_TAA_END v=1). See mcla_taa_probe.h for
// the guest layout and its generated-code citations, and
// docs/evidence/M11-l122-temporal-upscaler-design-20261212.md (Stage 0).
//
// Three strong overrides, active only with the init-only int mcla_taa_probe
// (period in game frames, default 0 = off; with it off each hook is one
// static int test and the original call). They call the ORIGINAL and only
// read guest memory through the checked reader; guest memory and registers
// are never written.
//   sub_822E8780 (motion-blur camera history, main thread, once per frame):
//     the frame clock. Every `period` frames, at entry, one MCLA_TAA_CAM line:
//     the current viewport's camera / view / projection / near / far, the
//     previous frame's camera kept by the game (object +208), and the checks
//     that settle the matrix conventions (camera x view inverse error,
//     projection shape, FOV, aspect, jitter slots, camera motion per frame).
//   sub_8217BDE8 (c0-c15 upload, r3 = viewport): during the captured frame,
//     calls counted by (viewport, caller); closed at the next frame hook as
//     one MCLA_TAA_UPL line (the scene viewport marked with '*').
//   sub_8217B430 (EndTiledRendering): during the captured frame, up to four
//     MCLA_TAA_END lines: caller, current viewport, whether it is the captured
//     one and whether its view still equals the captured view.
// Threading: the frame hook runs on the main thread; uploads and the tiling
// end may run on the render thread and belong to the same or the previous
// game frame. The census window is "between two frame hooks"; the lines say
// so (window=hook).

#include "mcla_taa_probe.h"

#include "mcla_guest_reader.h"
#include "mcla_init.h"
#include "mcla_logging.h"

#include <rex/cvar.h>

#include <atomic>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

REXCVAR_DEFINE_INT32(mcla_taa_probe, 0, "MCLA",
    "Temporal upscaler Stage 0: every N game frames log the main-scene camera "
    "(MCLA_TAA_CAM), the c0-c15 upload sites of the next frame (MCLA_TAA_UPL) "
    "and the viewport at EndTiledRendering (MCLA_TAA_END); 0 = off "
    "(diagnostic, read-only)")
    .range(0, 1000000)
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace {

namespace tp = mcla::taa_probe;

int32_t Period() {
  static const int32_t value = REXCVAR_GET(mcla_taa_probe);
  return value;
}

struct Shared {
  std::mutex mutex;
  // Under the mutex.
  tp::UploadCensus census;
  uint64_t capture_frame = 0;
  uint32_t scene_viewport = 0;
  tp::Mat4 scene_view{};
  uint32_t end_lines = 0;
  bool configured = false;
};

Shared &SharedState() {
  static Shared shared;
  return shared;
}

std::atomic<uint64_t> g_frames{0};
std::atomic<bool> g_capture{false};

bool ReadMat(const mcla::guest::Reader &reader, uint32_t address, tp::Mat4 &out) {
  bool ok = true;
  for (uint32_t i = 0; i < 16; ++i) {
    out[i] = reader.F32(address + 4 * i, ok);
  }
  return ok;
}

// The MCLA_TAA_CAM line of one captured frame. Fills the scene viewport and
// view for the census and the tiling-end lines.
std::string CameraLine(uint8_t *base, uint64_t frame, uint32_t &viewport_out,
                       tp::Mat4 &view_out) {
  const mcla::guest::Reader reader = mcla::guest::HookReader(base);
  bool ok = true;
  const uint32_t vp = reader.U32(tp::kCurrentViewportPtr, ok);
  const uint32_t obj = reader.U32(tp::kMotionBlurObjectPtr, ok);
  viewport_out = vp;
  std::string s = "MCLA_TAA_CAM v=1 frame=" + std::to_string(frame);
  char buf[256];
  std::snprintf(buf, sizeof(buf), " vp=%08X mb_obj=%08X", vp, obj);
  s += buf;
  if (!ok || !vp) {
    return s + " ok=0 reason=vp";
  }
  tp::Mat4 camera{}, view{}, proj{}, wv{}, wvp{}, prev{};
  bool cam_ok = ReadMat(reader, vp + tp::kVpCamera, camera);
  bool view_ok = ReadMat(reader, vp + tp::kVpView, view);
  bool proj_ok = ReadMat(reader, vp + tp::kVpProjection, proj);
  bool wv_ok = ReadMat(reader, vp + tp::kVpWorldView, wv);
  bool wvp_ok = ReadMat(reader, vp + tp::kVpWorldViewProj, wvp);
  bool nf_ok = true;
  const float z_near = reader.F32(vp + tp::kVpNear, nf_ok);
  const float z_far = reader.F32(vp + tp::kVpFar, nf_ok);
  bool prev_ok = obj != 0 && ReadMat(reader, obj + tp::kMotionBlurPrevCamera, prev);
  view_out = view;
  const bool finite = cam_ok && view_ok && proj_ok && tp::AllFinite(camera) &&
                      tp::AllFinite(view) && tp::AllFinite(proj);
  if (!finite) {
    return s + " ok=0 reason=read";
  }
  const tp::InverseCheck inv = tp::CheckInverse(camera, view);
  const tp::ProjKind kind = tp::ClassifyProjection(proj);
  const tp::JitterSlots js = tp::ReadJitterSlots(proj);
  // View x Proj (row-vector order) for the record: the camera-only
  // reprojection matrix if the order checks out.
  const tp::Mat4 vp_row = tp::Mul(view, proj);
  std::snprintf(buf, sizeof(buf),
                " ok=1 inv_cv=%.3g inv_vc=%.3g proj=%s fov_y=%.5g aspect=%.5g near=%.6g "
                "far=%.6g nf_ok=%d jit_row=%.3g,%.3g jit_col=%.3g,%.3g",
                static_cast<double>(inv.cam_view), static_cast<double>(inv.view_cam),
                tp::ProjKindName(kind), static_cast<double>(tp::FovY(proj)),
                static_cast<double>(tp::Aspect(proj)), static_cast<double>(z_near),
                static_cast<double>(z_far), nf_ok ? 1 : 0, static_cast<double>(js.row_x),
                static_cast<double>(js.row_y), static_cast<double>(js.col_x),
                static_cast<double>(js.col_y));
  s += buf;
  if (prev_ok && tp::AllFinite(prev)) {
    std::snprintf(buf, sizeof(buf), " prev_ok=1 cam_move=%.5g",
                  static_cast<double>(tp::TranslationDelta(prev, camera)));
    s += buf;
  } else {
    s += " prev_ok=0";
  }
  // Is +256 = +192 x +448 (row order)? Small only when the last SetWorld's
  // matrices were regenerated in that order.
  if (wv_ok && wvp_ok && tp::AllFinite(wv) && tp::AllFinite(wvp)) {
    std::snprintf(buf, sizeof(buf), " wvp_row_err=%.3g wvp_col_err=%.3g",
                  static_cast<double>(tp::MaxAbsDiff(tp::Mul(wv, proj), wvp)),
                  static_cast<double>(tp::MaxAbsDiff(tp::Mul(proj, wv), wvp)));
    s += buf;
  }
  s += " cam=" + tp::MatText(camera) + " view=" + tp::MatText(view) +
       " proj=" + tp::MatText(proj) + " vp_row=" + tp::MatText(vp_row);
  if (prev_ok) {
    s += " prev=" + tp::MatText(prev);
  }
  return s;
}

void OnFrame(uint8_t *base) {
  const int32_t period = Period();
  const uint64_t frame = g_frames.fetch_add(1, std::memory_order_relaxed) + 1;
  std::vector<std::string> lines;
  auto &s = SharedState();
  {
    std::lock_guard guard(s.mutex);
    if (!s.configured) {
      s.configured = true;
      lines.push_back("MCLA_TAA_PROBE v=1 kind=config period=" + std::to_string(period) +
                      " window=hook");
    }
    if (g_capture.load(std::memory_order_acquire)) {
      g_capture.store(false, std::memory_order_release);
      lines.push_back(s.census.Line(s.capture_frame, s.scene_viewport));
    }
    if (frame % static_cast<uint64_t>(period) == 0) {
      uint32_t viewport = 0;
      tp::Mat4 view{};
      lines.push_back(CameraLine(base, frame, viewport, view));
      s.census.Reset();
      s.capture_frame = frame;
      s.scene_viewport = viewport;
      s.scene_view = view;
      s.end_lines = 0;
      g_capture.store(true, std::memory_order_release);
    }
  }
  for (const std::string &line : lines) {
    MCLA_APP_INFO("{}", line);
  }
}

}  // namespace

// Motion-blur camera history, once per frame: the probe's frame clock.
REX_EXTERN(sub_822E8780) {
  if (Period() > 0) {
    OnFrame(base);
  }
  __imp__sub_822E8780(ctx, base);
}

// c0-c15 upload of a viewport: r3 = the viewport.
REX_EXTERN(sub_8217BDE8) {
  if (Period() > 0 && g_capture.load(std::memory_order_acquire)) {
    auto &s = SharedState();
    std::lock_guard guard(s.mutex);
    s.census.Add(ctx.r3.u32, static_cast<uint32_t>(ctx.lr));
  }
  __imp__sub_8217BDE8(ctx, base);
}

// EndTiledRendering: the scene's resolves follow inside it.
REX_EXTERN(sub_8217B430) {
  if (Period() > 0 && g_capture.load(std::memory_order_acquire)) {
    std::string line;
    {
      auto &s = SharedState();
      std::lock_guard guard(s.mutex);
      if (s.end_lines < tp::kMaxEndLines) {
        ++s.end_lines;
        const mcla::guest::Reader reader = mcla::guest::HookReader(base);
        bool ok = true;
        const uint32_t vp = reader.U32(tp::kCurrentViewportPtr, ok);
        tp::Mat4 view{};
        const bool view_ok = ok && vp && ReadMat(reader, vp + tp::kVpView, view);
        char buf[200];
        std::snprintf(buf, sizeof(buf),
                      "MCLA_TAA_END v=1 frame=%llu i=%u lr=%08X vp=%08X same_vp=%d "
                      "view_diff=%.3g",
                      static_cast<unsigned long long>(s.capture_frame), s.end_lines,
                      static_cast<uint32_t>(ctx.lr), vp, vp == s.scene_viewport ? 1 : 0,
                      view_ok ? static_cast<double>(tp::MaxAbsDiff(view, s.scene_view))
                              : -1.0);
        line = buf;
      }
    }
    if (!line.empty()) {
      MCLA_APP_INFO("{}", line);
    }
  }
  __imp__sub_8217B430(ctx, base);
}
