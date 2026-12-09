# Storage cleanup, round 11, 2026-12-09

The owner asked on 2026-12-09 for a general disk cleanup after the project ("the classic story": old stale builds and so on). An Opus subagent did the work under the AGENTS.md section "Owner-authorized storage maintenance", with the method, checks and record format of [round 8](M11-storage-cleanup-round8-20261122.md), [round 9](M11-storage-cleanup-round9-20261122.md) and [round 10](M11-storage-cleanup-round10-20261128.md). Nothing was committed or staged, nothing was signed, no project exe was launched, and no key, ticket, save, snapshot or `sessions\` folder was opened or hashed (tickets, `save-private`, `save-files-private.json` and `*.dmp`: existence and size only). Another agent was doing a read-only study at the same time; its folders (`private\owner-l121-20261209`, `private\l121-sdk-wt` and three scratch folders) were not touched.

`private\tools\wait-for-idle-pc.ps1 -Check` ran before every target and every 25 items in the move and diagnostics passes. Every check reported idle.

**Record:** `private/storage-maintenance-20261209/record-round11.tsv` (untracked: it holds local paths and full profile ids). Groups 1-4 use the round-8 columns. The diagnostics group has one row per F10 package (659), with the rule letter and reason, the tighter-rule dry verdict, the sha256 of every non-private file, size-only entries for private items, the checks and the result. Next to it: `inventory-before-round11.tsv` / `inventory-after-round11.tsv` (`private\` top level), `git-refs-*.txt`, `sdk-refs-*.txt` and `sdk-worktrees-*.txt`, `saves-diagnostics-round11-before.tsv` / `-after.tsv`, `archive-survey-round11.tsv`, `evidence-survey-round11.tsv`, `free-space.tsv`, and `scripts\` (all round-11 scripts and the diagnostics plan). The moves are in `private/_archive/MOVES-20261209.tsv`.

## Finding: Windows Storage Sense emptied the scratch folders on 2026-12-06
The round-10 scripts in `%LocalAppData%\Temp\claude\C--BDU-MCLA-Recomp\cleanup10-20261128\` no longer existed when this round started. Every scratch folder except the three newer ones held 0 files, with directory times of 2026-12-06 02:03; Storage Sense is enabled with the "delete temporary files" option. Lost before this round, not by it: the round-8/9/10 cleanup scripts, the `l120-work` / `l121-work` recipe and generator scripts, logs and doc drafts, the `l120o-host-src` / `l121o-host-src` owner-variant overlays (`mcla_dev_overrides.h`, `mcla_m10_defaults.h` and their tests; not in git), and the `deck119-work`, `ki082-clip2-work`, `l120v-work` and `ki090-work` scripts. Their results are in `docs/evidence`. The scripts were rewritten for this round, and copies are now kept under `private\storage-maintenance-20261209\scripts\`. The folders the other agent is using are in the same Temp tree and may be emptied the same way.

## Method
- **Tooling:** PowerShell 7 (`private\tools\pwsh\pwsh.exe`). Every group ran once with `-DryRun`, and the result was reviewed before the real run.
- **Checks on every target:** it exists; neither it nor any ancestor up to `C:\` is a reparse point; it contains 0 reparse points; no process image lies inside it; `mcla.exe` / `MCLA-Launcher.exe` are not running where a target holds an exe; for moves the destination was absent first and file count and bytes were compared afterwards.
- **Deletes:** exact `Remove-Item -LiteralPath`, one target at a time, followed by a check that the path is gone. **Moves:** same-volume `Move-Item -LiteralPath`.
- **Results:** no failures, no skips by check, no partial deletes and no count mismatches.

## 1. `l121-internal-expired-20261207`: moved to `_archive\candidates` (73,403,869 bytes, 19 files)
The owner renamed this folder on 2026-12-07 when l121 was re-signed into `private\l121-internal` (manifest `DDC0429B`).
- 15 payload files are sha256-equal to `l121-internal`: `mcla.exe` `B52C866C...`, `MCLA-Launcher.exe` `C18B08F0...`, `rexruntime.dll` `B734A799...`, `rexgpu-xenos.dll` `6440093F...`, `TracyClient.dll` `7B268EB2...`, the crash handler `9A41D164...`, the image helper `664912FA...` and the CRT DLLs in both places.
- 2 files differ, as a re-sign requires: `candidate-receipt.json` (4 lines) and `build\mcla-build.manifest` (1 line). Every differing line carries only the ticket hash (old `0AD72F07...`, new `1ABB1A35...`) or the manifest hash (old `E20B1A48...`, new `DDC0429B...`). The script checks this; any other difference would have stopped the move.
- Ticket files, existence and size only: `mcla-test-build.ticket.expired-20261207` (622 bytes) and `build\mcla-test-build.ticket` (622 bytes).

## 2. Superseded owner build l120: 125 items archived (570,928,793 bytes) and its worktree removed (523,383,149 bytes)
**Is l120 still owed?** No. `private\l121-DECK-CHECKLIST.txt` lists the Deck runs still owed from l119/l120 "with l121 names", and `l121-CHECKLIST.txt` gives the open PC items with l121 helpers. `docs/current-state.md` (2026-12-09 entry) names only l121 runs. Its older lines that say "Deck runs on l120" are superseded by the 2026-11-22 evening entry, which says "shm-hot ON arms of l120 must not be used". No gate script in `l57-work`, `l39-work`, `scripts\` or `tools\` names an l120 path. `l120v-volunteer-prepare.ps1` does not reference `l120-*`. The l121 arm helpers mention l120 only in comment text. So the whole set was archived; `l120v-*` was not touched.

| Destination | Items | Bytes | What |
|---|---|---|---|
| `_archive\candidates\` | 4 | 145,270,726 | `l120-internal` (holds its ticket; not opened), `l120-int-input`, `l120-int-input.SHA256SUMS.txt`, `l120-arms` |
| `_archive\scripts\` | 117 | 471,133 | 116 `l120-arm-*.cmd` and `l120-internal-prepare.ps1` |
| `_archive\misc\` | 2 | 16,468 | `l120-CHECKLIST.txt`, `l120-DECK-CHECKLIST.txt` |
| `_archive\sdk\` | 2 | 425,170,466 | `l120-sdk-install` and `l120-sdk-o` (pdbs, moved, not deleted) |

**`l120-sdk-wt`:** `git worktree remove` (without `--force`) refused for the same reason as l119 in round 10: the `thirdparty/FFmpeg/.git` gitlink points to a modules directory that does not exist. The round-8/10 fallback was used:
- status clean (`--ignore-submodules=all`), HEAD `c9c579c` equal to the tip of `mcla/m11-l120`, no reparse points, the same bytes and file count at the delete as at the check (523,383,149 bytes, 20,283 files);
- an exact-path delete, then `git worktree prune -v`, which removed exactly that entry.

**Branches and tags:** the SDK repository's refs are byte-identical before and after (54 `mcla/*` branches, 61 tags). `git worktree list` now shows `l39-sdk-src`, `l81-sdk-wt`, `l120v-sdk-wt` and `l121-sdk-wt`. The main repository's `main` moved from `30f7f92` to `51655f7` during the round; that was the primary's commit, not this round.

## 3. `l80-sdk-o`: moved to `_archive\sdk` (320,856,292 bytes, 33 files)
These old symbols were pending from round 10. They were moved, not deleted.

## 4. Scratch and `%LocalAppData%\Temp`
- **Deleted:** 8 empty scratch skeletons, 0 files and 0 bytes: `deck119-work`, `l120v-work`, `ki082-clip2-work`, `cleanup8-20261122`, `cleanup9-20261122`, `ki090-work`, `l120-work` and `l121-work`. They held only 0-12 empty subfolders after Storage Sense (see the finding above).
- **Kept:** `cleanup10-20261128` (empty), `cleanup11-20261209`, the empty `l120o-host-src` / `l121o-host-src` skeletons, and the other agent's `cockpit-20261209-work`, `cockpit2-20261209-work` and `tester-20261205-work`.
- **General Temp:** 1.65 GB. About 35 MB of items have been quiet for 7 days, all belonging to other programs (installer temp files, `whazza-*` test folders of another project, `wct*.tmp`). None is ours, and nothing was deleted. No `mcla*` or `mcli*` test leftover exists.

## 5. F10 diagnostics: 29 packages deleted, 359,486,987 bytes (0.33 GiB)
The rule is the round-9/10 keep rule, unchanged except for the 14-day window, which now starts on 2026-11-25. The scope was `C:\BDU\MCLA-Saves\<profile>\diagnostics\<session>\live\<package>` only.
- **Corpus:** 629 files (`docs/known-issues.md`, `docs/evidence/*`, `docs/M11-priorities.md`, `docs/current-state.md`, `README-AI`), naming 118 package ids, 168 timestamps and 10,514 hex tokens of 8 or more digits.
- **Re-checks before each delete:** the path form, a date before 20261125, no reparse point in the chain, and a byte count equal to the plan.
- **Owner text:** none of the deleted packages' `report.txt` files has an answer under the four questions.
- **Wider search:** `28f86ba1`, `20261117T11*` and the package process id were also searched in all of `docs/`, `docs/backlog`, `README-AI` and the text files under `private\` (outside `p1`, `_archive`, `evidence`, `tools` and the SDK trees). They occur only in the round-9/10 storage records. The nearby 2026-11-17 session cited by KI-082/KI-083 is a different session and is kept.
- **Folders:** 1 `live` folder was left empty and removed. Session folders and `crash\`, `runtime\` and `xma-dump\` folders were not touched.

| Decision | Packages | Bytes |
|---|---|---|
| keep (a): named in the docs (66 by package id or timestamp, 540 only by a session prefix of 8+ hex) | 606 | 8,245,336,093 |
| keep (b): dated 2026-11-25 or later (all 6 such packages are also cited, so counted under (a)) | 0 | 0 |
| keep (c): newest of its profile | 5 | 65,222,129 |
| keep (d): crash | all `crash\` folders, outside `live`, not touched | not counted |
| keep (e): unclassifiable (`.partial` package names, profile 5b71, October) | 19 | 102,058,555 |
| **deleted** | **29** | **359,486,987** |

**Deleted:** profile 68e5, one session, 29 packages, all from 2026-11-17 between 11:04 and 11:10 UTC. Round 10 kept them under (b).

**Size:** the `diagnostics` folders went from 9,890,501,227 bytes (9.21 GiB, 659 live packages) to 9,531,014,240 bytes (8.88 GiB, 630).

**Tighter rule, dry count only (nothing acted on).** Of the 653 packages dated before 2026-11-25, 540 are kept only because their session is cited. Under the proposed tighter rule, a cited session is kept only when a package is named, or when the citing KI row is Open.
- Read strictly (the session prefix must appear in a `docs/known-issues.md` row whose status starts with "Open"; 38 such rows), the rule would also free **483 packages, 6,337,343,419 bytes (5.90 GiB)**, and keep 53 packages cited by Open rows and 3 newest-of-profile.
- A lenient reading also counts citations in the 38 evidence files linked from Open KI rows. It keeps 62 more packages and frees **421 packages, 5,644,978,243 bytes (5.26 GiB)**.
- The figures are larger than round 10's (289 packages, 3.54 GiB) because 29 more days of packages left the window and the prefix search here also counts 9-32 hex prefixes; neither number has been acted on.

This report deliberately names no kept session ids, so that it cannot itself become a citation that keeps them under (a).

## 6. Dry count only: `private\_archive` and `private\evidence`
**`_archive`: 27,440,372,046 bytes (25.56 GiB).**

| Group | GiB | Main content |
|---|---|---|
| `sdk` | 9.45 | owner SDK installs and pdbs l80-l120; `sdk-rb32-s` 1.51, `sdk-l18-s` 0.48, `sdk-fork-m8` 0.18 and small clock/witness SDKs (Oct) |
| `candidates` | 7.59 | owner candidates l1-l121 (about 0.13 GiB per build from l66 on: `-internal` + `-int-input`), volunteer folders |
| `m7-m8` | 3.66 | `timebox-20261025-1` 2.26, `bundles` 0.69, `host-arcade-swap-binding-20261024-1` 0.56, `s1`/`s2` |
| `misc` | 2.96 | M8 test trees (`ki047-ab` 0.26, arcade/motion capture tests 0.15-0.23, ...), checklists |
| `builds` | 1.85 | M8 host builds, mostly `host-arcade-clock` 0.53 and `host-arcade-history` 0.51 (Oct) |
| `work-logs`, `scripts` | 0.04 | small text |

**What deleting archived internal owner builds older than l117 would free:** 12,239,938,738 bytes (**11.40 GiB**).
- `candidates`: 199 items, 6.00 GiB. These are 51 `-internal` folders (2.76 GiB; each holds an expired V1 ticket), 63 `-int-input` folders (3.23 GiB), 49 `-arms` folders and 35 `SHA256SUMS` files, for l34-l116, dated 2026-10-28 to 11-19.
- `sdk`: 28 items, 5.40 GiB. These are the `-sdk-install` and `-sdk-o` folders of l82, l92, l97, l100, l101, l105, l107-l110, l112-l114 and l116, plus `l80-sdk-o`.
- Suggested form: delete the binaries and keep the `candidate-receipt.json`, `SHA256SUMS` and `mcla-build.manifest` files (a few MB), which docs cite by hash.
- Caveats: `l116-sdk-*` is a separate build of `d889a16`, the published v0.20.0.12 commit; the published l117v build keeps its own `l117v-sdk-install` / `-sdk-o` in the root. No pdb of a published volunteer build is in this set.

**Stays under any such decision:**
- internal l117-l121 in `_archive` (2.12 GiB: candidates 0.54, SDK 1.58);
- volunteer and published lineage (`l38`-`l56` volunteer folders, `l65-*`, `l81-*`, vol-inputs and logs: 0.14 GiB);
- owner and evidence items (0.2 MB).
The M7/M8-era `other` items (11.89 GiB: `m7-m8`, `builds`, `misc`, `sdk-rb32-s` and others) are a separate owner call.

**`private\evidence`: 16.40 GiB in 195 subfolders.**
- By newest file: August 4.58 GiB (76 folders), September 0.67 GiB (5) and October 11.15 GiB (113). Nothing is newer than October.
- `M8-001` alone is 9.67 GiB (273 subfolders, 7.68 GiB of `.bmp` frames, 1.27 GiB of JSON, 0.13 GiB of `.sav` saves). The largest are `delta-time-candidate-20260912` 0.89 and `game-*-20261013..15` 0.27-0.29 each.
- Next are `M4-013` 0.90, `M5-003` 0.85, `M8-vinyl-repro-20261011` 0.63 and `M6-014` 0.58.
- It holds closed-milestone raw evidence, so it should move off C: rather than be deleted. The saves inside must be preserved.

## 7. Report only
**Free space on C:**

| Point | Bytes | GiB |
|---|---|---|
| Start of the round (first reading) | about 32,430,000,000 | 30.21 |
| Before (at the before-inventory) | 31,949,000,704 | 29.75 |
| After | 34,180,435,968 | 31.83 |

The deletes freed 882,870,136 bytes (0.82 GiB): the worktree 0.49 and the diagnostics 0.33. The moves (965,188,954 bytes) were same-volume and freed nothing. The rest of the measured change is other disk activity. Free space was 38.44 GiB after round 10. `private\` top-level totals and Temp were flat since then (`_archive` 24.66 GiB and `evidence` 16.40 GiB before this round), and diagnostics grew by 0.11 GiB, so about 8.7 GiB was again consumed outside the project.

**The 15 largest items in `private\` after the round:**

| Item | GiB | Item | GiB |
|---|---|---|---|
| `_archive` | 25.56 | `bundles` | 0.47 |
| `evidence` | 16.40 | `owner-l100-20261114` | 0.39 |
| `p1` | 6.26 | `l121-sdk-o` | 0.32 |
| `tools` | 2.21 | `l120v-sdk-o` | 0.32 |
| `l39-sdk-src` | 1.55 | `l117v-sdk-o` | 0.31 |
| `owner-l120-20261122` | 0.49 | `l81-sdk-o` | 0.30 |
| `l121-sdk-wt` | 0.49 | | |
| `l120v-sdk-wt` | 0.49 | | |
| `l81-sdk-wt` | 0.48 | | |

`private\` has 241 top-level entries now; it had 369 before.

## Lost raw replay / recovery limit
- **Groups 1-3:** nothing is lost. Everything is in `_archive`, and `MOVES-20261209.tsv` maps it back. `l120-sdk-wt` can be restored exactly with `git worktree add <path> mcla/m11-l120`; its submodule contents come from the pinned commits.
- **Group 4:** nothing; the folders were already empty.
- **Diagnostics:** the 29 packages cannot be recovered. They held frame captures, log tails, state, save metadata and save copies. None is cited anywhere in `docs/` or README-AI. The record keeps their file lists, sizes and hashes.
- **Before this round (Storage Sense, 2026-12-06):** the scratch scripts and overlays listed in the finding above. They are not recoverable from this machine.

## For the owner / primary
1. **Archived internal builds older than l117:** delete them (11.40 GiB, keeping receipts and manifests) or move them off C:.
2. **The tighter diagnostics rule:** would free 5.90 GiB strict or 5.26 GiB lenient.
3. **M7/M8-era archive items (11.89 GiB) and `private\evidence` (16.40 GiB, `M8-001` 9.67):** move off C:, or delete selectively.
4. **Still pending:** `l121-sdk-o` (archive when l121 is superseded), `l117v-volunteer-oldguide`, and about 8.7 GiB consumed outside the project since round 10 (worth a look with a disk-usage tool).
5. **Storage Sense:** exclude `%LocalAppData%\Temp\claude` from its cleanup, or keep every reusable script under `private\`.
6. **Doc pointers to update (not edited here):**
   - `docs/current-state.md` cites `private/l120-DECK-CHECKLIST.txt` and `private/l120-CHECKLIST.txt` (lines 15, 103 and 154);
   - `private/l121-CHECKLIST.txt` line 86 cites `private\l120-CHECKLIST.txt`.
   Both files are now in `private/_archive/misc/`. `private/README-current.txt` was refreshed to the disk state after this round.
