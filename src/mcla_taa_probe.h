#pragma once

// l122 Stage 0 of the temporal upscaler design (MCLA_TAA_* v=1 lines; see
// docs/evidence/M11-l122-temporal-upscaler-design-20261212.md). Read-only
// instrumentation: it proves where the main-scene camera lives in guest memory
// and which viewport is current when the scene's tiling ends, before any
// jitter or motion-vector code relies on it. Pure helpers here (unit-testable
// without a guest); the hooks are in mcla_taa_probe.cpp.
//
// Guest layout (our own reading of generated/default; file:line there):
// - Current viewport pointer: word 0x82839704 (lis 0x8284, -26876; read in
//   sub_8217C018, mcla_recomp.2.cpp 47262-47329, and sub_822E8780,
//   mcla_recomp.15.cpp ~15626).
// - Viewport object (setters sub_8217C088 SetWorld, sub_8217CE80 /
//   sub_8217CFD0 SetCamera, sub_8217CD88 SetProjection, sub_8217CDF8 near/far):
//   +0 world (raw), +64 camera (camera-to-world), +128 world (w column forced),
//   +192 WorldView, +256 WorldViewProj, +320 camera (masked w), +384 view,
//   +448 projection, +512 = f(+576, WVP), +704 / +708 near / far.
//   sub_8217C018 regenerates +192 = f(+384, +128), +256 = f(+448, +192),
//   +512 = f(+576, +256) through sub_8215E000 (operand order NOT verified).
// - sub_8217BDE8(r3 = viewport): when the viewport is current, uploads 16
//   vec4 from viewport+128 to vertex constants c0-c15 through
//   sub_82417678(device, 0, data, 16, 0xF000000000000000) (mcla_recomp.2.cpp
//   46919-46998): c0-c3 World, c4-c7 WorldView, c8-c11 WorldViewProj,
//   c12-c15 camera (gViewInverse). Called on every SetWorld.
// - sub_822E8780 (once per frame from 0x822D23E8; object word 0x8287E128):
//   at its end copies the current viewport's +64 camera to object +208, so at
//   ENTRY object +208 holds the previous frame's camera (the motion-blur
//   history). The previous projection is not kept by the game.
// - EndTiledRendering sub_8217B430: the scene's resolves (M11-l107 note).
// Meanings marked "verified" in the design note were read in the generated
// code; matrix multiply order and handedness are checked at run time by the
// inverse errors below, not assumed.

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace mcla::taa_probe {

inline constexpr uint32_t kCurrentViewportPtr = 0x82839704u;
inline constexpr uint32_t kMotionBlurObjectPtr = 0x8287E128u;
inline constexpr uint32_t kMotionBlurPrevCamera = 208;
inline constexpr uint32_t kVpCamera = 64;
inline constexpr uint32_t kVpWorldView = 192;
inline constexpr uint32_t kVpWorldViewProj = 256;
inline constexpr uint32_t kVpView = 384;
inline constexpr uint32_t kVpProjection = 448;
inline constexpr uint32_t kVpNear = 704;
inline constexpr uint32_t kVpFar = 708;
inline constexpr uint32_t kMatrixBytes = 64;

// Up to this many distinct (viewport, caller) pairs of sub_8217BDE8 per
// captured frame; the rest are counted as overflow.
inline constexpr size_t kMaxUploadSites = 12;
// At most this many EndTiledRendering lines per captured frame.
inline constexpr uint32_t kMaxEndLines = 4;

// 16 floats, as stored in guest memory: four 16-byte rows (row r = m[4r..4r+3]).
using Mat4 = std::array<float, 16>;

inline Mat4 Identity() {
  Mat4 m{};
  m[0] = m[5] = m[10] = m[15] = 1.0f;
  return m;
}

// Row-major product a * b (row-vector convention, as D3D9-era code uses).
inline Mat4 Mul(const Mat4 &a, const Mat4 &b) {
  Mat4 r{};
  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      float s = 0.0f;
      for (int k = 0; k < 4; ++k) {
        s += a[i * 4 + k] * b[k * 4 + j];
      }
      r[i * 4 + j] = s;
    }
  }
  return r;
}

inline float MaxAbsDiff(const Mat4 &a, const Mat4 &b) {
  float d = 0.0f;
  for (size_t i = 0; i < a.size(); ++i) {
    const float x = std::fabs(a[i] - b[i]);
    if (!(x <= d)) {  // also propagates NaN
      d = x;
    }
  }
  return d;
}

inline bool AllFinite(const Mat4 &m) {
  for (float v : m) {
    if (!std::isfinite(v)) {
      return false;
    }
  }
  return true;
}

// How far camera * view (and view * camera) is from the identity: near 0 when
// +384 really is the inverse of the +64 camera.
struct InverseCheck {
  float cam_view = 0.0f;
  float view_cam = 0.0f;
};

