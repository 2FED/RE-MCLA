# Storage cleanup round 14 (2026-12-27)

Owner word 2026-12-27: the Deck save copy is not needed; HWiNFO logs and the like are not needed (every
investigation measures on one build anyway); old evidence can be dropped; SDK trees and builds too. Follows
[round 13](M11-storage-cleanup-round13-20261226.md).

| Group | Paths | Deleted |
|---|---|---|
| Old raw evidence M2-M8 | `private/evidence` (whole folder, 20,562 files) | 9.82 GiB |
| SDK trees and builds | `private/l81-sdk-wt`, `l120v-sdk-wt`, `l121-sdk-wt`, `l122-sdk-src`, `l123-sdk-src`, `l122-sdk-b`, `l123-sdk-b`, `l81/l117v/l120v/l121/l122/l123-sdk-o`, `l81/l117v/l120v/l121/l122-sdk-install` | 5.58 GiB |
| Deck save copy | `private/owner-deck-20261106-saves` | 0.02 GiB |
| HWiNFO / proc-sampler logs | `private/owner-hwinfo-20261106`, `-07`, `-13`, `-14`, `-15` | 0.01 GiB |

Total 15.43 GiB; C: free 39.7 -> 55.3 GiB (rounds 13 and 14 together: 37 GiB). Record:
`private/storage-maintenance-20261227/record-round14.tsv` (path, size, SHA-256, reason per file), `round14.log`,
`round14.py`.

Checks before deleting: no SDK tree had uncommitted changes; the commits of the removed trees (`2aff82e`, `aadda84`,
`b7cc959`, `ef58570`, `75dc2d5`) are on branches of `private/l39-sdk-src`, which still holds all 56 branches; its
stale worktree entries were pruned. `private/evidence` contained one reparse point, a deliberately broken file
symlink of a test fixture (`M8-001/.../path-fixtures/broken-final.json` -> an absent file inside the same tree);
only the link was removed, then the tree.

Kept on purpose: `private/l39-sdk-src`; `private/l67-sdk-install` and `private/l123-sdk-install` because the CMake
caches of `private/gate-host-build` and `private/l123-host-build` point at them; host build trees; `private/l123-*`
owner build, arms and recipes; `private/owner-python-*`; HWiNFO's own folder outside the project.

Recovery limits: the raw evidence of M2-M8 (logs, captures, shader caches, fixtures, the l47 input kept for KI-022)
is gone; the reports under docs/evidence remain and still quote `private/evidence/...` paths. Any SDK build has to
be rebuilt from `private/l39-sdk-src` with the recipes in `private/l123-recipes`; the published volunteer packages
`private/l117v-volunteer*` and the staged `l120v` inputs are untouched but their SDK installs are gone.
