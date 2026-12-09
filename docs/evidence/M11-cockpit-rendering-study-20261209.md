# M11: cockpit rendering study (KI-093, KI-096, KI-094, KI-091), 2026-12-09

Status: read-only analysis draft. Nothing was built, run, edited in the repository or committed.
Spark not used: the frame measurements were deterministic scripts, and the web research and code
reading had no bounded packet that would be cheaper to check than to do directly. One Claude
research subagent did the web search. It is not Spark.
Licence: the GPL-3.0 and unlicensed projects below supplied facts and ideas only. No code was
copied from them.

Inputs:
- `private/owner-l121-20261209/clip2-20261209-161049.mp4` (1200x674, 928 frames, about 60 fps, 15.5 s).
- `clip-20261209.mp4`, reused from the earlier study `docs/evidence/M11-cockpit-view-session-20261209.md`.
- Sessions newly copied with robocopy, excluding save-private, before-user, after-user,
  save-files-private.json, *.dmp and runtime-journal-private.log:
  - 710df5ed: l121 defaults, the clip2 session, 4 F10 packages.
  - 55904ab0: pc/gpu-old.
  - 61c13404: pc/levers-off.
- Session 90066b10, copied earlier.
- SDK: `private/l121-sdk-wt` (b7cc959).

Scratch files are in `%LocalAppData%\Temp\claude\C--BDU-MCLA-Recomp\cockpit2-20261209-work\`.

## 1. Reference: how the original looks

| Question | Status | Source |
|---|---|---|
| Cockpit view on console at launch | ESTABLISHED (2008 previews) | Kikizo hands-on https://games.kikizo.com/features/midnight-club-los-angeles-hands-on-p2.asp ("The new cockpit view is ... customisable"; "you can add neon, change the steering wheel ... the colour of the stitching"); Kotaku https://kotaku.com/5028050/midnight-club-los-angeles-hands+on |
| Interior neon is a per-car customisation | ESTABLISHED (Kikizo, above). Colour choices and what the neon lights are UNKNOWN | as above |
| Cabin darkness, gauge glow, roof-console colour on console | UNKNOWN. No review, wiki or forum describes them. Reddit, the Fandom glitch page, TCRF and the RPCS3 wiki could not be read | none |
| Rear-view mirror live on console, and its sharpness | UNKNOWN | none |
| Title ID | ESTABLISHED: **545407F8**, not 545408B3 | https://github.com/xenia-project/game-compatibility/issues/426 ; https://github.com/xenia-canary/game-compatibility/issues/145 |
| Known Xenia issues | ESTABLISHED. #426: rainbow artefacts in car reflections; sun flare visible through geometry; AMD flashing (MSAA); puddle reflections flicker above 1x scale; missing vinyls; white box trucks missing their lower body sides; white flickering boxes on D3D12. #145: corruption above 720p, map flicker at 2x, lens flares not occluded (`occlusion_query`), grainy or semi-transparent objects. **None mentions the cockpit, the interior, the mirror or night lighting** | as above |
| LARecomp (mzzvxm, ReXGlue-based, no licence) | No cockpit, interior, mirror or lighting issue in its 13 issues. #32 was called a "vanilla game bug" because it "occurs on Xenia too": precedent for using Xenia as a stand-in reference | https://github.com/mzzvxm/LARecomp |
| rusty-mcla (holdmysocks, GPL-3.0, a Rust reimplementation, not a recomp) | **#43: "Car ceiling disappearing in cockpit view".** Their cockpit near plane was 0.3 m against "the original's 0.2 m", and an in-car depth offset cut geometry within about 0.28 m of the eye; after the fix "the roof liner and pillar are drawn whole again". #36: AI interior model. #14: NaN white glow on AMD. No mirror issue | https://github.com/holdmysocks/rusty-mcla (issues #43, #36, #14) |

Conclusion: no reference for the original cockpit look exists in the sources we could read. The
cheapest real references are:
- an owner check in the garage of the car's interior-neon setting (see A);
- Xenia Canary 545407F8 at the same spot, which tests "original or shared Xenia heritage", not the console;
- a console capture.

## 2. Frames

Crops are in the scratch folder:
- `sheet_clip2_2fps.jpg`: clip2 contact sheet, 2 fps.
- `full_c2_t5.5/7/8.5/10/12/13/15.png`: full 1200x674 frames.
- `strip_arch_3fps.jpg`: arch region at 3 fps.
- `crop_arch_notch_f612-613-739-740-900.png`: frame-indexed zoom, brightened.
- `crop_f10-3_arch_notch_x2.png`, `crop_f10-3_console_x2.png`, `crop_f10-3_mirror.png`: lossless
  1920x1080 F10 frame of package live-20261209T141047Z-34972-3.
- `f10_710_1..4.jpg` and `f10_710_sheet.jpg`: the four F10 frames of 710df5ed. Packages 1 and 2
  are loading black; 3 and 4 are cockpit, camera right, with the gap visible.
- Measurement files: `notch.txt` (per-frame metrics), `profile.txt` (gap edge profiles),
  `gpu_surf_lines.txt`.

Clip2 content: the car (red, RX-7-like interior) is parked at the same spot from about 5 s onwards.
The owner turns the camera right (about 7-9 s) and back slightly, then holds it still (12.5-15.5 s).

**Cabin lighting.** The cabin is uniformly near-black in daylight. Mean RGB at t=10 s:
- headliner 4, 9, 8;
- dashboard 11, 12, 15;
- console flat area about 79, 115, 100 (40, 73, 78 averaged over the lamp swirls).

The headliner is not neutral black. Its hue matches the console (G/R about 2.3 against 1.5-1.8): a
faint teal tint on all roof surfaces. One warm, soft orange glow (about 74, 42, 15) sits on the
headliner above the passenger side. Its source is unknown: a sun or street-light term, or a dome
light. The gauges and hands are lit normally (clip1 and clip2).

Reading: the console is the only bright interior part, and the roof around it carries a faint tint
of the same hue. That fits a coloured light fixture (self-lit, neon-coloured) that also adds a weak
tint to its surroundings. It fits less well a random texture fault on one part. Whether the rest of
the cabin should be brighter cannot be told from our frames.

**Triangular gap (KI-096), measured per frame** (`notch.txt`, a box inside the gap at 1095-1135 x
298-314):
- It appears abruptly at a camera-yaw threshold:
  - frames 612-615 (t about 10.2 s), while the camera swings back left;
  - then from frame 740 (t = 12.33 s) to the end (frame 927), with the camera still.
- It is absent at frame 616, with the camera only about 7 px further right (console centroid 302
  against 309).
- The threshold also depends on pitch: at frame 612 the centroid was 330 with no full gap, yet at
  frame 780 it was 343 with the gap.
- It is repeatable at the same yaw (twice) and constant while the camera is still: a geometric,
  view-dependent effect, not stale data and not flicker.
- It reaches full size within 1-3 frames. Frame 612 shows a smaller, flatter intermediate shape,
  so it is not purely an all-or-nothing primitive drop. A clip line sweeping fast across a triangle
  that has a vertex near the eye (w near 0) also fits.
- Shape in frame 900 and in F10 #3: a gap of about 140x30 px (at 1200 wide) through which the
  brown wall behind the car is seen. It is bounded by three straight, non-axis-aligned edges:
  - a rising left edge, slope about -0.6;
  - a nearly flat top, about -0.1;
  - a falling right edge, about +1.1.
- The gap ends about 35 px from the right screen edge.
- No edge is horizontal, vertical or at a screen border, so it is not a scissor or extent
  rectangle and not a guard-band border. The edges look like mesh edges and/or a projected clip
  line.

Whether the gap is present with pc/gpu-old (55904ab0) or pc/levers-off (61c13404) **was not
recorded**. Those runs were judged only on the console colour.

**Mirror.**
- In clip1 the mirror is a live, very blurred image: about 25-40 resolvable texels across, smooth
  and not blocky.
- In clip2 and F10 #3 it is near black (mean RGB 6, 4, 4). The scene behind the parked car is dark,
  and the mirror tilts with the camera; this proves nothing either way.

## 3. Mechanism candidates

### A. KI-093: mint roof console, cabin near black (M11 levers already excluded)

1. **About 45 %: the original look.** The console is a self-lit light fixture drawn with the car's
   interior-neon colour.
   - Interior neon is a console customisation (Kikizo).
   - The owner says the console has the same colour as "the light at the bottom of the cabin",
     where under-dash neon sits.
   - The headliner carries a weak tint of the same hue.
   - The look is constant, unaffected by scene lighting.
   - Test: change or disable the interior neon in the garage. If the console follows, it is by
     design.
2. **About 20 %: the rest of the cabin is too dark on our side.** An interior light or ambient
   term may be missing, so the console would be correct and the cabin wrong.
   - Candidate sources: a render-target-derived lighting input. Resolves of single-channel `k_8`
     targets at 256x256 and 128x128 from EDRAM base 224 dominate the sampled resolve list (1146 and
     897 sampled lines), plausibly shadow or light maps. Another candidate is a texture-fetch
     fallback.
   - Fallback check: the SDK null SRV returns (0, 0, 0, 0) (`d3d12/command_processor.cpp:2100-2105`).
     A failed texture therefore gives black, never mint. **No mint or teal default colour exists in
     the SDK** (grep). If something is missing, it is a lighting input, not the console texture.
3. **About 15 %: a texture decode, swizzle or sign error** on the console material, for example the
   lamp or lens texture read with the wrong channel order. The look would be constant. It cannot be
   told apart from 1 without a reference.
4. **About 10 %: a shader-translation approximation** in the interior material: unsupported
   fetch-mode results, the exp-adjust or gamma path, or an alpha-to-coverage or blend difference
   that turns a dim tinted glass into an opaque one.
5. **About 10 %: original game, but driven by the ToD state** (night-only interior lights enabled
   in daylight).
   - The `pc/dawn` arm (`tod_start_0530`, `tod_rate_x10`) tells constant-emissive from ToD-driven
     at no build cost.

### B. KI-096: view-dependent gap in the roof arch

The gap sits in the roof liner nearest the eye, as in rusty-mcla #43, where the original near plane
is 0.2 m and an in-car depth offset clipped the liner.

1. **About 35 %: our near or depth clipping differs from Xenos for the cockpit draws.**
   - For clip-enabled draws, D3D12 clips Z against the host viewport. The guest ZSCALE/ZOFFSET
     range is saturated to [0, 1] (`util/draw.cpp:488-503`, with the upstream comment "This
     clamping is not very correct ... trying to fix this will result in ... incorrect clipping").
   - Further adjustments: the reverse-range swap (`:498-502`), float24 bound rounding (`:506-518`)
     and `full_float24_in_0_to_1` halving (`:519-524`).
   - Host depth clip is on whenever `clip_disable` is 0 (`d3d12/pipeline_cache.cpp:1560`).
   - If the cockpit pass uses a compressed or offset depth range (a first-person "depth partition"),
     part of a near-eye triangle can be clipped on the host but not on the console.
   - A vertex near w = 0 explains the fast sweep and the frame-612 intermediate shape.
2. **About 30 %: the original game.** Our recomp runs the game's own camera and culling code, so a
   mesh-chunk cull or a near-plane cut would also happen on the console. rusty-mcla #43 shows that
   this geometry sits right at the near plane, so a small numeric difference matters. A Xenia Canary
   or console reference decides.
3. **About 15 %: a host whole-primitive rejection:**
   - vertex kill: NaN position for `VTX_KILL_OR`, or a cull distance for AND
     (`pipeline/shader/dxbc_translator.cpp:981-1009`, `d3d12/pipeline_cache.cpp:915-916`);
   - user clip planes in cull-only mode (`pipeline_cache.cpp:910-913`, `dxbc_translator.cpp:952-965`);
   - Inf or NaN from the W reciprocal when `PA_CL_VTE_CNTL.vtx_w0_fmt` = 0 and W is near 0
     (`dxbc_translator.cpp:924-930`).
4. **About 10 %: our per-draw levers.**
   - The register-write skip (`cp_reg_write_skip_unchanged`) could leave a stale `PA_CL_*` or
     `PA_CL_VPORT_Z*` register.
   - The texture and RT memos cannot cut geometry.
   - The transfer elision and the draw-extent bound act only on rectangle-list draws
     (`d3d12/command_processor.cpp:5841-5842`, `:5904-5906`), so they cannot cut a mesh triangle.
   - HiDef forcing does not change the aspect (960x540 is 16:9).
   - Test: pc/levers-off and pc/gpu-old at the same parking spot and yaw.
5. **About 5 %: stale vertex or index data** (the KI-088 family). This is a poor fit, because the
   gap is repeatable at the same yaw and stable while the camera is still.
6. **About 5 %: other** (HiDef LOD or camera-factor readers of the SD flag, `sub_822D5A30` and
   `sub_8230F3A0`; with forced HiDef they take the HD path the console's 720p mode also takes).

### C. KI-094: blurred mirror

Facts from the logs:
- **Draw resolution scale.** The scale is 2x2 for all host targets and resolves (`MCLA_LIVERY_DIAG2 ... scale=2x2`), so the mirror source is already scaled like every other target.
- **Render targets.**
  - Session 710df5ed, F10 #3 (1305 cockpit frames, `MCLA_GPU_SURF last_frame_keys`): 22 keys per frame (pitch, MSAA, EDRAM colour base, depth base). The small 3D-capable ones:
    - `p240m4c168d168`: 240 px pitch, 4x MSAA, own depth, the only small target with depth, so a 3D scene pass;
    - `p240m4c168d0`;
    - `p160m4c224` and `p280m4c224`;
    - `p160m4c128`;
    - `p80m4c0` and `p80m4c8`;
    - `p320m2c128`;
    - `p160m1c977` (race and livery).
  - Per-key draw counts are logged only for the top 6 keys, so the mirror target cannot be named from this line.
- **Resolves** (sampled at 2 lines/s across 4 sessions plus the F10 tails), by count:
  - 256x256 and 128x128 `k_8` from base 224;
  - 128x128 `k_8_8_8_8` from base 224 (144);
  - 128x128 `k_1_5_5_5` from base 288;
  - a 16-bit-float chain 512x256 -> 256x128 -> 128x64 -> 64x32 from base 416 (a blur or bloom pyramid);
  - 480x272 and 240x136 downsamples of the scene;
  - 224x224 `k_8_8_8_8` from base 168, which matches the `p240m4c168d168` target: twice, race or menu.
- **Scissor.** The 128x64-scissor colour-only draws (`clip.znear.m4s2x2.wc--`, twice per frame) match the 128x64 level of the base-416 pyramid, not necessarily the mirror.
- **Guest reflection target.** The guest has a reflection or cubemap render target updated in parts each frame: `sub_8230DDD0` in TU16 (`generated/default/mcla_recomp.16.cpp:45067`). Its face mask is `1 << (frame & 3)`, or `(1 << (frame & 1)) * 5` when renderer byte +435 is 0 (lines 45119-45140).

Ranked:
1. **About 50 %: the original design.** The mirror shows a deliberately tiny or blurred image,
   either its own small target (a candidate is the 224x224 base-168 target with depth, or the
   128x64 blur level) or a heavily downsampled level.
2. **About 25 %: the mirror samples the car's dynamic environment cube** (128x128 `k_8_8_8_8`
   faces from base 224, round-robin in `sub_8230DDD0`). A 90-degree face over a mirror spanning
   about 30-40 degrees gives about 40-55 texels across, close to what we see.
3. **About 15 %: host sampling.** A low mip or a LOD bias is sampled (a minification path), or the
   2x scale is not applied to that resolve destination.
4. **About 10 %: the 960x540 HiDef mode** makes the game size the mirror or reflection target
   smaller than at 1280x720.

Improvement options:
- **(i) Resolution scale.** Already 2x. Raising it (3x) would sharpen a tiny source only
  proportionally, at whole-frame cost. Not worth it.
- **(ii) Guest-side target override** (like the `sub_8217A470` override). Feasible only once the
  creator is identified. A 256x256 or 512x256 target at 4x MSAA, 32 bpp, is 1-2 MB of EDRAM
  (205-410 of 2048 tiles) and fits if the pass does not overlap live tiles.
  - Risks:
    - shader constants that assume the face or target size (texel offsets, blur kernels);
    - the resolve-destination allocation in guest memory;
    - EDRAM base collisions with the base-224 and base-416 chains;
    - GPU cost; for a cube, 2-4x more pixels per face.
  - Honest estimate: 2-4 days after identification, moderate risk. Not feasible before a
    one-frame census names the chain.
- **(iii) Sharper filter or LOD.** If the source is sampled at LOD 0 and magnified, mip bias does
  nothing; only a bicubic or sharpening sampler would help, which is cosmetic. If the game samples
  a low mip of a larger target, a per-texture LOD clamp (min LOD 0) would recover real detail
  cheaply. The census decides between these.

Smallest experiment: the F10 one-frame census below (resolve chain plus which draw samples which
resolve address, with sampler state). It needs no visual A/B. An optional cheap A/B on the
existing pc/scene-1x arm (guest MSAA 1x) changes only MSAA, so it does not answer this.

### D. KI-091: needles and digits vanish (volunteer)

- KI-091 is transient (2-3 frames, combinations of small dynamic quads). KI-093 is constant.
  These symptom shapes do not match, so the "same self-lit class" is about 15 %.
- KI-088 stale vertex data (fix on in l121; no events in 26 s) stays the lead, at about 40-45 %.
- The decisive test is still pc/default against pc/vb-old in stock mode, in cockpit view.

## 4. Diagnostics for the next owner build (design only)

Existing tooling (l121):
- `MCLA_GPU_SURF` (RT keys per frame, top-6 draw counts) and `MCLA_XFER_REFUSE` (rectangle-list
  signatures and scissors) are on by default.
- `MCLA_LIVERY_DIAG2` resolve2 lines give resolve sizes, formats and bases, sampled at 2 per
  second.
- Arms that help without code:
  - pc/gpu-old and pc/levers-off: re-run for KI-096 at the same yaw;
  - pc/vb-old: KI-091;
  - pc/dawn: KI-093 colour against time of day;
  - pc/hidef.
- pc/gpu-cat, pc/xfer-census and pc/refuse-audit add per-category timing only and are heavy
  (free roam only, never races: KI-085). They name no draws.
- SDK frame trace: `CommandProcessor::RequestFrameTrace` (`graphics/command_processor.cpp:264-273`,
  `trace_writer.cpp`, cvar `trace_gpu_prefix`) exists, but nothing in `src/` calls it, and no trace
  viewer or dump target is built. A Xenia-style frame trace with memory is typically tens to
  hundreds of MB per frame (estimate, not measured), and we have no replay tool.
- With PIX attached, `D3D12CommandProcessor::RequestFrameTrace` takes a PIX capture instead
  (`d3d12/command_processor.cpp:677-682`). This is a developer path, not an owner path.

Proposed minimal probe: `mcla_cockpit_draw_census` (one arm, off by default). At F10, record the
next guest frame, every draw, to a separate file `draws-<seq>.tsv`:
- Per draw:
  - draw index, RT key, VS and PS ucode hashes, primitive type, vertex or index count, indexed flag;
  - `PA_CL_CLIP_CNTL` (clip_disable, ucp_ena, cull_only, vtx_kill_or, dx_clip_space_def) and
    `PA_CL_VTE_CNTL`;
  - `PA_CL_VPORT_X/Y/Z` scale and offset, and the host z_min/z_max after saturation (flag when the
    saturation clipped);
  - `PA_SU_SC_MODE_CNTL` (cull face, polygon-offset enables), `PA_SU_POLY_OFFSET`;
  - `RB_DEPTHCONTROL`, `RB_COLORCONTROL` (alpha test, A2C), blend control;
  - the shader flags "writes vertex kill / point size", "kills pixels";
  - texture fetch constants per bound slot: format, dimensions, base address, swizzle, signs,
    mag/min/mip filter, LOD bias, min/max LOD;
  - vertex fetch formats.
- Every resolve of that frame: source base, size, format and destination address. The tool marks
  every later draw whose fetch address falls inside a resolve destination, which names the mirror
  chain and the sampler that magnifies it.
- Size: about 2-4 k draws at about 300-500 B each, 1-2 MB of text, written once on the CP thread
  (a few ms hitch at F10 only). Free roam and parked only.
- Companion lever for identification without guessing: `debug_tint_ps_hash=<hash list>` draws
  matching pixel shaders in flat magenta. The owner confirms which hash is the console, the arch
  and the mirror quad in one session.
- For KI-096 specifically, a second lever, `debug_z_saturate_off` (no Z-range saturation and depth
  clip off for the tinted draw), would A/B mechanism 1 directly.

## 5. Open questions for the owner

1. Does the car have interior neon, and in which colour? Does the console's colour change if the
   neon colour is changed or turned off in the garage?
2. KI-096: at the clip2 parking spot, with the camera turned right, is the gap there with
   pc/gpu-old and with pc/levers-off? Is it there in other cars?
3. Did you ever see the cockpit on a real Xbox 360 or PS3 (night cabin, mirror)? If Xenia Canary is
   acceptable as a stand-in, a 1-minute cockpit capture at the same spot would settle "original or
   ours" for A, B and C.
4. Mirror: is the "low-res garbage" the same blur in daylight on an open street (clip1), or was
   something else meant?
