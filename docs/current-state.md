# Current state and handoff

Updated 2026-12-27 (Kyiv), whole file. Replace in place; do not append notes. History lives in README-AI 17c
(ledger, owner builds, SDK lineage, checkpoint log), docs/M11-priorities.md (dated entries) and the
evidence files named below. Per-issue status is owned by docs/known-issues.md; the GitHub issues mirror it
(map: docs/github-tracker.md).

## 1. Active milestone and task

**M11 ACTIVE since 2026-11-06** (plan: docs/M11-priorities.md; ledger: README-AI 17c). All work is on `main`
= `origin/main` (pushed 2026-12-27; the former work branch `worktree-ki-097-gpu-index` is merged and equal to
main). Host submodule pin `ef58570` (SDK l122), resolvable from the fork branch `mcla/m11-l123`.

**Active task (owner, 2026-12-12): one-tile scene, temporal upscaler, KI-097 GPU choice.**

- **l123 is the current owner build** (host = l122 host, SDK `mcla/m11-l123` = `75dc2d5`): built, unit-tested
  (SDK ctest 2482/2482, host 62 test executables, 0 failed), staged in `private/l123-internal`; **nothing of it
  has run on hardware.** Re-signed 2026-12-27 14:13 UTC (V1 ticket, 14-day offline start: to about
  2027-01-10 14:13 UTC); manifest `ED82AD1E` (was `F0A307BF`), mcla.exe `EF384803` unchanged; the expired folder is
  `private/l123-internal-expired-20261227`. Launcher: Build folder `private\l123-internal\build`, CHECK SETUP.
- l123 changes only the extended EDRAM mode (`edram_extended`, off by default): no lever is forced off in that
  mode any more and host render targets become tall only on demand. Reason: l122 runs A-D (2026-12-13, 1080p
  target) showed the KI-097 fix working (`MCLA_ADAPTER ... match=1`) and extended EDRAM costing about 20 fps
  (57.7-60.7 -> 36.3-38.5 fps, GPU +11 ms, VRAM +1.7 GB); no picture fault.
- The one-tile key (`guest_single_tile`) acts only when the game renders 1280x720, i.e. at the 720p, 1440p and
  4K launcher targets, never at 1080p (guest 960x540). **It has not been exercised on hardware yet.**
- Owner step: `private/l123-CHECKLIST.txt` runs A-D at the 1440p target (A clear, B edram-ext, C single-tile,
  D single-tile-verify in free roam only).
- Evidence: `docs/evidence/M11-l123-owner-build-20261213.md`, `M11-l123-sdk-extended-edram-levers-20261213.md`,
  `M11-l122-owner-build-20261212.md` and the `M11-l122-*` notes it links. Recipe: `private/l123-recipes`.

## 2. What is published

- **SDK tag** `v0.20.0.12` = `d889a16` on fork `2FED/rexglue-sdk`, branch `mcla/mcla-r-hotfixes` (2026-11-20).
- **SDK work branch** `mcla/m11-l123` = `75dc2d5` (`v0.20.0.12` + 8 commits, l117-l123) pushed to the fork on
  2026-12-27 on the owner's word: branch only, no tag, no allowance change.
- **Volunteer build l117v** = host `ecfc182` + SDK `d889a16`, V2 ticket; **its 30-day lease ended 2026-12-20**,
  so no volunteer build is currently startable. Allowance list on `DebugBundle` of `2FED/RE-MCLA` (`c020638`) =
  l117v only. Package `private/l117v-volunteer`; its SDK install was deleted in storage round 14.
- **Volunteer hotfix l120v** (KI-088 stale-vertex fix on the published SDK): staged unsigned
  (`private/l120v-volunteer-input`), not published; SDK branch `mcla/vol-l120v` is local only.
