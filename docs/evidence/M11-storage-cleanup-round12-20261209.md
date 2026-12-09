# Storage cleanup, round 12, 2026-12-09

Owner decisions of 2026-12-09, relayed by the coordinator: (1) delete the archived internal owner builds older than l117 with their SDK installs and symbols ("what matters is that the current ones stay"); (2) apply the tighter F10 diagnostics rule; (3) inventory the M7/M8-era archive and `private\evidence`, then (a later decision the same day) act on its DELETE-CANDIDATE class only. A further clarification said that save copies inside the M7/M8 archive and `private\evidence` are no longer a reason to keep an item by themselves, because the owner's current saves and a before/after snapshot of every launch are in `C:\BDU\MCLA-Saves`. An Opus subagent did the work under AGENTS.md "Owner-authorized storage maintenance", continuing from [round 11](M11-storage-cleanup-round11-20261209.md). Nothing was committed or staged. Nothing was signed, and no project exe was launched. No ticket, key, save, `save-private`, `save-files-private.json` or `*.dmp` file was opened or hashed; those get existence and size only. In `C:\BDU\MCLA-Saves` only `diagnostics\<session>\live\<package>` was touched.

`private\tools\wait-for-idle-pc.ps1 -Check` ran before every target, every 25 packages and every 2,000 hashed files. Every check reported idle.

**Record:** `private/storage-maintenance-20261209/record-round12.tsv` (untracked; it holds local paths and full profile ids). It has one row per target with the path, bytes, files, reason, checks, the sha256 of every regular file (sensitive files: size only), the receipts copied and the recovery limit, written **before** the delete, followed by a result row. The scripts and plans are in `private/storage-maintenance-20261209/scripts12/`, kept outside Temp because Storage Sense empties Temp: `p1-plan`, `p1-pubcheck`, `p1-exec`, `p2-diag`, `p3-survey`, `p3-refs.py`, `p3-plan.py`, `p3-exec`, their `.tsv` plans and the dry-run and run logs. Free space is logged in `free-space-round12.tsv`.

