# M11 l122: temporal anti-aliasing and upscaler design (2026-12-12)

Design by an Opus subagent for the primary agent. **Nothing was compiled, built, tested or run.** No
game or launcher start, no git write. Stage 0 code was written as two new host files that are not yet
in CMake (section 6). **Spark not used.** The work was static reading of our SDK and generated code.
One bounded guest search went to a Codex subagent; it is not Spark, and its results were spot-checked
here (section 2.2).

Why: the owner's peer comparison of 2026-12-12 (last entry of `docs/M11-priorities.md`) found that
LARecomp's 40-75 fps at a 4K output had **DLSS Quality on**. We have no temporal upscaler.

Sources:
- SDK `third_party/rexglue-sdk` at `b7cc959` (l121, branch `mcla/m11-l122` per the brief); the
  working tree was clean when read.
- Generated guest code `generated/default` (read only).
- Our research notes `M11-aa-and-scaling-research-20261115.md`,
  `M11-l107-guest-tiling-and-msaa-20261117.md` and `M11-l116-pc-gpu-cat-day-night-20261119.md`.
- Xenia Canary commit `74db632ab` (BSD-3). Its file list and the core patch hunks were read through the
  GitHub API; a copy is in the job scratch folder `upscaler/canary_74db632ab_core.patch`.

GPL and unlicensed peer code was not opened. Peer facts used here (vehicle-id stencil, scene squeeze,
the FSR 3.1 timings at 3x) are the ideas and measurements already written in the research note.

## 0. Summary

- **Insertion point:** in our host render-target path, **before the main scene's colour resolve**. That
  is inside EndTiledRendering `sub_8217B430`, when the scene's float colour (host
  `R16G16B16A16_FLOAT`) and its D24FS8 depth (host `D32_FLOAT_S8X24`) are both alive as host render
  targets. The anti-aliased or upscaled colour is written back into the host render target, then the
  guest's own resolve runs unchanged. Tone map, post, HUD and swap see an ordinary scene texture. The
  present-time path (on the final guest output) is unsuitable; section 1.1 says why.
- **Prerequisite: a one-tile scene.** That means `guest_msaa_scene_1x` at guest 1280x720, the
  extended-EDRAM single tile (parallel work), or the 1080p target, which is already one 2x tile. With
  two tiles the host never holds the whole scene at once.
- **Camera found in the generated code (verified).**
  - The current viewport is word `0x82839704`. View is at +384 and projection at +448.
  - c0-c15 = World, WorldView, WorldViewProj, camera, uploaded by `sub_8217BDE8`.
  - The game keeps the **previous frame's camera** for its own motion blur, at object
    `[0x8287E128]+208`.
- **Jitter can be applied host-side:** add a sub-pixel term to `ndc_offset` in the system constants for
  scene draws only. The translated vertex shader already computes `pos.xyz = pos.xyz*ndc_scale +
  ndc_offset*pos.w`.
- **Recommendation:**
  - **Algorithm:** AMD **FSR 3.1 upscaler through the ffx_api the SDK already integrates**. It is MIT,
    covers D3D12 and Vulkan, runs on NVIDIA, AMD, Intel and Proton/Deck, and its NativeAA mode doubles
    as the temporal AA.
  - **Fallback:** a small **own TAAU** compute shader with jitter, depth reprojection, a YCoCg clamp and
    a history at output resolution.
  - **Later:** DLSS through Streamline as an NVIDIA-only option.
- **The most valuable first product is Stage 1: "scene 1x + TAA" at native scale.** It turns the
  existing one-tile lever into something shippable. That lever already measured -29 % draws and CP
  55.5 -> 41.9 ms on the Deck, but it is held back by aliasing and the KI-089 fence flicker.
  - Upscaling proper (Stage 2) is a second, larger step.
  - Stage 2's gain is bounded: transfers, resolves, shadows and post stay at output size. A peer measured
    only about -0.8 ms at 3x with FSR 3.1 Quality.

## 1. Where can a temporal upscaler take its input and deliver its output?

### 1.1 Option (i): at swap, on the final guest output (rejected for temporal use)

The SDK already has a present-time path:
- `present_effect` offers `bilinear, cas, fsr, fsr2, fsr3` when `REX_HAS_FIDELITYFX_SDK` is defined
  (`src/ui/presenter.cpp:44-74`), plus `present_fsr_quality_mode`.
- With the ffx runtime it calls `D3D12Presenter::DispatchTemporalUpscaler`
  (`src/ui/d3d12/d3d12_presenter.cpp:239-299`).

