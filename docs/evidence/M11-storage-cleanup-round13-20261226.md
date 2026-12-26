# Storage cleanup round 13 (2026-12-26)

Owner word 2026-12-26 (verbatim sense): the archive of old builds is not needed; keep the current save, the
diagnostics may be deleted; the session copies are not needed. Before the round the non-closed known issues were
filed on GitHub and sanitized diagnostics uploaded as release assets (see [github-tracker.md](../github-tracker.md)).

| Group | Paths | Deleted |
|---|---|---|
| F10 diagnostics | `C:\BDU\MCLA-Saves\MCLA-<profile>\diagnostics` (all 15 profiles that had one) | 7.60 GiB |
| Owner session copies | `private/owner-deck-20261030`, `-20261101`, `-20261103`, `-20261103b`, `-20261122`, `private/owner-l86` ... `owner-l121`, `private/owner-screens-20261105-album` | 2.97 GiB |
| Archive of old builds | `private/_archive/builds`, `candidates`, `sdk`, `m7-m8`, every folder under `misc` | 9.30 GiB |
| Local copies of uploaded assets | `private/github-tracker-20261226/evidence`, `png-cache` | 1.77 GiB |

Total 21.56 GiB in 450 roots, 112,488 files; C: free 19.3 -> 41.1 GiB. No root was skipped; no leftovers.

Record: `private/storage-maintenance-20261226/record-round13.tsv` (root, relative path, size, SHA-256, reason for
every deleted file), log `round13.log`, script `round13.py` (refuses reparse points in ancestors and trees, waits
while the game runs).

Kept on purpose: every profile's `user`, `backups`, `sessions`, `metadata`, `logs`, `cache` (save lineage untouched);
`private/owner-deck-20261106-saves` (save data); `private/owner-hwinfo-*`; `private/owner-python-*`;
`private/_archive/receipts`, `scripts`, `work-logs`, `MOVES-*.tsv` and the loose files of `misc` (checklists);
`private/p1`, `private/bundles`, `private/l12`, `private/l39-sdk-src`; two cockpit clips of the l121 session moved to
`private/kept-clips-20261226` (only pictures for KI-093, KI-094, KI-096).

Recovery limits (lost raw replay): all local F10 packages and crash packages, including save copies and process
dumps (155 dumps); what survives is the sanitized set in the `evidence-KI-nnn` releases (39 bugs; for KI-085 also the
crash minidump and journal) and the derived reports. The owner session copies held launch receipts, save snapshots
and three screen recordings (l107 tile seam, two l120 minimap clips) that were not uploaded: gone. Archived internal
builds, SDK installs and M7/M8 raw captures are gone; identities remain in `private/_archive/receipts`. Paths under
`C:\BDU\MCLA-Saves\...\diagnostics`, `private/owner-*` and `private/_archive/{builds,candidates,sdk,m7-m8,misc/*}`
quoted in older reports and in the GitHub issue tables no longer exist.

Primary check after the round: 16 profile folders list their save parts; `private/p1`, `bundles`, `l12` listed intact.