inline InverseCheck CheckInverse(const Mat4 &camera, const Mat4 &view) {
  const Mat4 id = Identity();
  return {MaxAbsDiff(Mul(camera, view), id), MaxAbsDiff(Mul(view, camera), id)};
}

// Projection shape for both storage conventions. Row-vector D3D perspective:
// m[11] = +-1, m[15] = 0, translation in row 3. Column-vector (transposed):
// m[14] = +-1, m[15] = 0. Orthographic: m[15] = 1 and m[11], m[14] = 0.
enum class ProjKind { kUnknown, kPerspRow, kPerspColumn, kOrtho };

inline ProjKind ClassifyProjection(const Mat4 &p) {
  auto near_one = [](float v) { return std::fabs(std::fabs(v) - 1.0f) < 1e-3f; };
  auto near_zero = [](float v) { return std::fabs(v) < 1e-5f; };
  if (near_zero(p[15]) && near_one(p[11])) {
    return ProjKind::kPerspRow;
  }
  if (near_zero(p[15]) && near_one(p[14])) {
    return ProjKind::kPerspColumn;
  }
  if (near_one(p[15]) && near_zero(p[11]) && near_zero(p[14])) {
    return ProjKind::kOrtho;
  }
  return ProjKind::kUnknown;
}

inline const char *ProjKindName(ProjKind k) {
  switch (k) {
    case ProjKind::kPerspRow:
      return "persp_row";
    case ProjKind::kPerspColumn:
      return "persp_col";
    case ProjKind::kOrtho:
      return "ortho";
    default:
      return "unknown";
  }
}

// Vertical field of view (radians) and aspect from a perspective matrix
// (m[5] = cot(fov_y / 2), m[0] = m[5] / aspect); 0 when not perspective.
inline float FovY(const Mat4 &p) {
  return p[5] != 0.0f ? 2.0f * std::atan(1.0f / std::fabs(p[5])) : 0.0f;
}
inline float Aspect(const Mat4 &p) { return p[0] != 0.0f ? p[5] / p[0] : 0.0f; }

// Where a projection jitter would go: the row-vector terms that move x / y by
// a constant in NDC (m[8], m[9]) and the column-vector ones (m[2], m[6]).
// Non-zero values already present mean the game jitters or offsets itself.
struct JitterSlots {
  float row_x = 0.0f, row_y = 0.0f, col_x = 0.0f, col_y = 0.0f;
};
inline JitterSlots ReadJitterSlots(const Mat4 &p) { return {p[8], p[9], p[2], p[6]}; }

// Distance between the translation rows (row 3) of two camera matrices, in
// guest units (metres if the game uses metres): the camera's motion over one
// frame when `a` is the previous camera.
inline float TranslationDelta(const Mat4 &a, const Mat4 &b) {
  const float dx = a[12] - b[12], dy = a[13] - b[13], dz = a[14] - b[14];
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

inline std::string MatText(const Mat4 &m) {
  std::string s;
  char buf[24];
  for (size_t i = 0; i < m.size(); ++i) {
    std::snprintf(buf, sizeof(buf), i ? ",%.6g" : "%.6g", static_cast<double>(m[i]));
    s += buf;
  }
  return s;
}

struct UploadSite {
  uint32_t viewport = 0;
  uint32_t caller = 0;
  uint32_t calls = 0;
};

// Counts sub_8217BDE8 calls of one captured frame by (viewport, caller).
class UploadCensus {
 public:
  void Reset() {
    count_ = 0;
    overflow_ = 0;
    total_ = 0;
  }
  void Add(uint32_t viewport, uint32_t caller) {
    ++total_;
    for (size_t i = 0; i < count_; ++i) {
      if (sites_[i].viewport == viewport && sites_[i].caller == caller) {
        ++sites_[i].calls;
        return;
      }
    }
    if (count_ < sites_.size()) {
      sites_[count_++] = {viewport, caller, 1};
    } else {
      ++overflow_;
    }
  }
  std::string Line(uint64_t frame, uint32_t scene_viewport) const {
    std::string s = "MCLA_TAA_UPL v=1 frame=" + std::to_string(frame) +
                    " total=" + std::to_string(total_) + " sites=" + std::to_string(count_) +
                    " overflow=" + std::to_string(overflow_);
    char buf[64];
    for (size_t i = 0; i < count_; ++i) {
      std::snprintf(buf, sizeof(buf), " s%zu=%08X:%08X:%u%s", i, sites_[i].viewport,
                    sites_[i].caller, sites_[i].calls,
                    sites_[i].viewport == scene_viewport ? "*" : "");
      s += buf;
    }
    return s;
  }
  uint32_t total() const { return total_; }

 private:
  std::array<UploadSite, kMaxUploadSites> sites_{};
  size_t count_ = 0;
  uint32_t overflow_ = 0;
  uint32_t total_ = 0;
};

}  // namespace mcla::taa_probe