- **GitHub tracker** (public `2FED/RE-MCLA`, 2026-12-26): one issue per non-closed KI row, one per planned
  task, five milestones (M11, Public release, Platforms, Display, Backlog); sanitized diagnostics as
  prerelease assets `evidence-KI-nnn` for 39 bugs (KI-085 also its crash minidump).

## 3. Builds and defaults

Owner builds are owner-internal (V1 tickets): candidate `private/lNN-int-input`, signed folder
`private/lNN-internal` (launcher Build folder `private\lNN-internal\build`), arms `private/lNN-arms`, steps
`private/lNN-CHECKLIST.txt`, recipe `private/lNN-recipes`.

| Build | Host | SDK | Purpose | Status |
|---|---|---|---|---|
| l121 | `e77ef91` | `b7cc959` | shm-hot whole-page compare, KI-090 study | Ran on PC (defaults and arms); Deck runs owed |
| l122 | `268d63a` | `ef58570` | KI-097 fix on, `taa_probe`, `edram_extended`, `guest_single_tile` | Runs A-D done at 1080p (section 1) |
| l123 | `268d63a` | `75dc2d5` | Extended EDRAM keeps the levers; tall targets on demand | **Current; re-signed 2026-12-27 (`ED82AD1E`); not run** |
| l117v | `ecfc182` | `d889a16` | Volunteer build | Lease ended 2026-12-20 |

Local SDK state after storage round 14: only `private/l39-sdk-src` (all branches), `private/l123-sdk-install`
and `private/l67-sdk-install` (used by `private/l123-host-build` and `private/gate-host-build`) remain; any
other SDK build needs a fresh worktree of `l39-sdk-src` and the l123 recipes.

**Defaults (l121-l123 = l117 plus the items marked new). PC and Deck unless noted:**
- KI-054 raw-timer hitch hold v2. KI-013 blend fix and KI-056 Fix A. KI-060 native audio filters.
- Frame lead: strict bound. Low latency `auto`: Reflex on NVIDIA (lead-2 guard with re-arm, KI-087 fix),
  Anti-Lag 2 on AMD with strict kept on, nothing on Intel or Wine/Deck.
- Per-draw levers: texture memo v2, RT Update memo, register-write skip; CP lever 1 (draw-packet TSC, fence
  poll interval 64).
- Forced HiDef for the 960x540 guest mode (only the 1080p target uses it).
- Transfer elision and rectangle draw-extent bound with resolve-only deferred claims: **Windows only**.
- New since l117: KI-088 fix (vertex request skips validated, `MCLA_VB` counters) default on; Canary
  unwatched-invalidation fix default on (`inval_unwatched_off` is the control); KI-097 adapter selection by
  LUID (l122). Off by default: `rt_memo2`, `shm_hot`, scene-1x arms, `taa_probe`, `edram_extended`,
  `guest_single_tile`.
- F10 retention: unlimited in internal builds (2 GiB free-space floor), 50 packages / 768 MiB in volunteer builds.

**Measured (RTX 5060 Laptop):** 1080p target about 58-67 fps (l115 92 min; l122 runs A/B), dips to about 46 in
dense daylight, CP-bound by draw count; 1440p target about 53 fps (l117v), dips 34-36 at about 10 k draws
because the 1280x720 scene is drawn in two tiles. Steam Deck (l119): defaults about 16 fps, scene-1x 18.5-20.8.

## 4. Tested versus pending

- **RTX 5060, 1080p target:** defaults clean through l122 (run A). KI-097 fix seen working. Extended EDRAM as
  built in l122: correct picture, about 20 fps slower.
- **RTX 5060, 1440p target:** l117v pre-share check clean (39 min). l123 runs A-D: **pending**.
- **Steam Deck:** last run l119 (2026-11-22): defaults fine, KI-088 live there, scene-1x gives one tile with
  fence flicker (KI-089), audio crackle only at peak load. **Pending:** l121 `deck/shm-hot-verify` first, then
  shm-hot and shm-hot-scene-1x; the Windows-only GPU levers under Wine.