**This is not a temporal upscaler.**
- It passes the colour texture as colour, as depth and as motion vectors (`:257-263`).
- Jitter is 0 (`:272-273`).
- It sets **`reset = true` every frame** (`:282-284`, comment "doesn't currently provide accurate
  temporal inputs").
- Near, far and FOV are invented constants (`:285-290`).
- The SDK warns about this at start-up (`presenter.cpp:236-243`).

So it is a costly spatial filter. At swap the HUD, the post chain and tone mapping are already
composited, and there is no depth or motion. This point suits only FSR1/CAS, which we already have as
owner keys `present_fsr` / `present_cas` (`src/mcla_dev_overrides.h:1199-1200`).

**Verdict:** keep it for spatial sharpening. Do not use `present_effect=fsr2/fsr3`.

### 1.2 Option (ii): at the scene's colour resolve (recommended)

**Frame structure.**
- Peer profile, research note section 1: scene `2_10_10_10_FLOAT` + `D24FS8` at 2x MSAA, then a
  half-resolution post, luminance, a full-size `16_16_16_16_FLOAT` pass, and the final 8888 target with
  the HUD.
- Our own reading (`M11-l107` section 1):
  - The scene begin `sub_822E5ED8` calls BeginTiledRendering `sub_8217A470` every frame (return
    `0x822E6020`).
  - EndTiledRendering `sub_8217B430` does, for each tile: predication, then two resolves `sub_82420BA8`
    of that tile's rectangle (depth if a depth texture is bound, then colour), then the D3D tiling end
    `sub_8241C308`.
- **"Scene complete" is therefore EndTiledRendering called from the scene path.** The colour resolve
  inside it is the last moment at which the scene exists as a render target.

**Recognising it at runtime (robust, two layers).**

1. **Host guest hook (exact):** EndTiledRendering `sub_8217B430` with the caller (`ctx.lr`), and
   BeginTiledRendering's `where=scene` classification. The latter already exists in
   `src/mcla_guest_tiling.cpp:112-119` (`gt::FromReturn`).
   - The host tells the SDK "scene bracket open / closing" through an exported SDK entry. This is the
     same pattern as `rex_play_window_focus` (`src/mcla_low_latency_win.cpp:124-141`;
     `third_party/rexglue-sdk/src/core/perf/perf_split.cpp:357`).
2. **SDK register check at the resolve (cheap, self-validating).** In `D3D12CommandProcessor::IssueCopy`
   (`src/graphics/d3d12/command_processor.cpp:6989-7025`), before `render_target_cache_->Resolve`:
   - `RB_COPY_CONTROL.copy_src_select` is a colour index (not 4 = depth).
   - `RB_COLOR_INFO[sel].color_format` is `k_2_10_10_10_FLOAT` or `_AS_16_16_16_16`.
   - `RB_SURFACE_INFO` sample count and pitch equal those of the bracket's scene surface.
   - The copy rectangle covers the scene.

   After the resolve, `last_resolve_diag_info()` (`render_target_cache.cpp:2044-2054`; public getter in
   `include/rex/graphics/d3d12/render_target_cache.h:188`) names the destination for the log.

**Delivery at a higher resolution than the guest believes: write back, do not re-plumb.**
- The host scene colour target is `DXGI_FORMAT_R16G16B16A16_FLOAT` (`render_target_cache.cpp:2593-2595`),
  so the input is pre-tone-map HDR.
- The pass reads that target (and depth), runs the AA/upscaler into a temporary texture at output
  scale, and copies the result back into the same host render target. The guest's resolve then dumps
  it as usual.
- Downstream nothing changes: the guest texture is the scene, the scaled-resolve buffer holds it at the
  global scale, and the post and HUD run at the global scale.

**Ordering constraint.** Since l114, `Resolve` first completes owed deferred claims (resolve-only mode).
So the hook must sit **inside** `D3D12RenderTargetCache::Resolve`, after claim completion and before the
copy (`render_target_cache.cpp:2067-2080`), not in `IssueCopy`. That file is being edited by the
extended-EDRAM work; the change is specified in Stage 1, not made.

### 1.3 A lower scene scale with everything else at S_high (Stage 2)

Two ways were evaluated.

**(a) Per-render-target scale class, Canary `74db632ab` generalised.**
- What Canary does (read from the patch):
  - `RenderTargetKey` gets `scale_native : 1`, with the comment "The only classes are the global scale
    and 1x1. Keys never carry arbitrary scales".
  - The class is a function of tile-aligned pitch and sample count (`IsScaleNativeForPitch`), so colour
    and depth of a draw always share a class.
  - `GetDrawScaleX/Y` feed the per-draw viewport, point size and pixel-shader addressing.
  - Transfer shaders gain separate source and destination scales.
  - 1x resolves write unscaled data to shared memory and clear the scaled-resolve page bits
    (`TextureCache::MarkRangeAsResolved(..., resolution_scaled)`).
  - Native-class depth is kept out of host-depth tracking.
  - Host RT path only; 23 files, about 500 lines per backend.
- What we would need beyond it:
  - A **third value** for the scene class (for example S_low = 2 against a global 3 for 4K Quality).
  - A resolve that **upsamples** S_low to S_high into the scaled-resolve buffer.
  - Transfers for every hop between the scene range and its neighbours (the 4x clear rectangles, the
    collector).
- Large, and it collides with the extended-EDRAM edits in the same files. Its benefit: transfers,
  dumps and clears of the scene range shrink too.

**(b) Scene squeeze (the peer's idea from the research note).**
- Keep all render targets at the global scale. Only the draws of the scene bracket use S_low for the
  viewport, scissor and the per-draw scale system constants, so the scene fills the top-left
  S_low/S_high sub-rectangle.
- The upscaler then writes the full rectangle back before the resolve. Code stays in the command
  processor plus the write-back pass.
- Costs:
  - (1) The **depth and stencil** must also be upsampled into the full rectangle before the depth
    resolve and before any later draw that depth- or stencil-tests against the scene. Stencil without
    `SV_StencilRef` on NVIDIA needs the existing 8 bit-pass pattern
    (`render_target_cache.cpp` transfer pipelines; research note section 3e).
  - (2) Pixel shaders in the bracket that use the screen position (param_gen) must see guest pixels,
    so the scale constants change per draw, as in Canary.
  - (3) Any resolve *inside* the bracket would be squeezed; Stage 0b must show there is none.
- The peer measured this route at 3x: FSR 3.1 Quality 8.59 ms against native AA 9.39 ms on an RTX 5080,
  a small gain, "because the shadows, transfers, resolves, texture loads and post stay at output size"
  (research note section 1).

**Recommendation for Stage 2:** (b) squeeze first, because it is far less code and independent of the
EDRAM model work. Go to (a) only if Stage 2 measurements show that the scene range's transfers and
resolves dominate after squeezing.

## 2. Inputs

### 2.1 Depth

- Host depth for D24FS8 is `DXGI_FORMAT_D32_FLOAT_S8X24_UINT` (`render_target_cache.cpp:2681`). At the
  hook it is the live scene depth target: readable through an SRV of the `R32_FLOAT_X8X24_TYPELESS`
  plane.
- At 2x MSAA, read sample 0 (`Texture2DMS`).
- `depth_float24_convert_in_pixel_shader` is false (`flags.cpp:22`). So host depth is the float32
  value, not re-rounded to 20e4: better for reprojection.
- The viewport Z mapping (`draw.cpp:321-370`; `ndc_offset[2]` / `ndc_scale[2]`) must be inverted when
  depth is turned back into NDC z. The pass takes it from the scene draws' viewport info.
- Reversed-Z is possible (`allow_reverse_z` in `GetHostViewportInfo`). Stage 0 logs near/far and the
  projection shape to decide.

### 2.2 Camera matrices (VERIFIED in the generated code unless marked)

A read-only subagent found the following. Spot-checked here: `sub_8217BDE8` (mcla_recomp.2.cpp
46919-46998), `sub_8217C018` (47262-47329), and the end of `sub_822E8780` (mcla_recomp.15.cpp
15626-15682).

| Item | Where | Status |
|---|---|---|
| SetVertexShaderConstantF | `sub_82417678` (27.cpp 18290-18430): r4 start register, r5 data, r6 vec4 count, r7 64-bit dirty mask; shadow at device + (120 + reg) x 16 | verified by the subagent |
| c0-c15 upload | `sub_8217BDE8(vp)`: `sub_82417678(dev, 0, vp+128, 16, 0xF000000000000000)`; then `sub_82417758` with the same arguments when byte `0x8283438C` is set (pixel-shader twin, inferred); skipped while word `0x8283937C` is non-zero (meaning unknown) | **verified here** |
| Regenerate | `sub_8217C018`: +192 = f(+384, +128), +256 = f(+448, +192), +512 = f(+576, +256) through `sub_8215E000`; uploads when vp == `[0x82839704]` | **verified here** (operand order of `sub_8215E000` NOT read) |
| Viewport layout | +0 world raw, +64 camera (camera-to-world), +128 world (w forced), +192 WorldView, +256 WorldViewProj, +320 camera (masked w), +384 view, +448 projection, +512 f(+576, WVP) (+576 probably a screen matrix, inferred), +704/+708 near/far, +752 custom-projection flag | verified by the subagent from the setters `sub_8217C088` (SetWorld), `sub_8217CE80` / `sub_8217CFD0` (SetCamera), `sub_8217CD88` (SetProjection), `sub_8217CDF8` (near/far) |
| Constant registers | c0-c3 World, c4-c7 WorldView, c8-c11 WorldViewProj, c12-c15 camera (gViewInverse): the RAGE layout | follows from the two rows above |
| Current viewport | word `0x82839704` (lis 0x8284, -26876) | **verified here** |
| Previous camera | `sub_822E8780` (once per frame from `0x822D23E8`), object `[0x8287E128]`: at the end copies vp+64 into obj+208 (four `lvx128`/`stvx128`); at entry obj+208 = previous frame's camera; obj+304/+320+128i/+384+128i = up to 24 (camera, world) pairs whose vp+512 go to grPostFX (`sub_8260E5C8`, uploaded by `sub_8260E9A0`) | copy **verified here**; the 24-entry list's meaning inferred |
| Previous projection | not stored by the game | host keeps last frame's +448 |

**Consequences.**
- The camera-only reprojection matrix is `prev(View x Proj) x inverse(cur View x Proj)` (order to be
  confirmed by Stage 0's inverse-error checks). Every input is readable once per frame.
- **Caveat:** the "current" viewport changes per pass (shadow, reflection, 2D). The main-scene viewport
  is the one current while the scene bracket's draws upload c0-c15. Stage 0 (`MCLA_TAA_UPL`,
  `MCLA_TAA_END`) shows which pointer and caller that is.
- Alternative needing no guest read: the SDK sees c0-c15 in the register file at every draw
  (`XE_GPU_REG_SHADER_CONSTANT_000_X`, used by `UpdateBindings` at `command_processor.cpp:9788`). For a
  scene draw, View = inverse(c12-c15) and Proj = inverse(c4-c7) x c8-c11. This is the cross-check of
  the guest read, and the fallback if the guest pointer proves pass-dependent in awkward ways.

### 2.3 Dynamic objects (cars)

Camera-only motion vectors are wrong for anything moving in the world:
- The **player's car** is the worst case: it moves with the camera, so camera reprojection gives it a
  large motion when its true screen motion is about 0. The result is smearing on the most watched
  object.
- Traffic and opponents ghost.

Options, cheapest first:

1. **Reactive / transparency mask from the stencil vehicle id** (peer idea, research note: the game
   writes a vehicle id 1-5 to stencil; NOT verified by us). For pixels with a non-zero id, write MV = 0
   (correct for the chased player car) and a high reactive value: FSR then trusts the current frame and
   history ghosting drops, at the cost of less AA on cars. One extra stencil SRV read in the MV pass.
2. **Rigid per-car reprojection.** For stencil id k, use that car's current and previous world matrices
   (`SetWorld sub_8217C088` per draw gives World in c0-c3; the matching of id to car is open):
   `p_prev = p_world x inv(W_cur,k) x W_prev,k`, then project with the previous VP. The peer did this
   ("vehicle-id stencil and the game's car matrices"). Wheels and suspension remain approximate.
3. **True per-draw motion vectors.** The translator emits a second output (previous clip position) from
   a previous-frame copy of c8-c11 keyed per draw. This needs a stable per-draw identity across frames
   (shader hash + vertex/index addresses + order); heavy, and only if 1-2 are not enough.

What FSR 3.1 covers by itself:
- Disocclusion (depth-based, internal).
- Its reactive and transparency-composition inputs cover particles, alpha-blended glass and the HUD-free
  cases.
- It does **not** fix wrong motion vectors on opaque moving objects; only reactive masking hides them.

**Start with 1, add 2 if owner stills show car ghosting.**

### 2.4 Jitter (host-side, scene draws only)

- `GetHostViewportInfo` (`src/graphics/util/draw.cpp:171`) produces `ndc_scale` / `ndc_offset`.
  `UpdateSystemConstantValues` copies them (`command_processor.cpp:9378-9384`). The DXBC translator
  applies `pos.xyz = pos.xyz*ndc_scale + ndc_offset*pos.w` (`dxbc_translator.cpp:967-979`); SPIR-V does
  the same (`spirv_translator.cpp:2517-2524`).
- Adding `(2*jx/W, -2*jy/H)` to `ndc_offset.xy` is exactly projection jitter. Here W and H are the host
  viewport extent in host pixels, `viewport_info.xy_extent`, and the sign follows FSR's
  `ffxFsrGetJitterOffset` convention.
- Apply it **after** the viewport cache lookup (`command_processor.cpp:6264-6275`) to a copy. The cached
  `previous_viewport_info_` must stay unjittered, and the system-constant dirty check then picks up the
  change.
- The scissor (integer, `:6277-6282`) is unaffected.
- Draw classification:
  - The bracket flag from the host.
  - RT0 format is float scene, with the scene's pitch and sample count.
  - The shadow collector (`li r6,4` caller), reflections, post and HUD are not jittered.
- The guest's own projection has no jitter: Stage 0 logs the jitter slots, which should be 0.
- Jitter sequence: Halton(2,3), with the phase count from FSR's `ffxQuery` (8 x ratio^2 for upscaling,
  8 for native). Window offsets (tile 2) do not interact with jitter: they are integer guest pixels
  added separately (`draw.cpp:327-331`).

### 2.5 Exposure / HDR

- The scene is pre-tone-map float (7e3 in EDRAM, fp16 on the host), so the input is ideal.
- FSR flags: `ENABLE_HIGH_DYNAMIC_RANGE | ENABLE_AUTO_EXPOSURE` (as the SDK already creates the context
  at `d3d12_presenter.cpp:196`), `preExposure = 1`.
- An open question for a run: whether the game's auto-exposure (luminance pass) jumps per frame enough
  to need the game's exposure value as FSR's exposure input.

### 2.6 MSAA interaction and the fences

- FSR wants a 1-sample input. At scene 1x (`guest_msaa_scene_1x`) the input is the render target
  itself. At 2x (1080p target, or extended-EDRAM single tile), resolve to 1 sample first (average) and
  write back to every sample with a full-screen pixel pass.
- **With TAA the scene should run at 1x:** one tile at guest 1280x720 by the game's own rule (l107
  section 1), so draws halve where two tiles were used.