**Mechanics:** the round-11 method. Every part ran as a dry run first, and the dry run was compared with the round-11 dry counts. Each target was deleted with an exact `Remove-Item -LiteralPath`, one at a time, after checks that its path or name is in scope, that it is still present, that neither it nor any ancestor up to `C:\` is a reparse point, that it contains 0 reparse points, that its bytes and file count still match the plan, and, for folders, that no process image lies inside. A check that the path is gone followed each delete. There were no failures and no partial deletes.

## Part 1. Archived internal owner builds l38-l116: 1,768 targets deleted, 12,175,726,248 bytes (11.34 GiB)

**Dry run vs round 11:** candidates 199 items / 6.00 GiB and SDK 28 items / 5.40 GiB, the same as round 11. The only difference is the two skips below, which come to 0.06 GiB (0.5 %).

| Group | Targets | Bytes |
|---|---|---|
| `_archive\candidates`: `-internal`, `-int-input`, `-arms`, `-int-input.SHA256SUMS.txt`, `l38-host` (l38-l116) | 198 | 6,370,048,138 |
| `_archive\sdk`: `-sdk-install` / `-sdk-o` of l82, l92, l97, l100, l101, l105, l107-l110, l112-l114, l116, plus `l80-sdk-o` | 28 | 5,800,936,488 |
| `_archive\scripts`: per-build `lNN-arm-*.cmd`, `lNN-ab-*.cmd`, `lNN-fix-on/off.cmd`, `lNN-internal-prepare.ps1` (l39-l116, not l65/l67/l70/l81) | 1,491 | 4,417,310 |
| `_archive\misc`: `lNN-CHECKLIST*.txt` / `-AMD-` / `-DECK-` (l66-l116, not l81) | 51 | 324,312 |

- **Receipts kept:** these were copied before each delete and verified sha256-equal: 288 files (2.2 MB) in `private\_archive\receipts\lNN\` for 62 builds. They are every `candidate-receipt.json`, `SHA256SUMS*` and `*.manifest`, the prepare scripts, the `arm-default` launch scripts and the checklists. No ticket was copied; a receipt that embeds a ticket hash is copied as is.
- **Checks before deleting:**
  - The name is l34-l116 and is not volunteer lineage (`lNNv`, `volunteer`, `vol-input`, `l65`, `l67`, `l70`, `l81`).
  - The name does not occur as a token in the gate scripts (`private\l57-work`, `private\l39-work`), in the repo `scripts\`, in `docs\current-state.md` or in any open `docs/known-issues.md` row. No SDK install in the set is referenced by a gate script; the gates use `l67-sdk-install`, which is in the root and untouched.
  - **Published hashes:** `mcla.exe`, `MCLA-Launcher.exe`, `rexruntime.dll` and `mcla-build.manifest` of every candidate in the set (321 files) were hashed. No 8-hex prefix occurs in any volunteer, allowance, tester or publish document; the hits are only the builds' own owner-build reports and earlier storage records.
  - No doc says that any internal build in the set was given to testers.
- **Skipped (kept), 2 items:** `l47-int-input` and `l47-internal-prepare.ps1`. They are named in the KI-022 row ("Wheel centering force can still disappear"), whose status, "Fix built, tester check pending", counts as open. The fix was later published as SDK v0.20.0.4 and confirmed by a tester on l117v, so the owner may release them.
- **Untouched:** internal l117-l121 sets in `_archive` (candidates and `l117`-`l120-sdk-*`); all volunteer and published lineage (`l38`-`l56` volunteer and vol-input folders, `l65-*`, `l81-*`, the root `l67-sdk-install`, `l81v-*`, `l117v-*`, `l120v-*`); the `l57`-`l66` `-sdk-work` notes; the M7/M8 items (part 3); and the SDK branches and tags in `l39-sdk-src`.
- **Recovery limit:** the binaries and pdbs are gone. Their identity (hashes, manifests, receipts) is in `_archive\receipts` and in the docs. They can be rebuilt from the SDK branches in `l39-sdk-src` and the host commits, but not bit-identically.

## Part 2. F10 diagnostics, standing tighter rule (lenient reading): 102 packages deleted, 1,423,652,563 bytes (1.33 GiB)

**Rule**, applied to `C:\BDU\MCLA-Saves\<profile>\diagnostics\<session>\live\<package>` only:
- **(a1) keep:** the package id or timestamp is named in `docs/` or README-AI.
- **(a2) keep:** the session (32 down to 8 hex) is cited in a known-issues row that is not closed/fixed (51 rows), or in a `docs/evidence` file linked from such a row (53 files) or naming its id (168 files; storage reports excluded).
  - Not closed/fixed means any status other than Closed, Fixed..., "Traversal stutter fixed", "Fix A default on", "Packing fix accepted" or Policy. This counts "Fix built, ... pending", Deferred, "Not ours ... unknown", Mitigated, Contained, Backlog and "Cause found" as open.
- **(b) keep:** dated 2026-11-25 or later.
- **(c) keep:** the newest package of its profile.
- **(d) keep:** crash packages (manifest category/source "crash", or a `.dmp` inside).
- **(e) keep:** unclassifiable names, or owner text in `report.txt`.

| Rule | Packages | Bytes |
|---|---|---|
| (a1) named | 66 | 1,230,961,445 |
| (a2) session cited by an open row or its evidence | 395 | 4,905,635,025 |
| (b) on or after 2026-11-25 | 0 (all 6 such packages are also cited, so counted under a1/a2) | 0 |
| (c) newest of profile | 8 | 102,385,275 |
| (d) crash | 40 | 647,923,914 |
| (e) unclassifiable (`.partial`, profile 5b71) | 19 | 102,058,555 |
| **deleted** | **102** | **1,423,652,563** |

**Dry run vs round 11:** round 11 estimated that the lenient reading would free 421 packages (5.26 GiB). This run deleted far fewer. The 102 deleted packages are a strict subset of round 11's "free" set. The other 319 are kept because the standing rule also counts evidence files that *name* an open row (279 packages) and keeps crash packages (40). Both make the rule more conservative, so the deletes went ahead.

**Packages cited for the named KIs:** every package cited by the row or its linked evidence (by package id, timestamp or session prefix) is kept, and none was deleted:
- KI-081: 11 kept (a2);
- KI-082: 9 kept (6 a1, 3 a2);
- KI-086: 24 kept (a2);
- KI-090: 9 kept (2 a1, 7 a2);
- KI-093, KI-094 and KI-096: 6 kept each (5 a1, 1 a2).

KI-085, KI-089, KI-091, KI-092 and KI-095 cite no F10 package from these profiles. The KI-091/092 packages are volunteer packages held outside `MCLA-Saves`.

**Deleted, by profile** (first 4 hex):

| Profile | Packages | Bytes | Dates |
|---|---|---|---|
| 5b71 | 67 | 905,107,773 | 2026-11-06 to 11-20 |
| 7d6f | 18 | 258,083,490 | 2026-11-07 to 11-08 |
| 68e5 | 12 | 173,642,097 | 2026-11-12, 11-17 |
| d66b | 3 | 37,192,321 | 2026-11-18 |
| 254a | 1 | 37,257,947 | 2026-11-07 |
| 4c45 | 1 | 12,368,935 | 2026-11-06 |

- 31 `live` folders were left empty and removed. Session folders and `crash\`, `runtime\` and `xma-dump\` folders were not touched.
- **Recovery limit:** the packages cannot be recovered. The record keeps each package's file list, sizes and hashes (`save-private` and `save-files-private.json`: size only).
- This report deliberately names no kept session id.

## Part 3. M7/M8-era `private\_archive` and `private\evidence`: inventory, then the DELETE-CANDIDATE class acted on (12,356,622,613 bytes, 11.51 GiB)

**Inventory:** `scripts12/p3-classes.tsv` has one row per top-level item: 1,576 items, 28.26 GiB, with `M8-001` split into its 273 subfolders. For each item it gives the size, file count, top file types, newest date, save-copy count and bytes (detected by name only), the docs naming it, any open-row relation, whether a derived report exists, and a class with the reason.
- Rows tied to an open row are KEEP. A whole item is DELETE-CANDIDATE only when it is clear-cut build output; anything mixed or unclear is OWNER-DECIDES.
- "+partial" means the item stays, but its clear-cut junk files were acted on: near-identical BMP frames, `.obj`/`.pdb`/`.ilk`/`.pch` intermediates, and the build trees inside the timebox.

| Class | `_archive` items | `_archive` GiB | `evidence` items | `evidence` GiB | Acted on, GiB |
|---|---|---|---|---|---|
| DELETE-CANDIDATE (whole item) | 163 | 2.93 | 0 | 0 | 2.93 |
| KEEP | 245 | 0.42 | 407 | 6.32 | 0 |
| KEEP+partial (BMP thinning) | 0 | 0 | 60 | 10.07 | 6.58 |
| OWNER-DECIDES | 687 | 5.53 | 0 | 0 | 0 |
| OWNER-DECIDES+partial | 14 | 2.98 | 0 | 0 | 2.00 |
| **Total** | 1,109 | 11.86 | 467 | 16.40 | **11.51** |

**Top items per class:**
- **DELETE-CANDIDATE, deleted whole (168 targets, 4.15 GiB, incl. the timebox build trees):**
  - 126 M8 host build trees in `_archive\builds`, including `host-arcade-clock-20261023-1` 0.53 and `host-arcade-history-20261024-1` 0.51;
  - `m7-m8\host-arcade-swap-binding-20261024-1` 0.56;
  - the timebox build trees `tracy-build`, `sdk-l18-b`, `sdk-prof-b`, `sdk-l18-o` and `sdk-prof-o` (1.22);
  - `sdk-fork-m8` 0.18 (clean clone; HEAD `a239b83` is in `l39-sdk-src`);
  - 34 superseded SDK builds, installs and objects 0.27 (`clock-*-sdk-*`, `sem-sdk-*fixture*`, `sdk-*-o`/`-b`, `sdk20o`, `sdk20install-unpublished`, `arcade-binding-sdk-headers`, `sdk-atlas-off-texture-cache.obj`);
  - the pre-M9 owner build `l2` 0.06.
- **KEEP:** these are tied to an open row:
  - `M5-003` 0.85 (KI-003);
  - `M8-vinyl-repro-20261011` 0.63 (KI-032 evidence);
  - `M6-014` 0.58 (KI-015/022/023/026);
  - `M4-012` 0.34 (KI-003);
  - `M7-003` 0.21 (KI-016).

  Also kept: the closed-milestone raw evidence without frames (`M2-012` 0.24, `M3-013` 0.16 generated sources), the old owner builds named in open rows (`l7` KI-032, `l19` KI-036, `l24-sunc` KI-038, `l33-sunc` and `l34-s30`/`l34-sunc` KI-026/041/043/048), and small receipts and work notes.
- **KEEP+partial:** `M8-001` subfolders (55 thinned) and `M4-013`, `M5-006` and `M5-008`.
- **OWNER-DECIDES (untouched, 5.53 GiB):**
  - `sdk-rb32-s` 1.51: an SDK clone with uncommitted changes to the resolve-downscale shader, so its state is unique;
  - `m7-m8\bundles` 0.69: M7 portable bundles holding binaries, 100 save files, results and logs; docs tied to KI-027/028 cite them;
  - `sdk-l18-s` 0.48: an SDK source snapshot with no `.git`;
  - `misc\ki047-ab` 0.26: docs tied to KI-048 cite it;
  - `l13-src` 0.13: linked from the M9-001 reproducible-build report;
  - `m7-m8\s1`/`s2` 0.15: Deck session bundles;
  - the `-input` signing copies of the kept l19/l24/l33/l34 builds, 0.33;
  - about 640 M8 test and analysis trees in `misc`: the `-O2`/`-O3` replay, route and integration runs and the `*-index-*` trees, 5-63 MB each, holding results JSON and text next to `.bin`/`.d` build files.
- **OWNER-DECIDES+partial:**
  - `timebox-20261025-1` 2.26: its build trees and 27 `.pdb`/`.obj` (1.59 GiB) were deleted; the KI-036 smoke-run results, exes, git packs and 320 save files stay;
  - the M8 native and motion capture test trees in `misc`: frames thinned, plus 59 `.obj`/`.pdb` (0.04 GiB).

**What was deleted, by kind:**

| Kind | Targets | Bytes |
|---|---|---|
| whole build trees / SDK builds / old build | 168 | 4,457,232,575 |
| `.obj`/`.pdb` intermediates of non-live builds (timebox, misc test trees, evidence) | 90 | 434,288,882 |
| near-identical BMP frames | 2,614 | 7,465,101,156 |
| **total** | **2,872** | **12,356,622,613** |

**BMP rule:** within each folder of frames, the first and last frame by name are kept. So is any frame whose file name appears in `docs/` or README-AI together with its folder or item name, and any frame named original, fixed, before, after, baseline, reference or expected. Folders with 2 or fewer frames are untouched. Items tied to an open row (the KEEP rows above, including `M8-vinyl-repro`, `M6-014`, `M5-003` and `M8-renderdoc-vinyl`) were not thinned.

**Raw replay lost:**
- 2,614 BMP frames:
  - 2,417 in 55 `private\evidence\M8-001` run folders: for example the 91-frame `user\source-scout` sets of the `game-*-20261013..15` runs (89 deleted per run, slots 00 and 90 kept), 109 of 223 in `delta-time-candidate-20260912`, and 36 of 54 in `stock-gpu-clock-ab-20260920`;
  - 52 in `evidence\M4-013` (42), `M5-006` (6) and `M5-008` (4);
  - 145 in 5 `_archive\misc` capture-test trees.
- A frame cited in a doc only as "slot N", without its file name, may be among them. The derived reports in `docs/evidence`, the JSON and logs of every run, and the first and last frames remain. A hash is not raw evidence: the record keeps sha256 values only for identification.
- The build trees, SDK builds, the l2 build and the intermediates can be rebuilt from git, but not bit-identically.

**Save copies:** no deleted target contained a save copy; the plan asserted it for every whole-item target and every file. 150 inventoried items hold 1.35 GiB of save copies by name. All of them are in KEEP or OWNER-DECIDES items, or in items where only frames or intermediates were removed, and they were not opened or hashed.

## Free space on C:

| Point | Bytes | GiB |
|---|---|---|
| Before (16:54) | 33,928,167,424 | 31.60 |
| After (17:30) | 59,504,324,608 | 55.42 |

The three parts deleted 25,956,001,424 bytes (24.17 GiB); the measured gain is 23.82 GiB, and the difference is other disk activity.

## For the owner / primary
1. **OWNER-DECIDES (5.53 GiB untouched, plus the kept remainder of the timebox):**
   - `sdk-rb32-s` 1.51: commit or diff its uncommitted shader change, then delete;
   - `m7-m8\bundles` 0.69, `s1`/`s2` 0.15;
   - `sdk-l18-s` 0.48;
   - the about 640 M8 `misc` test and analysis trees (about 2.5 GiB);
   - `ki047-ab` 0.26 and `l13-src` 0.13;
   - the `-input` copies of the kept old builds, 0.33.
2. **Small leftovers:** `l47-int-input` and `l47-internal-prepare.ps1`, which KI-022 names, can go if the owner agrees that the published v0.20.0.4 fix supersedes them.
3. **Pending as before:** `l121-sdk-o` (archive it when l121 is superseded) and `l117v-volunteer-oldguide`.
4. **Doc pointers (not edited here):** README-AI and the per-build reports still name `private/lNN-int-input` and `private/lNN-internal-prepare.ps1` for deleted builds; their receipts are in `private/_archive/receipts/lNN/`.
