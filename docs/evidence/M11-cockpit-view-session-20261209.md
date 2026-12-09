# M11: owner cockpit-view session on l121 (2026-12-09)

Status: analysis draft (read-only; nothing built, run or committed). Evidence copies:
`private/owner-l121-20261209/` (session 90066b10 logs, diagnostics incl. two F10 packages,
`clip-20261209.mp4` = copy of the owner clip; comparison logs of the 2026-12-07 default session
5bbfc9b8 in `compare-20261207/`). Scratch work, crops and scripts:
`%LocalAppData%\Temp\claude\C--BDU-MCLA-Recomp\cockpit-20261209-work\`.

## Identity

- Build l121 owner (re-signed 2026-12-07), manifest DDC0429B..., SDK b7cc959, arm pc/default
  (dev overrides = the 12 default values; KI-088 validate on, shm-hot off), mode Unlocked,
  RTX 5060 Laptop, window 3840x2160 fullscreen, **render target 1920x1080, guest mode 960x540,
  scale 2**, `MCLA_VIDEOMODE width=960 height=540 hidef=1 forced_hidef=1`, gameplay
  `MCLA_GTILE tiles=1 msaa=2 sd=0` (pause/menu screens switch to `tiles=2 msaa=4 sd=1`).
- m10 defaults line: `d3d12_fetch_identity_v2=true d3d12_rt_update_memo=true
  cp_reg_write_skip_unchanged=true d3d12_transfer_elide_full_overwrite=true
  d3d12_draw_extent_from_rect=true` (deferred claims mode 1 = resolve-only).
- Session 11:22:51Z-11:33:00Z (~10 min). Timeline from the log (local time): free roam
  13:24:38-13:27:30; race 1 start 13:27:35; **F10 #1 13:28:35** (60 s into race 1);
  race 2 start 13:30:33; **F10 #2 13:31:27** (54 s into race 2); free roam to the end.
- Camera: F10 #1 frame is the **BUMPER camera** (race, 00:50.68, 134 mph), not cockpit;
  F10 #2 frame is cockpit (race, 00:42.57). The owner's "whole run in cockpit" is therefore
  not exact. Both F10 frames show an intact minimap (as with KI-084/KI-090, F10 came after
  the blink).
- Clip: 26.39 s, HEVC 3840x2160, **variable frame rate** (1468 frames, 230 gaps > 20 ms, the
  first 1.4 s has only 3 frames), re-encoded by Lavf (trimmed); file time 11:34:19Z, i.e. after
  the session ended, so it is a saved replay of the session's last ~30 s (free roam, cockpit,
  no race timer). Game ran ~57 fps (3,400 frames/min), so the capture holds nearly every game
  frame. Clip time cannot be mapped to log time better than "the last minute".

## Video (frame by frame where needed)

Method: 1468 decoded frames (passthrough timestamps), per-frame mean-absolute-difference
transient detector (1-, 2-, 3- and 4-frame windows) on the minimap disc, the dashboard cluster
and the tach pod; a red-needle pixel counter on the cluster; visual check of every candidate
(sheets `minimap_candidates.jpg`, `gauges_candidates.jpg`, `gauges_events2.jpg`,
`dips_a.jpg`, `dips_b.jpg`).

(a) Minimap: **no blink in the clip.** No near-white pixel (>225 in R, G and B) in the disc
in any of the 1468 frames; no missing disc. The only large transient (frames 1018-1020,
t=18.77-18.81 s, 3 frames) is a camera transition (the owner used look-back: the whole frame
darkens and the rear view appears, then it returns with motion blur); the minimap darkens
together with the whole screen: game behaviour, not a defect (crop6).

(b) Gauge needles / digits (KI-091 check): **no vanish event** in 26.4 s. Every detector
candidate was checked visually; needles of the centre tach, speedometer and the pod tach and
the odometer strips are present in all of them (crop8). At the KI-091 volunteer rate (one
event per ~6 s) about 4 events would be expected in this clip. Caveats: one clip, one car,
Unlocked ~57 fps (the volunteer: stock 30 fps); the red counter is blind in the dark parts
(t<3 s and t>14 s), there the grey-level detector found nothing either. Separate observation:
the gauge faces switch between dim and lit within seconds as the car passes through shade;
consistent with scene lighting.

(c) Top-right in-cabin object: an elongated, rounded low-poly part in the roof corner
above the passenger side, right of the folded sun visor, partly cut by the frame edge;
**flat unlit mint-teal** (sampled ~RGB 79,115,100 at t=10 s) with a soft darker swirl and a
small dark slot; it **moves rigidly with the cabin** (head bob, turns) and leaves the frame when
the head moves (t~3-4 s); its look is **constant** in every frame it is visible: no flicker,
no change with scene lighting while the rest of the cabin goes dim/lit. Most likely an
interior lamp/visor-mirror part with a wrong or unlit texture (crop1, crop2). In the F10 #2
cockpit frame the roof corner is out of view, so the package does not show it.

(d) Rear-view mirror: shows a **real, live, very blurred reflection**: sky/grey with dark
silhouettes, a building facade with its window grid (t=8.2 s, crop3), dark when the scene
behind is dark (t>15 s, crop5); content changes with motion and turns, so it updates
(not stale, not atlas garbage). Apparent detail: features ~25-35 px wide at 4K over a mirror
~800 px wide, i.e. roughly 25-40 resolvable texels across: a tiny render target bilinearly
magnified (and/or blurred by the game). F10 #2 shows the same (crop7). Not blocky (no
nearest-neighbour pixels), no wrong-texture patches, no flicker.

## F10 packages

- report.txt (both packages and the session report): questions unanswered (no owner text);
  category general, source f10, window 3840x2160 fullscreen, render_target 1920x1080.
- state.json: camera warper class UITransition_Lean (pkg 1) / UITransition_Parallel (pkg 2),
  no stall/pause flags.
- frame.bmp 1920x1080 BGRA, converted (`f10_1.jpg`, `f10_2.jpg`, minimap crops
  `f10_1_minimap.jpg`, `f10_2_minimap.jpg`, mirror `crop7_f10-2_mirror_x2.jpg`).

## Session log (whole run)

- No guard trip (`guard_session_latches=0`, `guard_rearms_total=0`), `MCLA_THIN thin=0`,
  `black=0` every minute, no `MCLA_BLACK`; warnings only the usual VFS/test-loc and one
  "invalid texture fetch constant" at startup.
- `MCLA_XFER_EXTENT` per minute (11 windows): `deferred=resolve:` 102, 84, 0, 0, **310**, 0
  (F10 #1 window), 0, 0, **644**, 0 (F10 #2 window), 0, 0; `missing:0`, `overflow:0`,
  `claim:0` in every window; `would_claim` 19-81 k, `would_leave` 16-70 k per minute.
  `below_read=draw:1` (144 tiles) only in the two windows with 310 and 644. The resolve readers
  are the KI-084 pair `res@c0m1p12b408` (960x544 1x composite) reading tiles left by the 4x depth
  `d1m4p12b0` (310; 595) and `res@c3m2p12b1008` (49); all completed (`deferred=done`). The
  non-zero windows contain the race starts (13:27:35, 13:30:33); the 41 s and 33 s windows
  right before each F10 have resolve 0 and draw 0.
- `MCLA_XFER_ELIDE`: on, `check n:0` (no verify), refusals memo 7-24 k/min, no anomaly.
- `MCLA_VB`: validate=1, `vb_insync_skip_invalid` 1-262 per minute (262 in the loading
  minute; 1-36 otherwise), slot 95 (`MCLA_VB_STALE`), `same_invalid=0`: KI-088 fix active.
- `MCLA_TEXMEMO` v2: mismatch 0 (no verify); `MCLA_CP_L101` rt_memo hits ~62 %, rt_mm all 0
  (no verify); `MCLA_CP_L117` cb_reuse/ib_cache/tex_narrow 0 (off); `MCLA_CP_L118` rt_memo2 0.
- Cockpit vs chase (same build 5bbfc9b8 2026-12-07 defaults, free roam; and l121 chase race
  sessions 320bf988/0829e2ad): **no render-target key unique to the cockpit session** in
  `MCLA_GPU_SURF last_frame_keys`; the race-only small targets (bases 945/961, `p160m1`/`p80m4`,
  128x128 resolves once per race in `MCLA_LIVERY_DIAG2`) appear in chase races too. A 4x
  colour target with scissor 128x64 is drawn twice per frame (`MCLA_XFER_REFUSE
  clip.znear.m4s2x2.wc--: sc=0,0,128,64`, 2/frame) in BOTH camera modes; with `p160m4c224` /
  `p280m4c224` (EDRAM base 224) it is the best mirror/reflection candidate but is not
  identified (clip-enabled draws are never bounded: `draw_extent_rect.h:109-110`). The
  default per-minute counters cannot name a cockpit-only pass; a `gpu-cat` arm would only add
  per-category timing, not names.

## Hypotheses (ranked)

Minimap blink in cockpit on defaults (KI-090 continuation):
1. ~35 %: a bound-left reader outside the resolve-only completion: mode 1 completes a left
   range only before a resolve or resolve-clear reads it (`extent_below_audit.h:5-10, :36`);
   other readers of lossy chains take the direct A->R path (`would_claim`/`would_leave`, tens of
   thousands per minute). The bursts of resolve reads at race starts and the single
   `below_read=draw` in the same windows show that the composite's tile ownership is churned
   there. Supported: the bound is the only lever with a proven minimap failure (KI-084);
   refuted for the shm-hot lever (off here). Against: `missing=0`, `overflow=0`, all
   resolves completed; nothing unusual in the windows right before each F10.
2. ~25 %: the same KI-084 residual that KI-090 hit once on l120, independent of camera; the
   cockpit is a coincidence (single-owner reports, 2 events in hours).
3. ~15 %: transfer elision (proof in `transfer_elision.h:20-40` is per-draw geometric; a wrong
   proof would give stale content, not white).
4. ~15 %: a per-draw memo lever (texture memo v2, RT Update memo, register-write skip) on a
   HUD draw: verify counters were off.
5. ~10 %: original game / camera-transition effect (look-back darkens the HUD for 3 frames; the
   owner may have seen a different, real white square).
The mirror pass as a "second resolve source overlapping the minimap tiles": the completion
is keyed by EDRAM tile ranges, not by surface (header lines 12-40), so a resolve from any
surface that reads a left range is completed first; the counters show no cockpit-specific
resolve reader. Not supported by this log.

KI-093 top-right panel: (1) ~40 % original asset look (unlit lamp/visor material; constant,
camera-locked, unaffected by lighting); (2) ~25 % texture decode/format or wrong-mip problem in
the texture cache (constant wrong look); (3) ~15 % texture memo v2 / fetch identity giving
the draw another texture (would more likely flicker or change); (4) ~10 % HiDef/960x540
framing showing a part normally hidden; (5) ~10 % transfer/extent (only if the texture were a
render-target resolve; the look does not change with the scene).

KI-094 mirror: (1) ~65 % original behaviour: the Xbox 360 renders the mirror into a tiny
target (candidate: the 128x64 4x target, twice per frame) and magnifies it; ours is live and
updates; (2) ~15 % the guest's 960x540 HiDef mode makes the game choose a smaller mirror target
than at 1280x720 (`window.cpp:61-64`: only the HiDef flag is forced, the mode stays 960x540);
(3) ~10 % resolution scaling not applied to that target / wrong mip; (4) ~10 % elision or
extent on the mirror target (would give stale or garbage content, which is not what the video
shows).

KI-091 needles: not reproduced in 26.4 s of cockpit video on l121 defaults (KI-088 fix ON),
where ~4 events were expected at the volunteer's rate: weak support for KI-088 (fixed here)
as the cause; the decisive A/B (pc/default vs pc/vb-old in stock mode) is still open.

## Owner test plan (l121 arms, cockpit view, ~5 minutes each, one race + free roam,
## instant replay on, F10 at each blink, one F10 at a standstill with the roof corner and
## mirror in view)

1. pc/default (repeat): baseline blink rate in cockpit; read `deferred=` resolve/missing/
   overflow, `below_read`, `MCLA_XFER_BELOW kind=resolve` top.
2. pc/extent-off (bound off only): blink gone -> bound. Read the same counters (bound
   counters 0), GPU per frame.
3. pc/extent-exact (deferred mode 2, completes lossy chains too): if 2 fixed it, this decides
   whether a better completion keeps the saving. Read `deferred=claim`, `exact`, `missing`.
4. pc/hidef-only (elide + bound off, HiDef on), then pc/gpu-old (all three off, the KI-084
   workaround): elision and HiDef. Also look at the mirror and the roof panel in gpu-old: a
   change there = ours; no change = original or older emulation.
5. pc/levers-off (texture memo v2, RT memo, register skip off): roof panel and needles.
6. pc/vb-old in stock mode (cap/stock), cockpit, 5 min: KI-091 only (KI-088 fix off).
Not recommended: heavy verify arms (extent-verify*, verify-gpu, refuse-audit, verify-all,
gpu-cat*) in races (KI-085); tex_narrow; shm_hot arms with vb_skip_validate_off.
Per arm read: `MCLA_XFER_EXTENT` (deferred, below_read), `MCLA_XFER_BELOW kind=resolve`,
`MCLA_XFER_ELIDE`, `MCLA_VB` (`vb_insync_skip_invalid`), `MCLA_TEXMEMO` mismatch,
`MCLA_CP_L101` rt_mm, `MCLA_VIDEOMODE`/`MCLA_GTILE`, `MCLA_THIN`, guard trips, GPU ms/frame.
A reference check costs nothing: the owner compares the roof panel and the mirror against an
Xbox 360 (or Xenia Canary) cockpit video of the same car.

## Draft known-issues rows

| KI-093 | S3 | Open (owner, 2026-12-09, l121 defaults; analysis only; may be the game's own look) | Cockpit view: a part in the top-right roof corner of the cabin (above the passenger side, right of the sun visor; probably an interior lamp or visor-mirror part) is drawn flat unlit mint-teal with a soft swirl and a dark slot, "like a broken texture of a panel" (owner, l121 = manifest DDC0429B, SDK b7cc959, pc/default, Unlocked, RTX 5060, 4K output, render target 1920x1080, guest 960x540 HiDef, MAIN profile 5b71, session 90066b10, clip of 26.4 s). Frame-by-frame: constant in every frame it is visible, moves rigidly with the cabin, unaffected by the dim/lit changes of the rest of the cabin; no flicker. The session log has no anomaly (no guard trip, THIN/BLACK clean). Candidates (none proven): original material about 40 %; texture decode/format or wrong mip about 25 %; texture memo v2 / fetch identity about 15 %; HiDef 960x540 framing about 10 %; transfer elision/extent about 10 %. Decide: F10 at a standstill with the corner in view on pc/default, pc/levers-off and pc/gpu-old; compare with an Xbox 360 or Xenia Canary cockpit video of the same car. Evidence: docs/evidence/M11-cockpit-view-session-20261209.md. | Use a chase or bumper camera. | M11 |
| KI-094 | S3 | Open (owner, 2026-12-09, l121 defaults; most likely the game's own behaviour, not proven) | Cockpit view: the rear-view mirror shows "low-res garbage" (owner, same session as KI-093). Frame-by-frame: the mirror shows a LIVE reflection that updates with motion (sky, dark silhouettes, a building facade with its window grid), but extremely blurred: features ~25-35 px wide at 4K across a mirror ~800 px wide, i.e. about 25-40 resolvable texels across, smoothly magnified (no blocky pixels, no atlas patches, no flicker). The F10 cockpit frame shows the same. The log shows no render target unique to cockpit view; a 4x target with a 128x64 scissor drawn twice per frame (both camera modes) is the best candidate for the mirror pass, not identified. Candidates: original tiny mirror target about 65 %; the 960x540 guest mode choosing a smaller target than 1280x720 about 15 %; resolution scaling or mip about 10 %; elision/extent on the mirror target about 10 % (would give stale content, not seen). Decide: pc/gpu-old against pc/default at the same spot; reference video of the original. Evidence: docs/evidence/M11-cockpit-view-session-20261209.md. | None needed if original. | M11 |

## Update sentences

- KI-090: l121 defaults (shm-hot OFF), 2026-12-09, owner, session 90066b10, cockpit view (one
  F10 frame in bumper view): the minimap "blinked several times" again (F10 packages
  live-20261209T112835Z-25744-1 and ...113127Z-25744-2, frames taken after the blinks, minimap
  intact); so the shm-hot lever is exonerated and KI-090 is a default-build issue (candidate:
  a KI-084 residual of the bound, cockpit/bumper camera the common factor). The clip of the
  session (26.4 s, free roam) shows no minimap blink; log: `missing=0`, `overflow=0`, resolve
  completions 310 and 644 in the race-start minutes, none in the windows right before each F10.
- KI-091: owner l121 defaults (KI-088 fix ON), Unlocked ~57 fps, cockpit view, 2026-12-09:
  in a 26.4 s clip (1468 frames) no needle or digit vanished (about 4 events expected at the
  volunteer's rate); weak support for KI-088 as the cause; the stock-mode A/B
  pc/default vs pc/vb-old remains the decisive test.

## Crops (scratch folder)

crop1_topright_object_t10s.jpg, crop2_topright_strip_2fps.jpg, crop3_mirror_t8.2s_buildings.jpg,
crop4_mirror_t13.5s.jpg, crop5_mirror_strip_2fps.jpg, crop6_minimap_lookback_f1016-1021.jpg,
crop7_f10-2_mirror_x2.jpg, crop8_gauge_candidates.jpg; also full_t10.jpg, ov_sheet.jpg,
fullframe_event_f1017-1021.jpg, f10_1.jpg, f10_2.jpg. Scripts: anal.py, anal2.py, red.py,
logcmp.py (outputs anal.txt, anal2.txt, red.txt, logcmp.txt).