- **Alpha-to-coverage loss at 1x (KI-089).** The game's own 1x path turns render state 15 (probably
  alpha-to-mask, `sub_822E55D0`, on for +384 > 1; l107 section 2) off, leaving a hard alpha test on
  chain-link fences.
  - Jitter alone helps: the alpha test samples a different sub-pixel point each frame, and the
    accumulation converges to fractional coverage.
  - TAA's neighbourhood clamp can still keep sub-pixel features flickering, so this is unproven.
  - Stronger: keep alpha-to-mask ON at 1x. The SDK emulates it in the pixel shader with a 2x2 dither on
    host pixels (`dxbc_translator_om.cpp:1758-1792`; thresholds from `RB_COLORCONTROL` bits 24-31,
    `command_processor.cpp:9452-9455`). At 1 sample that is a dithered alpha test, which TAA averages
    into smooth coverage ("dithered transparency + TAA").
  - Two host levers: (a) a guest hook keeping render state 15 on in the 1x path; (b) rotating the 2x2
    dither offsets per frame with the jitter index (system constant `alpha_to_mask`, scene draws only).
  - Owner A/B on the fence spot of KI-089.

## 3. Algorithm choice

| | FSR 3.1 upscaler (ffx_api) | Own TAAU | DLSS (Streamline / NGX) | XeSS |
|---|---|---|---|---|
| Licence | MIT; already integrated: option `REXGLUE_ENABLE_FIDELITYFX` (`CMakeLists.txt:18`, OFF), fetch of `rexglue/FidelityFX-SDK` at `eee08db` (`cmake/rexglue_fidelityfx.cmake:48-55`), frame generation provider off (`:107`), ffx-api backends DX12 / VK (`:81-99`), delay-loaded `amd_fidelityfx_dx12` / `_vk` (`src/rexglue/CMakeLists.txt:28-36`), `REX_HAS_FIDELITYFX_RUNTIME` (`src/ui/CMakeLists.txt:128-138`) | ours | NVIDIA RTX SDK licence: binary `nvngx_dlss.dll` redistributable with notice, closed source, no modification | Intel XeSS licence, redistributable binary |
| GPUs | all (SM 6.x); Deck RDNA2 natively; vkd3d-proton under Proton | all, incl. SM 5.1 | RTX only; Proton needs dxvk-nvapi (not on the Deck) | DP4a GPUs; weaker on non-Intel |
| Binary | one extra DLL; size **unknown, measure** (several MB of shader permutations expected) | about 10-30 KB of DXBC + SPIR-V | DLL tens of MB | DLL tens of MB |
| Quality | good at Quality / NativeAA; known weakness with thin alpha-tested features, mitigated by reactive masks | adequate at 1.0-1.5x, soft beyond | best (transformer model) | between |
| Integration effort | inputs + one dispatch; context per size; the SDK's presenter code shows the API use | shaders (MV, accumulate, sharpen) + C++; bytecode pipeline for both backends | inputs identical to FSR; SDK integration, licence notice, NVIDIA only | same inputs |
| Risk | DLL packaging (owner, volunteer, Deck); first fetch/build of the FFX tree on the build PC | quality tuning time | licence compliance; per-vendor code path | little benefit over FSR here |

