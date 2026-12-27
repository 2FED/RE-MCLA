# Metadata export engineering and l8 candidate

October 11, 2026. M8-018 now has a local, explicit live-F10 metadata exporter
integrated into the launcher. Native policy, filesystem, controller and UI gates
pass. Visible owner interaction and eligible volunteer delivery remain open;
M8-018 is not closed or committed. No real game ran for this export work.

## Privacy and source binding

The selected managed profile supplies one explicitly selected completed session
and live package. Only validated scalar fields are projected into `report.json`;
`EXPORT-COMPLETE.txt` contains its SHA256 and byte count. Images, logs, dumps,
saves, snapshots, local paths, profile/session IDs, timestamps and free-form
source strings are excluded. CPU/driver data stay unavailable, and historical
settings are never replaced with current launcher drafts. Native crashes are
unsupported, not mislabeled as successful exports.

Preview pins the consumed metadata and profile writer lock. Confirmation binds
the source bytes, preview and fresh destination. Saved and unsaved build/game
roots, every registered profile and launcher settings are protected. Output uses
exclusive creation, flush/readback and an exact two-file inventory; partial
output is preserved on failure. Nothing uploads. Local directory provenance is
not authenticated source attribution; the cooperative-filesystem race boundary
is documented in the [operator procedure](../diagnostic-metadata-export.md).

Controller source-path admission now uses exact handle-canonical casing. A
case-sensitive sibling cannot be selected and rebound to another profile.
The UI callback bridge retains its backend and checks owner identity across
reentrant callbacks; an owner destroyed during Prepare still releases the
returned plan. Cancel and export do not persist or discard unsaved Setup paths.

## Regression and native verification

All final suites below passed with zero failures:

| Suite | Checks |
| --- | ---: |
| Metadata projection | 453 |
| Native export | 105 |
| Export dialog | 249 |
| Controller and fake child | 213 |
| Main UI including export bridge | 934 |
| Capability policy / preferences | 112 / 1064 |
| Profile policy / library codec | 117 / 315 |
| Filesystem / store / build / game | 76 / 125 / 109 / 70 |
| Snapshot / import policy / production import / process | 26 / 72 / 31 / 41 |
| Staging / exact l8 read-only preflight | 63 / 16 |

Seven symlink/reparse cases returned Windows1314 and remain SKIP. AST scan and
all three rule fixtures pass. No inaccessible branch is promoted to PASS.

The first policy run failed in a malformed test fixture before the parser was
called: its Freeze helper indexed a deliberately non-array artifacts value.
CDB and a bounded case/stage diagnostic identified that fixture error. Freeze
now modifies only an existing valid state descriptor; malformed inputs reach
the production parser unchanged. The final453 checks pass.

Independent UI review caught an implicit-confirmation defect after BS_NOTIFY
was added for keyboard focus reveal. BN_KILLFOCUS was being dispatched as a
button action. The real hidden-dialog regression went RED with seven action/
state failures; the handler now accepts only explicit click/default commands.
A separate compact-layout test exposed two pixels of unnecessary overflow.
Allowing the scrollable preview to contract to64 DIP fixes that layout without
reducing font size or hiding buttons. Final249/0 includes both regressions,
120–240 DPI, negative monitor coordinates, overflow and keyboard reachability.
The actual main-window bridge test checks a simulated held plan is released by
exactly one post-Prepare cancellation after synchronous owner destruction.

Primary and independent visual reviews inspected the hidden native120-DPI
Play/export renders. Labels, explanations, preview and buttons fit without
overlap. The renderer cannot paint all single-line EDIT/combo values while
hidden; native text assertions cover those separately. These are not screenshots
of the desktop or visible owner acceptance. Private images:
`private/evidence/m8-export-dialog-20261011.png` and
`private/evidence/m8-export-play-20261011.png`.

Final preserved TEMP fixtures include:

- export `mcla-diagnostic-export-test-5d3cf767ece0ba71c00787191db90122`;
- controller `mcla-controller-test-6d4c9c2422efc86e0536d890e0a00c10`;
- staging `MclaStagingTest-442591ad07e94967b94256c5b33916c2`;
- read-only preflight `mcla-host-probe-796299bb3e6a97433d2e938b12d5704b`.

## Historical F10 preview

The production CLI previewed the owner's existing2160p F10 metadata without
creating output. Its1104-byte projected report SHA256 is
`D5C4C3AD66B1E2BAFD8EDB17124BAE1FAC1E0DEF3B1C05FB44FA386916D07318`.
It correctly distinguishes requested windowed launch from fullscreen at capture,
1920x1080 logical versus3840x2160 physical window dimensions, and unavailable
legacy capability metadata. No render-quality or FPS claim follows.

MAIN's six user files and the existing preferences file were hashed before and
after export work and remain identical. The old l7 launcher is also unchanged.

## Candidate and remaining acceptance

Private candidate `private/l8/MCLA-Launcher.exe` SHA256:
`569CA101023BB9B4F93D195C548C19DA0D0B6B97B3F8499DBDFD911BD3F41029`.
All17 receipt entries plus the receipt itself verify, with no extra files.
It adds stock capability metadata and explicit report export; game/renderer
binaries are unchanged from l7. No new game data, profile, settings or report is
bundled. Existing signed expiry is copied unchanged, not renewed by staging.

- Host `9195117A71A69F42B505838447C350EB8B0A6A2CC9FA14C535DCB0630240AAEE`.
- Build `9C6BEA718046F1B22D7FB9C4BEB8E03CC52DD3F466CCFB926CC585059F580BAA`.
- Ticket `6C2FA6EAE358A2167ADA346B8E424BFC179957F072EC500CA800CFB5F360325A`.

Only local candidate engineering is GO. A short visible dialog/Cancel/export
check is pending; accepted l7 driving, resolution and save tests need no repeat.
The existing staged host is not externally eligible merely because game assets
are absent. Content/legal delivery gates and independent tester smoke remain
mandatory. No distribution, task closure, version bump, source push or renderer
fix is claimed. KI-032/KI-033 remain open.