- **Radeon 860M (iGPU):** Anti-Lag 2 positive (l103), l111 verify clean; nothing newer. KI-081 seen here.
- **RX 6800 XT, other hybrid laptops:** never run. The owner's laptop is itself hybrid (KI-097).
- **Not tested anywhere:** `guest_single_tile` on hardware; `rt_memo2` verify; KI-076 present-stats arm at 60 Hz; KI-075 launcher prefill; a like-for-like 4K comparison
  with LARecomp (`private/larecomp-compare`, its DLSS off).
- **Rejected by measurement (keep off):** l117 CP levers (**`tex_narrow` unsafe, never enable**),
  `guest_msaa_off`, `collector_2x`, lazy stencil, IM_LOAD memo, fenced delivery, adaptive lead, bulk register
  writes, hot pages v2. `shm_hot` is neutral on the PC.

## 5. Open issues (status owned by docs/known-issues.md)

58 non-closed rows were filed on GitHub on 2026-12-26; KI-094 (blurred cockpit mirror) was closed on
2026-12-27 as stock behaviour. Closed on the owner's word on 2026-12-28: KI-086 (black flash: bad HDMI
cable), KI-067 (slowdowns: own background builds), KI-020 (white cars glow), KI-003 (intro videos). KI-026 (Race Back camera) closed
too: covered by the default-on warp finish fix (l69+; 28 firings in 27 sessions, none stuck since 2026-10-28); the
state-19 `mcla_warp_stall_fix` stays off as a reserve. The ones that drive current work:

- KI-097 launcher starts the game on the wrong GPU: fixed in l122, seen working; why the adapter order
  differed between the two processes is open; other hybrid laptops untested.
- KI-090 minimap blinks or turns white for a moment: seen on defaults (l121), rare, cause unproven; arm plan
  pc/default, pc/extent-off, pc/extent-exact with a screen recording.
- KI-088 stale vertex data: fixed by default in owner builds; **not in any published volunteer build**.
- KI-091 cockpit needles blink (tester; KI-088 the lead), KI-093 mint roof console, KI-096 roof arch gap:
  cockpit draw census proposed (`M11-cockpit-rendering-study-20261209.md`); clips in `private/kept-clips-20261226`.
- KI-072 dips in dense scenes: CP-bound by draw count; the one-tile scene is the lead for 720p/1440p/4K.
- KI-085 device hang in a heavy verify arm: unexplained; heavy GPU verify arms stay out of races.
- KI-089 fence flicker with the 1x scene arm; KI-092 wheel vibration after repair (needs a tester log).
- Deferred or low priority: KI-082 traffic tremble, KI-081 white flashes on the 860M, KI-079, KI-080,
  KI-077, KI-076, KI-041, KI-043, KI-060 residual, Vulkan rows KI-062/063 (shelved).

## 6. Blockers and next actions

No engineering blocker. **Owner, in order:**
1. Runs A-D of the re-signed l123 at the 1440p target per `private/l123-CHECKLIST.txt` (ticket valid to about 2027-01-10).
2. Decide the volunteer build: l117v has expired; options are a new lease for l117v, publishing the l120v
   hotfix, or a new volunteer build from the l123 line after its runs.
3. Steam Deck: `private/l121-DECK-CHECKLIST.txt` (shm-hot-verify first).
4. Smaller checks owed: KI-090 arm runs; KI-091 `pc/vb-old` in cockpit view; neon colour versus console
   colour (KI-093); roof gap on `pc/gpu-old` and `pc/levers-off` (KI-096).
5. Open decisions: unbind F4/console for direct starts in volunteer builds; purging the test files once
   pushed by mistake from history; upstream report of KI-088.

**Agent, after the l123 runs:** analyse A-D; decide the one-tile default per target; temporal upscaler Stage 1
(host jitter + FSR 3.1 native AA at the scene resolve; `M11-l122-temporal-upscaler-design-20261212.md`) only
after the one-tile path is seen working; like-for-like 4K comparison with LARecomp. Refresh
`private/README-current.txt` (stale: describes l121).