**Recommendation.**
- **First target: FSR 3.1 through the existing ffx_api.** One code path for D3D12 on Windows and
  Proton, Vulkan later. NativeAA gives Stage 1 and the quality modes give Stage 2 with the same
  integration. The licence is compatible with our distribution. The SDK already builds and delay-loads
  it.
- **Fallback: own TAAU**, if the FFX build or packaging proves troublesome, or as the minimal debug path
  to validate motion vectors. It is about 300-500 lines of HLSL+C++: jitter, MV from depth, YCoCg
  variance clamp, Catmull-Rom history, optional RCAS (shaders already present).
- **DLSS later**, behind the same input contract (colour, depth, MV, reactive, jitter, camera), as an
  NVIDIA option: the owner's RTX 5060 would benefit most.
- XeSS: no.

**Build note.**
- `REXGLUE_ENABLE_FIDELITYFX=ON` currently implies the FetchContent of the FFX tree, plus Vulkan SDK
  checks when Vulkan is on (`rexglue_fidelityfx.cmake:7-46`).
- Our staging sets it OFF (`scripts/stage-profile-name-sdk.ps1:119`, research note).
- The presenter-only define `REXGLUE_ENABLE_FFX_PRESENTER_SHADERS` (`src/system/CMakeLists.txt:103-104`)
  gives CAS/FSR1 without the runtime.
