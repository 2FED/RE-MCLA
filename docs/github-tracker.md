# GitHub tracker map

Created 2026-12-26 on the owner's request: every non-closed row of [known-issues.md](known-issues.md) and every planned task has an issue on GitHub (`2FED/RE-MCLA`). `known-issues.md`, `README-AI` and `M11-priorities.md` remain the source of truth; update the issue when a row or task changes status, and close it when the row closes.

Sanitized raw diagnostics are attached per bug as release assets `evidence-KI-nnn` (owner-approved 2026-12-26): F10 state/log tail/manifest/report/frame (PNG), runtime logs, session mcla.log and launch configuration. Save copies, process dumps, save snapshots, launch receipts, videos and tester material are never uploaded (the repository is public). Build script: `private/github-tracker-20261226/build_evidence.py` (whitelist), upload: `upload.py`. Inventory with paths: `private/github-tracker-20261226/` (open-issues.json, plan.json, tracker.json).

Not filed: KI-065 (folded into the closed KI-068) and KI-018 (documented policy, not a defect).

## Milestones

| Milestone | Number |
|---|---|
| [M11: Deck saves, diagnostics and performance round 3](https://github.com/2FED/RE-MCLA/milestone/1) | 1 |
| [Public release: hardening, packaging and distribution](https://github.com/2FED/RE-MCLA/milestone/2) | 2 |
| [Platforms: native Linux and macOS](https://github.com/2FED/RE-MCLA/milestone/3) | 3 |
| [Display: ultrawide and VRR](https://github.com/2FED/RE-MCLA/milestone/4) | 4 |
| [Backlog: leads without a milestone](https://github.com/2FED/RE-MCLA/milestone/5) | 5 |

## Known issues

| KI | Issue | Name | Evidence asset, MB |
|---|---|---|---|
| KI-003 | [#85](https://github.com/2FED/RE-MCLA/issues/85) | Intro and Bink video playback was never verified (CLOSED 2026-12-28) | - |
| KI-004 | [#86](https://github.com/2FED/RE-MCLA/issues/86) | Project depends on its own patched fork of the ReXGlue SDK | - |
| KI-007 | [#87](https://github.com/2FED/RE-MCLA/issues/87) | Unimplemented SDK system calls return arbitrary values | - |
| KI-008 | [#88](https://github.com/2FED/RE-MCLA/issues/88) | Guest threads could start before their data was ready | - |
| KI-009 | [#89](https://github.com/2FED/RE-MCLA/issues/89) | Crash reports lack game context for some fatal errors | - |
| KI-010 | [#90](https://github.com/2FED/RE-MCLA/issues/90) | SDK can hang on exit when the audio thread is stopped by force | - |
| KI-014 | [#91](https://github.com/2FED/RE-MCLA/issues/91) | Playing your own music through the Xbox music player is not supported | - |
| KI-015 | [#92](https://github.com/2FED/RE-MCLA/issues/92) | Traffic lights and trees show a dotted, shimmering pattern | - |
| KI-016 | [#93](https://github.com/2FED/RE-MCLA/issues/93) | Minimap flickers now and then (early report) | [28.6](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-016/KI-016.zip) |
| KI-017 | [#94](https://github.com/2FED/RE-MCLA/issues/94) | Music stops after a short time while other sounds continue | - |
| KI-019 | [#95](https://github.com/2FED/RE-MCLA/issues/95) | Underbody neon shows a hard diamond shape on the ground | [3.6](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-019/KI-019.zip) |
| KI-020 | [#96](https://github.com/2FED/RE-MCLA/issues/96) | White cars glow and lose their shading in daylight (CLOSED 2026-12-28) | [3.5](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-020/KI-020.zip) |
| KI-023 | [#97](https://github.com/2FED/RE-MCLA/issues/97) | Graphics driver crashed after 1 h 42 min while streaming | - |
| KI-026 | [#98](https://github.com/2FED/RE-MCLA/issues/98) | Camera stays in the sky after "Race Back" and never returns (CLOSED 2026-12-28) | [0.0](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-026/KI-026.zip) |
| KI-027 | [#99](https://github.com/2FED/RE-MCLA/issues/99) | Steam Deck runs well below 30 fps | [66.4](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-027/KI-027.zip) |
| KI-028 | [#100](https://github.com/2FED/RE-MCLA/issues/100) | Save branches could be mixed up when moving profiles | - |
| KI-029 | [#101](https://github.com/2FED/RE-MCLA/issues/101) | Unfinished F10 folder can block the next game start (old build) | - |
| KI-030 | [#102](https://github.com/2FED/RE-MCLA/issues/102) | Game start could time out under Proton because of a runtime bug | - |
| KI-032 | [#103](https://github.com/2FED/RE-MCLA/issues/103) | Building signs turn into flat colour blocks at 4K | [18.4](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-032/KI-032.zip) |
| KI-033 | [#104](https://github.com/2FED/RE-MCLA/issues/104) | Car vinyls look less sharp outside the vinyl editor | [4.2](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-033/KI-033.zip) |
| KI-036 | [#105](https://github.com/2FED/RE-MCLA/issues/105) | Distant objects pop in while driving | [7.6](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-036/KI-036.zip) |
| KI-038 | [#106](https://github.com/2FED/RE-MCLA/issues/106) | Billboards and street signs show a coloured placeholder texture | [6.3](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-038/KI-038.zip) |
| KI-041 | [#107](https://github.com/2FED/RE-MCLA/issues/107) | Lights and bushes flicker at night in Unlocked mode | [53.8](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-041/KI-041.zip) |
| KI-043 | [#108](https://github.com/2FED/RE-MCLA/issues/108) | Wrong lighting on the race victory screen in Unlocked mode | [3.5](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-043/KI-043.zip) |
| KI-047 | [#109](https://github.com/2FED/RE-MCLA/issues/109) | Police car livery drawn with bars or missing panels | [96.8](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-047/KI-047.zip) |
| KI-048 | [#110](https://github.com/2FED/RE-MCLA/issues/110) | Video memory runs over budget on 8 GB cards at high resolution | [10.1](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-048/KI-048.zip) |
| KI-052 | [#111](https://github.com/2FED/RE-MCLA/issues/111) | Steam on-screen keyboard does not work in the launcher under Proton | - |
| KI-054 | [#112](https://github.com/2FED/RE-MCLA/issues/112) | Traffic cars and camera jump when the frame rate drops | [1.8](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-054/KI-054.zip) |
| KI-056 | [#113](https://github.com/2FED/RE-MCLA/issues/113) | Photo album preview shows an old photo instead of the new one | [15.8](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-056/KI-056.zip) |
| KI-057 | [#114](https://github.com/2FED/RE-MCLA/issues/114) | Game runs in a small window on the Steam Deck at first start | [1.2](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-057/KI-057.zip) |
| KI-059 | [#115](https://github.com/2FED/RE-MCLA/issues/115) | F10 state report has an empty graphics block under D3D12 | - |
| KI-060 | [#116](https://github.com/2FED/RE-MCLA/issues/116) | Sound crackles on the Steam Deck when many voices play | [66.3](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-060/KI-060.zip) |
| KI-062 | [#117](https://github.com/2FED/RE-MCLA/issues/117) | Vulkan backend draws the player car black, without its livery | [80.2](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-062/KI-062.zip) |
| KI-063 | [#118](https://github.com/2FED/RE-MCLA/issues/118) | Unlocked frame rate never activates with the Vulkan backend | [16.0](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-063/KI-063.zip) |
| KI-064 | [#119](https://github.com/2FED/RE-MCLA/issues/119) | A stray file in the sessions folder disables START GAME | - |
| KI-067 | [#120](https://github.com/2FED/RE-MCLA/issues/120) | Game slows to about 20 fps for minutes while the PC is busy (CLOSED 2026-12-28) | [62.6](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-067/KI-067.zip) |
| KI-072 | [#121](https://github.com/2FED/RE-MCLA/issues/121) | Frame rate dips in dense daylight city scenes | [99.7](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-072/KI-072.zip) |
| KI-073 | [#122](https://github.com/2FED/RE-MCLA/issues/122) | Photo album: no way to delete or export photos | - |
| KI-074 | [#123](https://github.com/2FED/RE-MCLA/issues/123) | Buildings, fences and signs flicker at night in Unlocked mode | [191.8](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-074/KI-074.zip) |
| KI-075 | [#124](https://github.com/2FED/RE-MCLA/issues/124) | Copy Profile dialog opens with an empty destination folder | - |
| KI-076 | [#125](https://github.com/2FED/RE-MCLA/issues/125) | Picture looks torn or uneven on 60 Hz displays in Unlocked mode | [73.5](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-076/KI-076.zip) |
| KI-077 | [#126](https://github.com/2FED/RE-MCLA/issues/126) | Bloom sometimes far too strong on lights, signs and characters | [69.8](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-077/KI-077.zip) |
| KI-078 | [#127](https://github.com/2FED/RE-MCLA/issues/127) | One white flash of the whole screen during play | [20.2](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-078/KI-078.zip) |
| KI-079 | [#128](https://github.com/2FED/RE-MCLA/issues/128) | Trees blink for about a second at 06:00 in-game | [41.1](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-079/KI-079.zip) |
| KI-080 | [#129](https://github.com/2FED/RE-MCLA/issues/129) | Ocean shimmers slightly while driving along the shore | [5.8](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-080/KI-080.zip) |
| KI-081 | [#130](https://github.com/2FED/RE-MCLA/issues/130) | World textures flash white on the integrated AMD Radeon 860M | [9.4](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-081/KI-081.zip) |
| KI-082 | [#131](https://github.com/2FED/RE-MCLA/issues/131) | Nearby moving traffic cars tremble | [40.1](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-082/KI-082.zip) |
| KI-085 | [#132](https://github.com/2FED/RE-MCLA/issues/132) | Graphics device hang (TDR) at race start with a diagnostic build arm | [0.1](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-085/KI-085.zip) |
| KI-086 | [#133](https://github.com/2FED/RE-MCLA/issues/133) | Possible short black flash of the whole screen (CLOSED 2026-12-28) | [84.1](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-086/KI-086.zip) |
| KI-088 | [#134](https://github.com/2FED/RE-MCLA/issues/134) | Rewritten vertex buffers can be drawn with old data | [8.9](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-088/KI-088.zip) |
| KI-089 | [#135](https://github.com/2FED/RE-MCLA/issues/135) | Chain-link fences flicker with the one-tile 1x scene option | [8.6](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-089/KI-089.zip) |
| KI-090 | [#136](https://github.com/2FED/RE-MCLA/issues/136) | Minimap blinks or turns into a white square for a moment | [20.3](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-090/KI-090.zip) |
| KI-091 | [#137](https://github.com/2FED/RE-MCLA/issues/137) | Cockpit view: gauge needles and digits blink out | [3.9](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-091/KI-091.zip) |
| KI-092 | [#138](https://github.com/2FED/RE-MCLA/issues/138) | Steering wheel keeps vibrating after the car is repaired | - |
| KI-093 | [#139](https://github.com/2FED/RE-MCLA/issues/139) | Cockpit view: roof console glows bright mint green | [7.6](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-093/KI-093.zip) |
| KI-094 | [#140](https://github.com/2FED/RE-MCLA/issues/140) | Cockpit view: rear-view mirror is extremely blurry (CLOSED 2026-12-27: stock behaviour) | [3.9](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-094/KI-094.zip) |
| KI-096 | [#141](https://github.com/2FED/RE-MCLA/issues/141) | Cockpit view: triangular gap in the roof arch at some angles | [3.7](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-096/KI-096.zip) |
| KI-097 | [#142](https://github.com/2FED/RE-MCLA/issues/142) | Launcher starts the game on the wrong GPU on hybrid laptops | [6.2](https://github.com/2FED/RE-MCLA/releases/download/evidence-KI-097/KI-097.zip) |

## Tasks

| Issue | Milestone | Title | Type | Status on 2026-12-26 |
|---|---|---|---|---|
| [#1](https://github.com/2FED/RE-MCLA/issues/1) | M11 | Run l123 checks A-D at the 1440p render target | owner-check | blocked-on-owner |
| [#2](https://github.com/2FED/RE-MCLA/issues/2) | M11 | Get the one-tile 1280x720 scene working and decide its default | engineering | in-progress |
| [#3](https://github.com/2FED/RE-MCLA/issues/3) | M11 | Finish the camera probe and resolve census for temporal AA (Stage 0) | engineering | in-progress |
| [#4](https://github.com/2FED/RE-MCLA/issues/4) | M11 | Add temporal anti-aliasing at native scale (Stage 1) | engineering | planned |
| [#5](https://github.com/2FED/RE-MCLA/issues/5) | M11 | Render the scene below output size and upscale it (Stages 2 and 3) | engineering | deferred |
| [#6](https://github.com/2FED/RE-MCLA/issues/6) | M11 | Compare 4K with LARecomp like for like and split 4K GPU time | owner-check | blocked-on-owner |
| [#7](https://github.com/2FED/RE-MCLA/issues/7) | M11 | Merge the l122/l123 work branch and refresh the handoff | docs | planned |
| [#8](https://github.com/2FED/RE-MCLA/issues/8) | M11 | Run the hot-page compare arms on the Steam Deck | owner-check | blocked-on-owner |
| [#9](https://github.com/2FED/RE-MCLA/issues/9) | M11 | Decide the Steam Deck default for the one-tile 1x MSAA scene | decision | blocked-on-owner |
| [#10](https://github.com/2FED/RE-MCLA/issues/10) | M11 | Verify transfer elision and the draw-extent bound under Wine | owner-check | blocked-on-owner |
| [#11](https://github.com/2FED/RE-MCLA/issues/11) | M11 | Batch first-touch uploads into a per-submission copy prologue | engineering | planned |
| [#12](https://github.com/2FED/RE-MCLA/issues/12) | M11 | Report real draw extents so predicated tiling can cull draws | engineering | deferred |
| [#13](https://github.com/2FED/RE-MCLA/issues/13) | M11 | Verify and measure the second render-target memo (rt_memo2) | owner-check | blocked-on-owner |
| [#14](https://github.com/2FED/RE-MCLA/issues/14) | M11 | M11-005: Re-check the gate for a multi-threaded command processor | research | planned |
| [#15](https://github.com/2FED/RE-MCLA/issues/15) | M11 | M11-006: Steer texture memory by the live video-memory budget | engineering | planned |
| [#16](https://github.com/2FED/RE-MCLA/issues/16) | M11 | M11-006: Measure 2160p video memory on a card with more than 8 GB | owner-check | blocked-on-owner |
| [#17](https://github.com/2FED/RE-MCLA/issues/17) | M11 | M11-007: Skip GPU read-backs that the CPU never touches (steps 2-5) | engineering | planned |
| [#18](https://github.com/2FED/RE-MCLA/issues/18) | M11 | M11-008: Finish shader pre-warm: Deck seeding, shipped hints, loader spike | engineering | planned |
| [#19](https://github.com/2FED/RE-MCLA/issues/19) | M11 | M11-009: Smooth the chase camera under varying frame times | engineering | deferred |
| [#20](https://github.com/2FED/RE-MCLA/issues/20) | M11 | M11-010: Fill the D3D12 graphics block in F10 diagnostic packages | engineering | planned |
| [#21](https://github.com/2FED/RE-MCLA/issues/21) | M11 | M11-011: Prefill launcher names so Deck setup needs no keyboard | engineering | planned |
| [#22](https://github.com/2FED/RE-MCLA/issues/22) | M11 | M11-012: Leave the garage transition one frame earlier to avoid the LOD pop | engineering | planned |
| [#23](https://github.com/2FED/RE-MCLA/issues/23) | M11 | M11-013: Publish the next volunteer build with the stale-vertex fix | publication | blocked-on-owner |
| [#24](https://github.com/2FED/RE-MCLA/issues/24) | M11 | M11-013: Run the M11 closure regression and close the milestone | owner-check | planned |
| [#25](https://github.com/2FED/RE-MCLA/issues/25) | M11 | M11-014: Trim CPU cost in generated code (stretch) | engineering | deferred |
| [#26](https://github.com/2FED/RE-MCLA/issues/26) | M11 | M11-016: Measure the fetch-constant identity cache or turn it off | owner-check | planned |
| [#27](https://github.com/2FED/RE-MCLA/issues/27) | M11 | M11-017: Build the SDK runtime and host with ThinLTO and PGO | engineering | planned |
| [#28](https://github.com/2FED/RE-MCLA/issues/28) | M11 | M11-018: Prove why the frame-lead bound fixes Unlocked flicker | research | deferred |
| [#29](https://github.com/2FED/RE-MCLA/issues/29) | M11 | Lower the fixed GPU cost: resolves, stencil and texture loads | engineering | deferred |
| [#30](https://github.com/2FED/RE-MCLA/issues/30) | M11 | Run the current volunteer build on the Steam Deck | owner-check | blocked-on-owner |
| [#31](https://github.com/2FED/RE-MCLA/issues/31) | M11 | Test current defaults on a discrete AMD card (RX 6800 XT) | owner-check | blocked-on-owner |
| [#32](https://github.com/2FED/RE-MCLA/issues/32) | M11 | Repeat the default run on the Radeon 860M with a current build | owner-check | blocked-on-owner |
| [#33](https://github.com/2FED/RE-MCLA/issues/33) | M11 | Finish checking the GPU choice on hybrid-GPU laptops (KI-097) | owner-check | blocked-on-owner |
| [#34](https://github.com/2FED/RE-MCLA/issues/34) | M11 | Run the minimap blink arms to isolate the cause (KI-090) | owner-check | blocked-on-owner |
| [#35](https://github.com/2FED/RE-MCLA/issues/35) | M11 | Test whether stale vertices make cockpit needles blink (KI-091) | owner-check | blocked-on-owner |
| [#36](https://github.com/2FED/RE-MCLA/issues/36) | M11 | Answer the cockpit checks: neon colour, roof gap, reference video | owner-check | blocked-on-owner |
| [#37](https://github.com/2FED/RE-MCLA/issues/37) | M11 | Add a one-frame cockpit draw census to F10 | engineering | planned |
| [#38](https://github.com/2FED/RE-MCLA/issues/38) | M11 | Test the Race Back camera fix (pc/stall-fix arm) | owner-check | closed 2026-12-28 (not planned) |
| [#39](https://github.com/2FED/RE-MCLA/issues/39) | M11 | Measure frame pacing at 60 Hz (present-stats arm) | owner-check | blocked-on-owner |
| [#40](https://github.com/2FED/RE-MCLA/issues/40) | M11 | Confirm three small launcher and Deck fixes | owner-check | blocked-on-owner |
| [#41](https://github.com/2FED/RE-MCLA/issues/41) | M11 | Get a full wheel log for vibration that stays after repair | owner-check | blocked-on-owner |
| [#42](https://github.com/2FED/RE-MCLA/issues/42) | M11 | Check the Deck luminance read-back that drives bloom | research | planned |
| [#43](https://github.com/2FED/RE-MCLA/issues/43) | M11 | Decide on closing the console in directly started volunteer builds | decision | blocked-on-owner |
| [#44](https://github.com/2FED/RE-MCLA/issues/44) | M11 | Decide whether to purge mistakenly pushed test files from history | decision | blocked-on-owner |
| [#45](https://github.com/2FED/RE-MCLA/issues/45) | M11 | Decide the fate of the remaining M7/M8 archive data | decision | blocked-on-owner |
| [#46](https://github.com/2FED/RE-MCLA/issues/46) | M11 | Report the stale-vertex defect to the upstream ReXGlue project | publication | blocked-on-owner |
| [#47](https://github.com/2FED/RE-MCLA/issues/47) | REL | REL-001: Freeze the release candidate against exact SHAs | engineering | planned |
| [#48](https://github.com/2FED/RE-MCLA/issues/48) | REL | REL-002: Review code, scripts, dependencies and licences | engineering | planned |
| [#49](https://github.com/2FED/RE-MCLA/issues/49) | REL | REL-003: Run the full analysis and test suite on the candidate | engineering | planned |
| [#50](https://github.com/2FED/RE-MCLA/issues/50) | REL | REL-004: Scan history and staging for secrets and game data | engineering | planned |
| [#51](https://github.com/2FED/RE-MCLA/issues/51) | REL | REL-005: Harden the launcher for asset-free prepare, install and update | engineering | planned |
| [#52](https://github.com/2FED/RE-MCLA/issues/52) | REL | REL-006: Keep import away from source images and broad paths | engineering | planned |
| [#53](https://github.com/2FED/RE-MCLA/issues/53) | REL | REL-007: Test the full install lifecycle on clean Windows machines | engineering | planned |
| [#54](https://github.com/2FED/RE-MCLA/issues/54) | REL | REL-008: Prove uninstall never deletes user data | engineering | planned |
| [#55](https://github.com/2FED/RE-MCLA/issues/55) | REL | REL-009: Document requirements, known issues and support bundles | docs | planned |
| [#56](https://github.com/2FED/RE-MCLA/issues/56) | REL | REL-010: Harden settings and saves for upgrades and rollback | engineering | planned |
| [#57](https://github.com/2FED/RE-MCLA/issues/57) | REL | REL-011: Create deterministic release archives and checksums | engineering | planned |
| [#58](https://github.com/2FED/RE-MCLA/issues/58) | REL | REL-012: Bump the four-part release version after review and tests | publication | planned |
| [#59](https://github.com/2FED/RE-MCLA/issues/59) | REL | REL-013: Update all release documents to match the candidate | docs | planned |
| [#60](https://github.com/2FED/RE-MCLA/issues/60) | REL | REL-014: Stage only reviewed release files | publication | planned |
| [#61](https://github.com/2FED/RE-MCLA/issues/61) | REL | REL-015: Commit and push the reviewed release candidate | publication | planned |
| [#62](https://github.com/2FED/RE-MCLA/issues/62) | REL | REL-016: Verify the exact head SHA of the protected merge | publication | planned |
| [#63](https://github.com/2FED/RE-MCLA/issues/63) | REL | REL-017: Create the release tag and prove SHA parity | publication | planned |
| [#64](https://github.com/2FED/RE-MCLA/issues/64) | REL | REL-018: Publish checksums and notes, then test a clean install | publication | planned |
| [#65](https://github.com/2FED/RE-MCLA/issues/65) | REL | REL-019: Separate compatibility, accessibility and cheat settings | engineering | planned |
| [#66](https://github.com/2FED/RE-MCLA/issues/66) | PLATFORM | M8-009: Prototype a native Linux build with the Vulkan backend | engineering | deferred |
| [#67](https://github.com/2FED/RE-MCLA/issues/67) | PLATFORM | M8-010: Test the native Linux package on real hardware | owner-check | deferred |
| [#68](https://github.com/2FED/RE-MCLA/issues/68) | PLATFORM | M8-013: Assess feasibility of a native macOS ARM64 port | research | deferred |
| [#69](https://github.com/2FED/RE-MCLA/issues/69) | PLATFORM | M8-014: Implement the native macOS build after the feasibility gate | engineering | deferred |
| [#70](https://github.com/2FED/RE-MCLA/issues/70) | PLATFORM | Tune generated code for ARM64 hosts | engineering | deferred |
| [#71](https://github.com/2FED/RE-MCLA/issues/71) | DISPLAY | M8-005: Support ultrawide displays with a cutscene policy | engineering | deferred |
| [#72](https://github.com/2FED/RE-MCLA/issues/72) | DISPLAY | Add native-refresh presentation and VRR support | engineering | deferred |
| [#73](https://github.com/2FED/RE-MCLA/issues/73) | backlog | Export photos from the full album (no-hook extractor first) | engineering | deferred |
| [#74](https://github.com/2FED/RE-MCLA/issues/74) | backlog | Try sharpening and spatial upscaling in the presenter | engineering | deferred |
| [#75](https://github.com/2FED/RE-MCLA/issues/75) | backlog | Add an in-game settings menu | engineering | deferred |
| [#76](https://github.com/2FED/RE-MCLA/issues/76) | backlog | Dispatch fused multiply-add to CPU hardware in game code | engineering | deferred |
| [#77](https://github.com/2FED/RE-MCLA/issues/77) | backlog | Probe traffic body motion to explain the car tremble | research | deferred |
| [#78](https://github.com/2FED/RE-MCLA/issues/78) | backlog | Sharpen the cockpit rear-view mirror | engineering | closed 2026-12-27 (not planned) |
| [#79](https://github.com/2FED/RE-MCLA/issues/79) | backlog | Keep wheel and input lines from being pushed out of F10 logs | engineering | planned |
| [#80](https://github.com/2FED/RE-MCLA/issues/80) | backlog | Review remaining fixes from other recompilation projects | research | deferred |
| [#81](https://github.com/2FED/RE-MCLA/issues/81) | backlog | M8-008: Define a policy for distributing precompiled shader caches | decision | deferred |
| [#82](https://github.com/2FED/RE-MCLA/issues/82) | backlog | M7-005: Check South Central and other events not yet covered | owner-check | deferred |
| [#83](https://github.com/2FED/RE-MCLA/issues/83) | backlog | Improve vinyl sharpness beyond the accepted fix | engineering | deferred |
| [#84](https://github.com/2FED/RE-MCLA/issues/84) | backlog | Reopen the Vulkan backend only for a concrete reason | engineering | deferred |