## 7. Standing rules a new session must not miss

- **No builds, tests, worktree checkouts, large log parsing or other heavy file work while the owner plays**:
  `private/tools/wait-for-idle-pc.ps1` first (KI-067/KI-072 cause).
- **Heavy GPU verify arms never in races** (KI-085). **Never enable `tex_narrow`.**
- **Local-only and not to be lost:** the CNG signing key `MCLA-R-TestBuild-Leases-v1` (not exportable, bound
  to this Windows profile), `C:\BDU\MCLA-Saves` (saves), the game image under the repository root,
  `private/l39-sdk-src`, `private/l123-recipes`. `private\p1`, `private\bundles` and `private\l12` are live.
- Storage (owner 2026-12-26/27): once sanitized diagnostics are on GitHub, local F10 diagnostics, session
  copies, measurement logs, raw evidence, archived builds and SDK build trees are disposable. Rounds 13-16
  removed about 37 GiB; raw evidence before 2026-12-26 exists only as the `evidence-KI-nnn` assets and the
  reports. Paths `private/evidence/...`, `private/owner-*`, `private/_archive/{builds,candidates,sdk,m7-m8}`
  and `...\diagnostics\...` quoted in older reports no longer exist.
- The repository is public: upload only sanitized diagnostics (whitelist in
  `private/github-tracker-20261226/build_evidence.py`); never save copies, save file lists, launch receipts,
  videos or tester material without a review; a process dump only on the owner's explicit word and after a scan.
- Publish (SDK tag, allowance list, package) only on the owner's explicit word. A V2 volunteer build cannot
  run until its allowance list is published.
- Agents never launch the game; every game run is the owner's. Time-of-day arms only on a COPY profile.
- Commit after each closed task; push with green gates. Never infer a physical PASS from implementation.
- Save lineage: MAIN profile `5b71` only through the owner's launcher; copy profiles `68e5` and `d66b`; the Deck
  copy has the MAIN id and never syncs with bench copies. Never open save folders, `save-files-private.json`
  or `*.dmp` (the single exception was the KI-085 minidump, on the owner's word).
- When a KI row changes status, update its GitHub issue too (docs/github-tracker.md).

## 8. Pointers (docs/evidence)

- Current work: `M11-l123-owner-build-20261213.md`, `M11-l123-sdk-extended-edram-levers-20261213.md`,
  `M11-l122-owner-build-20261212.md`, `M11-l122-guest-single-tile-20261212.md`,
  `M11-l122-sdk-extended-edram-20261212.md`, `M11-l122-ki097-adapter-identity-20261212.md`,
  `M11-l122-temporal-upscaler-design-20261212.md`.
- Cockpit and minimap: `M11-cockpit-view-session-20261209.md`, `M11-cockpit-rendering-study-20261209.md`,
  `M11-ki090-shm-hot-minimap-20261122.md`. Tester report: `M11-tester-report-20261205.md`.
- Volunteer and publication: `M11-l117v-volunteer-prep-20261120.md`. Deck: `M11-l117-deck-plan-20261120.md`,
  `M11-l96-deck-analysis-20261113.md`.
- Performance background: `M11-l107-guest-tiling-and-msaa-20261117.md`, `M11-l110-pc-extent-20261118.md`,
  `M11-l116-pc-gpu-cat-day-night-20261119.md`, `M11-l117-sdk-cp-per-draw-20261119.md`.
- Storage: `M11-storage-cleanup-round13-20261226.md`, `M11-storage-cleanup-round14-20261227.md`; rounds 15-16
  (old M8-lane untracked code and documents, dead branches): `private/storage-maintenance-20261227/record-round15.tsv`
  and `record-round16.tsv`.
- Tracker: `docs/github-tracker.md`; inventories `private/github-tracker-20261226/`.