- Stage 1 needs the runtime: a one-time fetch into a pinned local mirror (no network at build time), and
  `amd_fidelityfx_dx12.dll` added to the build manifest, the signing list and the volunteer package,
  with the MIT notice.

## 4. Staged plan

Every stage is default off behind a dev-override key, separately testable, and has its own log lines.
Effort is in agent-sessions (one coherent session of an Opus agent, including unit tests, excluding
owner runs).

### Stage 0: instrumentation (zero visual change). Effort: 0.5 session left (code written, section 6)

**0a: host camera probe (written).**
- New files: `src/mcla_taa_probe.h`, `src/mcla_taa_probe.cpp`.
- Init-only cvar `mcla_taa_probe` = period in game frames (0 off).
- Strong overrides `sub_822E8780` (frame clock + camera snapshot), `sub_8217BDE8` (upload census in
  the captured frame), `sub_8217B430` (viewport at EndTiledRendering).
- Lines:
  - `MCLA_TAA_PROBE v=1 kind=config period= window=hook`.
  - `MCLA_TAA_CAM v=1 frame= vp= mb_obj= ok= inv_cv= inv_vc= proj= fov_y= aspect= near= far= nf_ok=
    jit_row= jit_col= prev_ok= cam_move= wvp_row_err= wvp_col_err= cam=.. view=.. proj=.. vp_row=..
    prev=..`
  - `MCLA_TAA_UPL v=1 frame= total= sites= overflow= sK=<vp>:<caller>:<calls>[*]` (the `*` marks the
    viewport captured at the frame hook).
  - `MCLA_TAA_END v=1 frame= i= lr= vp= same_vp= view_diff=`.
- Not wired yet; the primary adds:
  - CMake: one line `src/mcla_taa_probe.cpp` in the host source list next to
    `src/mcla_guest_tiling.cpp` (`CMakeLists.txt:292`).
  - A dev-override key, for example `taa_probe` -> `mcla_taa_probe=600` (Phase::kStartup), in
    `src/mcla_dev_overrides.h` (enum near `:816`, table near `:1212`; key-count tests follow).
  - Optional unit test `mcla_taa_probe_test` for the pure helpers (`CheckInverse`, `ClassifyProjection`,
    `UploadCensus`), modelled on `mcla_traffic_motion_test` (`CMakeLists.txt:119`).
- Cost when on: one 16-float read set every 600 frames; one mutex-protected counter per c0-c15 upload
  during one frame in 600. Off: one static int test per call (`sub_8217BDE8` runs per SetWorld, so per
  object).

**0b: SDK resolve and segment census (specified, not written).** Its files are the command processor
and its header (`include/rex/graphics/**` is being edited elsewhere).
- Cvar `d3d12_taa_probe` (int: dump one frame every N swaps).
- In `IssueCopy` (`command_processor.cpp:6989`), before and after `Resolve`, one line per resolve of the
  dump frame:
  `MCLA_TAA_RES v=1 frame= i= sel= src=c<fmt>m<msaa>p<pitch>b<base> dst=<base> dfmt= w= h= draws_since=`
  (registers + `last_resolve_diag_info()`).
- At the surface-key change (`:6064-6074`), one line per segment of consecutive draws with the same
  key: `MCLA_TAA_SEG v=1 frame= i= key= draws= clip_off= a2m= vs_c0_15=<used bits>`.
- Answers:
  - Is the scene colour resolve unique per frame, and which index is it?
  - Is there any resolve or read of the scene range inside the bracket (needed for Stage 2 squeeze)?
  - Do scene draws read c8-c11 (bitmap)?
  - How many scene draws use alpha-to-mask?
- Effort 0.5 session.

**Owner verification:** a 5-minute free-roam run plus one race with `taa_probe`, F10 once. Expect:
- `inv_cv` or `inv_vc` < 1e-3 (which one tells the multiply order).
- `proj=persp_*` with a plausible `fov_y`.
- `prev_ok=1` with `cam_move` about speed x frame time.
- One `*` site carrying most uploads.
- `MCLA_TAA_END ... same_vp=1 view_diff=0` for the scene caller.

### Stage 1: host jitter + temporal AA at native scale. Effort: 3-4 sessions

Prerequisite: a one-tile scene. `guest_msaa_scene_1x` at guest 1280x720 (720p, 1440p and 4K targets),
or the 1080p target (one 2x tile already).

**SDK (FidelityFX runtime on).**
1. **Jitter.** `D3D12CommandProcessor::IssueDraw` after `:6275`: if the TAA arm is on and the draw is a
   scene draw (bracket flag from the host export + RT0 float + scene pitch/msaa), offset a copy of
   `viewport_info.ndc_offset[0..1]` by the frame's jitter. New per-frame state lives in the command
   processor header (`include/rex/graphics/d3d12/command_processor.h`, once the EDRAM work has merged).
2. **Scene hook.** `D3D12RenderTargetCache::Resolve` after the deferred-claim completion, before the
   copy (`render_target_cache.cpp:2067-2080`):
   - When the source is the scene colour (the 1.2 checks + bracket flag), call a new
     `TemporalSceneHook::Apply(command_list, color_rt, depth_rt, rect_scaled)`. A new file
     `src/graphics/d3d12/temporal_scene.cpp` owns the FFX context, the MV pass and the write-back.
   - The render-target cache needs one new accessor returning the host `RenderTarget` resources owning
     the resolve source rectangle. `GetResolveCopyRectanglesToDump` already finds them (Canary uses it in
     `IsResolveSourceNativeOnly`).
3. **MV pass** (own compute shader, about 80 lines HLSL; DXBC + SPIR-V bytecode headers like the
   existing `resolve_*_cs.h`): depth -> NDC -> world via inverse(current VP) -> previous VP -> pixel
   delta. Stencil vehicle id -> MV 0 + reactive 0.9 (option 2.3-1).
4. **Dispatch** `ffxDispatchDescUpscale` with:
   - colour = scene RT (SRV), depth = depth plane, MV, reactive, exposure null + auto exposure.
   - `jitterOffset`, `renderSize = upscaleSize` (NativeAA), `cameraNear/Far/FovAngleVertical` from
     Stage 0's matrices, `frameTimeDelta` from the host frame interval.
   - `reset` on camera cuts (`cam_move` above a threshold, or a projection change), on the bracket
     missing for a frame, and on resize.
   - Then a `CopyTextureRegion` of the output into the RT rectangle (2x: a full-screen pixel pass writing
   all samples).
5. **Camera feed from host to SDK:** a new export `rex_temporal_camera(const float* view16, const
   float* proj16, const float* prev_view16, int valid)`, called by the host's frame hook (Stage 0's
   `sub_822E8780` override grows into this), following the `rex_play_*` pattern.

**Host.**
- Key `taa_native` = `guest_msaa_scene_1x` + SDK `d3d12_temporal_aa=nativeaa`.
- Optional `taa_a2m_keep` (render state 15 kept on at 1x; guest hook on `sub_822E55D0`, to be read).
- Key `taa_mv_debug` (MV visualised on screen) for the owner.

**Lines.**
- `MCLA_TAA v=1 kind=config algo=fsr31 mode=nativeaa provider=<ffx version> render=WxH out=WxH`.
- Per minute: `MCLA_TAA v=1 kind=minute frames= applied= skipped_no_bracket= resets= cam_cuts=
  gpu_ms=<category>`.
- A new `MCLA_GPU_CAT` category `temporal`.

**Expected.**
- Cost: FSR 3.1 NativeAA at 4K output on the RTX 5060 Laptop is about 1.5-2.5 ms (estimate). At 1440p
  about 0.8-1.2 ms. On the Deck at 720p about 1.5-2 ms (estimate).
- Gain: comes from the 1x one-tile scene (Deck measured: draws -29 %, CP 55.5 -> 41.9 ms; PC 1440p/4K
  targets: draws roughly halved where CP-bound), not from the AA.

**Risks.**
- Ghosting on cars (2.3).
- Fence shimmer (2.6).
- Wrong reset logic at cut-scenes and menus (bracket absent -> skip + reset).
- First-use pipeline compiles of the 1x scene (KI-089 run: 1-3 s freezes) are unchanged.

**Owner verification.**
- Same route A/B: pc/default (2x, two tiles) against `taa_native` against `scene-1x` without TAA.
- Stills: fences at the KI-089 spot, car edges, traffic passing, a camera cut.
- Numbers: MCLA_PERF_SPLIT fps and draws.

### Stage 2: scene at a lower scale + upscale. Effort: 4-6 sessions (squeeze); 8-12 more for per-RT classes

- **Squeeze:**
  - Scene draws use S_low for the viewport, scissor and the system-constant scale fields
    (`command_processor.cpp:6243-6282`, `:9214-9215`, `:9405-9410`, `:9459`, `:9549`). Two
    `draw_resolution_scale_*` locals become per-draw values, as Canary's `GetDrawScaleX/Y`.
  - The hook upscales colour (FSR Quality/Balanced) and point-upsamples depth and stencil into the full
    rectangle before both scene resolves (the depth resolve comes first in EndTiledRendering, l107
    section 1, so the hook moves to the first scene resolve).
- **Gate:** Stage 0b shows no resolve or screen-space read of the scene range inside the bracket, and
  the per-frame list of draws after EndTiledRendering that test against the scene depth/stencil.
- **Keys:** `taa_quality` (S_low = 2 at 4K = 1440p internal, ratio 1.5), `taa_performance` (ratio 2;
  only for integer combinations: 4K global 3 -> internal 1.5 is fractional, so the squeeze uses the
  fraction S_low/S_high of the RT, not an integer scale).
  - Fractional squeeze is fine for viewports, since the host viewport is float, but the scissor and
    param_gen need guest-pixel rounding rules. **Open.**
- **Expected:** the scene's pixel work at 4K x (1/2.25); everything else unchanged. The peer measured a
  small gain at 3x on a 5080 (8.59 against 9.39 ms). We need a 4K `MCLA_GPU_CAT` split first
  (Stage 0c below) to know the scene-draw share at 4K.

### Stage 3: defaults, presets, launcher exposure. Effort: 1-2 sessions

- Presets: Off / TAA (native) / Quality / Balanced; per-target defaults decided from owner runs.
- Deck: `taa_native` + scene 1x as the candidate default if Stage 1 shows acceptable fences.
- Launcher setting (in `mcla_launcher_*`, after the parallel launcher work lands).
- Volunteer package: FFX DLL + MIT notice.
- DLSS as an NVIDIA option behind the same contract: +2-3 sessions, licence notice, NVIDIA only.

### Stage 0c (measurement, no code): a 4K `pc/gpu-cat-race` run on current defaults

GPU categories exist only for the 1080p target (l116: scene 5.9-6.2 of 12.9 ms). Without the 4K split,
Stage 2's gain cannot be estimated. Owner time only.

## 5. Interplay with existing and parallel levers

| Lever | Interaction |
|---|---|
| Transfer elision, draw-extent bound, resolve-only deferred claims (l111-l115, Windows default) | The hook must run after deferred claims complete inside `Resolve` (1.2). The write-back changes content, not ownership, so elision and claims stay valid. The extent bound covers rectangle draws; the squeeze (Stage 2) does not shrink transfers of the full RT. |
| RT Update memo / `rt_memo2` | Binding memo, not content: unaffected. The write-back must leave the cache's bound-RT state untouched (an external pass on the deferred list, followed by the usual `SetExternalPipeline` invalidation pattern as in the FXAA path `command_processor.cpp:3571`). |
| Forced HiDef 960x540 (1080p target) | Scene already 2x in one tile: Stage 1 can run there without `scene_1x` (with a 2x -> 1 resolve), a useful first owner test since it is today's default path. |
| KI-084 minimap | The minimap is not in the scene bracket; not jittered. The resolve-only claims stay in force before the hook. |
| Strict frame lead / Reflex / Anti-Lag 2 | The upscaler adds GPU time at the end of the scene; markers unchanged. `frameTimeDelta` from the host interval. |
| `swap_post_effect` FXAA, `present_effect` FSR1/CAS | FXAA off with TAA (double AA). RCAS/CAS after TAA is fine (FSR has its own sharpening; set one). FSR1 present upscaling stays the cheap option for 720p on 4K. |
| `guest_msaa_scene_1x` | Stage 1's base. The 1x pipelines compile on first use (KI-089 run freezes); the shader seed should include them. |
| Extended EDRAM / one-tile 2x (parallel) | Makes Stage 1 possible at 2x: the choice between TAA on 1x and MSAA 2x becomes quality against GPU cost (draw count equal). The scene hook and the Canary scale classes touch the same render-target files: sequence Stage 1's `Resolve` hook and Stage 2(a) after that merge. |
| Predicated-tiling honest extents | Not needed when the scene is one tile. |
| KI-083 seam (fill at tile boundary) | Gone with one tile. |

## 6. Stage 0 code written (not compiled)

- `src/mcla_taa_probe.h` (new): constants with generated-code citations; `Mat4`, `Mul` (row-vector),
  `CheckInverse`, `ClassifyProjection`, `FovY`, `Aspect`, `ReadJitterSlots`, `TranslationDelta`,
  `MatText`, `UploadCensus`.
- `src/mcla_taa_probe.cpp` (new): cvar `mcla_taa_probe`; overrides `sub_822E8780`, `sub_8217BDE8`,
  `sub_8217B430`, each calling `__imp__` (the original) unconditionally; reads only through
  `mcla::guest::HookReader`.
- **Before compiling, check:**
  - No other file overrides these three functions. None did at the time of writing: grep `REX_EXTERN(` in
    `src/`, and note that the parallel single-tile work may add a `sub_8217B430` override, in which case
    merge the EndTiledRendering logging into it.
  - `REXCVAR_DEFINE_INT32(...).range(...)` is accepted for host cvars (used in
    `src/mcla_app.cpp:929-932`).
  - `__imp__sub_822E8780` / `__imp__sub_8217BDE8` / `__imp__sub_8217B430` exist (the generated
    `DECLARE_REX_FUNC` entries are at `generated/default/mcla_init.h:1683, 1689, 8516`; the
    `__imp__` pattern is the one `src/mcla_guest_tiling.cpp` uses).
  - Add the CMake line and the key (section 4, Stage 0a).

## 7. Open questions only a run can answer

1. Multiply order and handedness (`inv_cv` against `inv_vc`, `wvp_row_err` against `wvp_col_err`), and
   whether the projection is reversed-Z.
2. Which viewport pointer and caller are the main scene. Whether the "current" viewport at
   EndTiledRendering is the scene's (`same_vp`).
3. Whether obj+208 is updated every frame in all states (motion blur off in menus, cut-scenes, replays).
4. Whether any resolve or screen-space read of the scene range happens inside the bracket (0b; gates
   Stage 2).
5. Whether the stencil vehicle id exists in our frames and covers traffic, or only racers (peer fact,
   not verified).
6. Fence quality at 1x with jitter + TAA, with and without alpha-to-mask kept on (KI-089).
7. The 4K GPU category split (Stage 0c), and FSR 3.1 cost on the RTX 5060 Laptop and the Deck.
8. FFX DLL size and whether vkd3d-proton on the Deck runs the FSR 3.1 DX12 path without issues.

## 8. Licence notes

- **Xenia Canary** (BSD-3): commit `74db632ab` was read (patch hunks in the job scratch folder). A port
  of the per-RT scale class would carry the Canary copyright notice and BSD-3 text like our earlier
  `aed81ca9` port.
- **AMD FidelityFX SDK** (MIT): already fetched by the SDK's optional CMake. Shipping
  `amd_fidelityfx_*.dll` requires the MIT notice in the package's third-party notices (as with NVAPI /
  Anti-Lag 2 in the l117v guide).
- **DLSS**: NVIDIA RTX SDK licence (redistribution of the runtime DLL with notice; no modification;
  NVIDIA hardware only). Review before Stage 3.
- **Peer projects** (RenanQueiroz, holdmysocks: GPL-3.0; LARecomp: no licence or GPL per the 2026-12-12
  note): only facts and ideas from our research note are used (vehicle-id stencil, scene squeeze, FSR
  3.1 timings). No code was opened.
- The guest addresses in sections 2.2 and 6 come from our own generated code.
