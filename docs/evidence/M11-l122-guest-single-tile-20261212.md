# M11 l122 (2026-12-12): the 1280x720 2x scene in ONE tile, guest side (host transcription of BeginTiledRendering, EDRAM placement trace)

**Headline.** A default-off owner key `guest_single_tile` (host init-only bool
`mcla_guest_single_tile`) makes the scene pass that is handed 2 samples run a **host transcription** of
BeginTiledRendering `sub_8217A470` instead of the original. The transcription is the generated
function line for line with ONE change: at 0x8217A688 the immediate budget of 1024 EDRAM tiles
(`rlwinm r5,r11,10,0,21`) becomes 1472, but only for 1280x720, 2 samples, rows mode, overlap 0.
That gives one tile of 736 rows on a 1280x736 surface: 1472 EDRAM tiles of depth plus 1472 of
colour. The host refuses the key, and writes one `MCLA_GTILE1` line saying so, unless the SDK's
extended-EDRAM cvar (constant `kExtendedEdramCvar = "gpu_edram_extended"`) is on.

The trace of the surface factory finds **no guest code that masks an EDRAM base to 11 bits or rejects
a base or extent above 2048** on the tile-surface path. The bases are masked to 12 bits. The only
2048 check is on the allocator path, which these surfaces bypass. So no further guest override is
needed; the blocker is entirely the SDK's EDRAM model.

**Status.** Code, a new unit test and this note only. **Nothing was compiled, no test was run, and
nothing was launched.** There is no physical PASS. Spark was not used: this was deterministic static
reading and a mechanical transcription; the one model-assisted part was the read-only trace in
section 3, which a Claude subagent did and which was spot-checked against the generated code.

**Licence.** Everything comes from our own recompiled guest code (`generated/default`, read only),
our earlier RE ([l107](M11-l107-guest-tiling-and-msaa-20261117.md),
[l118](M11-l118-guest-single-tile-20261120.md)) and our SDK. The hook point 0x8217A700 and the
"single tile" idea are facts already recorded from the research note. No third-party code was
opened.

## 1. Mechanism

- `REX_EXTERN(sub_8217A470)` (`src/mcla_guest_tiling.cpp`, since l107) still decides the caller
  from `ctx.lr` and applies the l107/l109 sample-count controls. Then:
  - if `UseHostBegin(guard, where == scene, count)` holds (guard active, scene caller, count == 2),
    it calls `MclaGuestBeginTiledHost(ctx, base, true, budget)` (`src/mcla_guest_single_tile.cpp`);
  - otherwise it calls the original `__imp__sub_8217A470`, exactly as before.
- Callers the key never affects:
  - the shadow/depth collector (`li r6,4`, or 2 with `collector_2x`, return 0x825F494C);
  - the SD pass (return 0x822E543C);
  - the paused 4x scene (+393, or the pending request): r6 = 4.
  - **Exception:** with `guest_msaa_scene_2x`, the paused frames are lowered to 2 and become one
    tile too. That is consistent: the surfaces follow the count.
- The transcription itself only raises the budget when `RowsBudget(true, r18, r28, r25, r27)`
  returns 1472, that is samples 2, width 1280, height 720, overlap 0. Rows mode is implied because
  the change sits in the rows branch; the column branch at 0x8217A600 keeps its shift unchanged. For
  any other surface the scene might hand it, budget 1024 runs the original expression, so the
  function is the original.
- **The key off is the stock path, argued:**
  - `SingleTileGuard()` returns `kOff` without touching any SDK cvar.
  - `UseHostBegin` is false, so `__imp__sub_8217A470` runs as in l121.
  - `budget` stays 1024, so `GameTileRule(..., budget)` is the l107 rule (the default argument).
  - `o.budget = 0`, so `MCLA_GTILE` is the l107 line byte for byte. The test pins this.
  - The F10 JSON gets no `single_tile` block, and no `MCLA_GTILE1` line is written.
  - The cost is one static-local read per call.

## 2. The transcription, block by block (`src/mcla_guest_single_tile.cpp`)

The body is copied from `generated/default/mcla_recomp.2.cpp` (DEFINE_REX_FUNC(sub_8217A470),
lines 43200-44114 at the M11 codegen), from `REX_FUNC_PROLOGUE(0x8217A470);` to `return;`. It
includes the `__savegprlr_14` / `__restgprlr_14` frame, the compiler trap checks and every direct and
indirect call. `//@` lines are our annotations; the test skips them.

| guest range | block | changed |
|---|---|---|
| 0x8217A470-0x8217A4EC | prologue (r14-r31 + LR, f31, frame 368); r17 = wrapper, r18 = samples, r31 = flags, r27 = overlap, 396(r1) = r4, 404(r1) = r5; 7 clear words to 0x827D4330, or default depth f31 / colour 0xFF000000 / stencil 0 | no |
| 0x8217A4F0-0x8217A550 | r20 = 0x82839258, flags -> +296, r16 = 0x827D430C; size from wrapper vtable +24 / +28, format +60 | no |
| 0x8217A554-0x8217A5AC | null wrapper: size from 0x827D426C/70 or 0x827D4274/78; format 2 or 5 (word 0x82839550) | no |
| 0x8217A5B0-0x8217A5E8 | EDRAM tile 80x16 / 80x8 / 40x8 | no |
| 0x8217A5EC-0x8217A67C | column rule (shift at 0x8217A600) | no |
| 0x8217A680-0x8217A6FC | row rule; **0x8217A688 `rlwinm r5,r11,10,0,21` -> r5 = r11 x RowsBudget(...)**, with the original expression kept verbatim for budget 1024 | **one line** |
| 0x8217A700-0x8217A720 | surface r24 = padded width, r26 = (rows + 31) & ~31 (not clamped to the height) | no |
| 0x8217A724-0x8217A7A8 | 8-slot cache (+384 colour, +416 depth, samples at 0x827D4284 + 4i); key = samples, width, height, format | no |
| 0x8217A7AC-0x8217A860 | factory at [0x82839D70] vtable +56: **depth first** (type 2) -> +416, then **colour** (type 3, +180 = the depth surface) -> +384 | no |
| 0x8217A864-0x8217A878 | slot >= 8: `sub_821BD618(0x820092B0, 8)` | no |
| 0x8217A87C-0x8217A918 | +448 / +452; rectangles at 0x82839258 | no |
| 0x8217A91C-0x8217AA30 | `sub_82415D78`, `sub_82183C40`, vtable +60(colour, depth), clear colour to floats, size -> 0x827D426C/70 | no |
| 0x8217AA34-0x8217AA88 | tiling flags; clear Z (1 - z when [0x827D42AC] == 0x1A220197) | no |
| 0x8217AA8C-0x8217AAB8 | `sub_8241BE78(device, flags, count, rects, ...)`, `sub_82416540`, epilogue | no |

The new test compares the transcription with the generated function line by line, after trimming
leading whitespace, and allows exactly one replaced line: the shift, located by the four lines and
the label before it. A codegen rerun that changes the function therefore fails the test. A Python
emulation of that comparison was run on the two text files (negligible CPU): **914 lines equal, 1
replaced, 0 differences**.

**Alternative not taken: a mid-asm hook.** A `[[midasm_hook]]` in `config/mcla_functions.toml` before
0x8217A68C could rewrite r5 with `registers = ["r5", "r11", "r18", "r25", "r27", "r28"]`. It would
know the caller from a thread-local flag set by the `REX_EXTERN` wrapper, because LR is gone by
then. This is smaller, but it needs a codegen rerun of the whole project and a regenerated TU2.
Nothing in this task could be regenerated.

## 3. The factory and the EDRAM bases (questions B)

The trace was done read-only by a subagent; the primary checked the key instructions (TU3 lines
9335-9395 and TU27 2185-2215).

**Corrections to l118 section 1:**
- The type-2 call creates the **depth** surface; the type-3 call creates the **colour** surface,
  placed after the depth (block +20 = the depth surface).
- The word at block +32 is 0x828393D4, not 0x828394D4.
- At 1x the surface is 1280x1024 (16 x 64 = 1024 tiles), not 736: the surface height is the row
  count, not clamped to the image height.

**The factory chain:**
- [0x82839D70] is written by `sub_82186110` (vtable 0x8200A3B4; constructor `sub_82185D80`).
- The factory is `sub_82186070`, which calls `sub_82185648` (r5 = type, r6 = width, r7 = height,
  r8 = 32, r9 = parameter block).
- Identification is **likely**: the vtable data is not in the text sources.

**Base of the depth surface** (0x82185808..):
- Code: `lwz r11,-27812(r11)` ([0x8283935C], the default depth-stencil surface made at 0x82178540
  through the allocator), `lwz r10,28(r11)`, `clrlwi r8,r10,20`.
- Result: depth base = B = default depth base & 0xFFF.

**Base of the colour surface** (0x821857E0..):
- Code: `lwz r10,68(r11)`, `lwz r11,44(r10)` (bytes), `lwz r10,28(r10)`, `addi r28,r11,5119`,
  `clrlwi r11,r10,20`, `divwu r10,r28,r8 (5120)`, `add r8,r10,r11`.
- Result: colour base = B + ceil(depth bytes / 5120) = **B + 1472**.

**Size** (`sub_8240F238`): tiles = ceil(W/80)·80 × ((H'+15)&~15) × bpp / 5120, with H' = 2H at 2x.
For 1280x736 at 2x that is 1280 × 1472 × 4 / 5120 = 1472.

**Masks and 2048 checks:**
- Every base mask on the path is 12 bits (`clrlwi ...,20`): in the factory, and at 0x82410B2C /
  0x82410BC4 in `sub_82410970`.
- The surfaces pass an explicit placement block (r7 = r1+112), so `sub_82410D70` skips the
  allocator and its `cmplwi cr6,r11,2048` at 0x82410E38.
- There is no 11-bit mask and no 0x800 compare on this path.
- The tiling begin `sub_8241BE78`, predication `sub_8241BD08`, tiling end `sub_8241C308` and resolve
  `sub_82420BA8` never touch EDRAM bases. The 11-bit masks in the resolve (0x82420C84) apply to the
  destination texture's 3D dimension word.

**Register words** (`sub_82410970`; copied whole into the device shadow at dev+10368 = 0x2000
onward by `sub_82416670` / `sub_824165E0` / `sub_824169D0`, emitted verbatim by `sub_82423548`).
Bits 11 and 12 of the bases survive:

| register | one 2x tile (1280x736) | stock 2x (1280x512) |
|---|---|---|
| RB_SURFACE_INFO (0x2000) | 0x14010500 (pitch 1280, msaa 2x, hiz pitch 1280) | 0x14010500 |
| RB_DEPTH_INFO (0x2002) | B \| (D24FS8 ? 0x10000 : 0); with B = 0: 0x00000000 or 0x00010000 | the same |
| RB_COLOR_INFO (0x2001) | (B + 0x5C0) \| fmt << 16 \| exp_bias << 20 | (B + 0x400) \| ... |

- Extent: depth occupies [B, B + 1472) and colour [B + 1472, B + 2944).
- With B = 0 the colour base 0x5C0 has bit 11 clear, so even our SDK's 11-bit split reads it right.
  The overrun is only in the **extent**: tiles 2048-2943.
- If B were above 575, the colour base would have bit 11 set; above 1152 the end would pass 4096.
- B is not traced; it is likely 0, because the stock 1024 + 1024 layout fits only for B = 0.
- `sub_8241BE78` with count 1 and [0, 0, 1280, 720]:
  - It records the extent 1280 x 720 (dev+13180 / +13184) and keeps hiz pitch 1280.
  - When flags bit 0 is clear, it clears through `sub_824194C0` over the rectangle.
  - It sets no window offset; offsets are applied per tile by the resolves at the end.

**Verdict.** No additional guest override is needed. The SDK must accept a depth surface at base B
(0) and a colour surface at B + 1472 (0x5C0), both pitch 1280 at 2x, spanning up to tile 2943. That
means EDRAM ownership, transfers, resolves of [0, 0, 1280, 720] from a 736-row surface, and clears
beyond tile 2047 must not wrap at 2048. Hi-Z: 40 x 92 = 3680 Hi-Z tiles (stock 2560); not checked
against any capacity.

## 4. Consumers re-audited for one 736-row tile

| consumer | with one tile |
|---|---|
| EndTiledRendering `sub_8217B430` / D3D end `sub_8241C308` | one predication `3`, one depth and one colour resolve of [0, 0, 1280, 720] from the 1280x736 surfaces; count reset to -1. This is the same shape as the game's own 1x / 960x540 2x path |
| `sub_82178F70` (per-tile resolve), `sub_82178F38` (getter), `sub_82179C20`, `sub_8217B7B0` | iterate over count = 1 |
| tile surface cache | a new key (2, 1280, 736, format): one extra slot, created once. The stock scene slot (1280x512) is never created while the key is active. The shadow collector, SD pass and paused 4x keep their own slots (at most 4 of 8 in use) |
| scene targets +396 / +400 / +404, render state 15, collector display depth | depend on +384, not the tile count: unchanged |
| the 16 bytes past the first rectangle | not written (the loop runs once), as in the 1x path |

## 5. Key, guard and lines

- **Key:** `guest_single_tile` -> `mcla_guest_single_tile=true` (Phase::kStartup, host init-only
  bool, default false; `=false` writes nothing; no conflict pair). It is listed in
  `kNeverWrittenCvars`.
- **The arm must also set the SDK's extended-EDRAM key.** `kExtendedEdramCvar` in
  `src/mcla_guest_single_tile.h` is the ONE place to align with the SDK's final name. The value is
  accepted as `true`, `1` or `extended`, the last in case the SDK follows Canary's string cvar.
- **Guard line**, once at the first BeginTiledRendering call, only when the key is set:
  `MCLA_GTILE1 v=1 key=guest_single_tile requested=1 sdk_cvar=gpu_edram_extended registered=1
  sdk_value=true active=1 result=active budget=1472`. Refusals read `result=refused_sdk_cvar_missing`
  or `result=refused_sdk_cvar_off` with `budget=1024`.
- **`MCLA_GTILE`** while active gets the suffix ` single_tile=<0|1> budget=<n>`. The expected scene
  line is `... tiles=1 msaa=2 surface=1280x720 ... tile_span=720 rule_tiles=1 rule_ok=1 calls=N
  single_tile=1 budget=1472`.
- **F10** `guest_tiling` gains `"single_tile": {"guard", "host_begin_calls", "raised_calls"}` when
  the key is set.

## 6. Tests (`tests/mcla_guest_single_tile_test.cpp`, new; never compiled or run)

- The rule table: 1x (1 tile, 1024 rows, 1024 EDRAM tiles), 2x (2 tiles, 512 + 208), 4x (3 tiles),
  and 2x at budget 1472 (1 tile, 736 rows, 1280x736, 1472 + 1472 = 2944 tiles, within the 12-bit
  field).
- 1472 is the minimal budget (1471 gives 704 rows, two tiles; 1536 gives 768).
- `Rows` agrees with `GameTileRule(..., budget)`.
- `RowsBudget` raises only for (on, 2, 1280, 720, 0).
- The guard table, names, SDK value parsing and `UseHostBegin` (only the scene with 2 samples while
  active); the exact guard lines.
- `MCLA_GTILE` unchanged with the key off; the suffix when active; the F10 block.
- **The transcription against the generated function** (section 2), plus generated facts: tile size,
  row rule and count store, unclamped surface, depth-then-colour creation through vtable +56, row
  rectangles, and the D3D begin.

## 7. Build integration the primary must add (nothing was edited outside the allowed files)

**`CMakeLists.txt`:**

1. In the game executable sources, after `src/mcla_guest_tiling.cpp` (line 292), add
   `src/mcla_guest_single_tile.cpp`.
2. In the `foreach(m9_hook_test IN ITEMS ...)` list (line 71), add `guest_single_tile`.
3. Next to the `mcla_guest_tiling_test` definitions (line 117), add:

```cmake
    # l122: the single-tile test compares the host transcription of
    # sub_8217A470 with the generated function line by line.
    target_compile_definitions(mcla_guest_single_tile_test PRIVATE
        MCLA_GST_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default"
        MCLA_GST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src")
```

4. Add the suite to the gate list.

**`tests/mcla_dev_overrides_test.cpp`** (188 keys):
- line 33: `187` -> `188` and the text;
- line 3010: the "last key" check -> `Key::kShmHotSpan) + 2`, or add an l122 block asserting
  `kGuestSingleTile` is last, kStartup, `mcla_guest_single_tile`, `true` / empty, in no pair;
- line 3541: add `key == Key::kGuestSingleTile` to the `mapped` list;
- `l83_false`: add `"guest_single_tile=false\n"`, so the l77-l80 full arms keep ValueCount == kKeyCount;
- the full-arm size check `full.size() < 5000`: the size becomes **5011 bytes**. Raise the bound
  (for example `< 5200`) and update the comments at 4327 / 5047.

**`tests/mcla_m10_defaults_test.cpp`:** `kNeverWrittenCvars.size() == 134` -> `135` (48
occurrences). Optionally add an l122 block like the l121 one at line 2076.

## 8. Not verified

- **Nothing compiled or run.** Possible compile nits:
  - the forward declaration `struct PPCContext;` in a pure header;
  - the transcription's labels and macros outside a generated TU (the same macros, from
    `mcla_init.h`).
- The SDK's extended EDRAM does not exist in this tree. Without it the key is refused. With it,
  every SDK site that wraps at 2048 (the l118 SDK note, section 1.2) must handle tiles up to 2943.
- B (the default depth-stencil base) is assumed 0, not traced. The format/gamma table data
  (0x8200A888, 0x82061A38), the value at 0x828393D4 and the tiling flags are not read.
- The factory identification is inferred (vtable data not in the sources).
- Hi-Z capacity for 3680 tiles is unknown.
- `sub_824194C0`, `sub_82416540`, `sub_82415D78`, `sub_82183C40` and the vtable +60 target are not
  traced.
- Visual and performance effects are unmeasured. The expectation is about half the scene draws at
  guest 1280x720 2x, as on the 1080p target's one-tile path.

## 9. l122 host loose ends (2026-12-12, follow-up agent)

Done by reading only: **nothing was compiled, configured or run.** Section 7's test edits are now
applied, plus the TAA probe key and the KI-097 export-policy cases.

- **New key `taa_probe`** (`src/mcla_dev_overrides.h`): `Key::kTaaProbe` (last), `kKeyCount`
  188 -> **189**, `{"taa_probe", Phase::kStartup, "mcla_taa_probe", "600", ""}`: `=true` writes 600
  (the init-only int32 `mcla_taa_probe`, range 0..1000000, `src/mcla_taa_probe.cpp:42`),
  `=false` writes nothing; no pair. It is documented in the header comment list.
  `src/mcla_m10_defaults.h`: `"mcla_taa_probe"` added to `kNeverWrittenCvars` (135 -> **136**,
  counted from the table).
- **`tests/mcla_dev_overrides_test.cpp`:** count 187 -> 189. The l121 "last key" check now says
  the l122 keys follow it. A new l122 block covers both keys (phase, cvar, texts, position, no
  pair, variants, arm parse, near misses). Both keys are in `mapped`, and `l83_false` gains
  `guest_single_tile=false` and `taa_probe=false`. Two older negatives,
  `!FindKey("guest_single_tile")` in the l107 and l118 blocks, would now fail; they check
  `!FindKey("mcla_guest_single_tile")` instead. Full CRLF arm (sum of `name=false\r\n` over the
  table): l121 4986 bytes, with guest_single_tile 5011, with both **5028**. So the old
  `< 5000` bound already failed after the single-tile key; it is now `< 5500`. The 8190-byte fill
  still fits.
- **`tests/mcla_m10_defaults_test.cpp`:** all 44 `kNeverWrittenCvars.size() == 134` -> `136`
  (section 7's "135, 48 occurrences" was stale). New `TestL122Keys` covers both keys (never
  written, `=false` writes nothing, no line wins over a default, arms touch no default).
- **`tests/mcla_diagnostic_export_policy_test.cpp`:** the fixture receipt with
  `AdapterReceiptLines` inserted after `adapter 1` (the launcher's exact format and order)
  projects, also with a capability record. A missing line, `adapter_luid` alone, or a duplicate
  is rejected. The report contains none of the identity keys or values, and `gpu_vendor` stays
  `NVIDIA`.
  **Decision: the KI-097 fields are not projected.** The LUID is a per-boot local id, and the
  PCI ids would narrow the GPU below the vendor the export keeps. `ProjectLiveMetadata` already
  reads only the listed fields, and the receipt is only a read-pinned input (not copied out), so
  the policy is unchanged. The values themselves are not format-checked (only bounded at 1024
  bytes), which is harmless while they are not projected.
- **Read-through review, no fix needed:**
  - `struct PPCContext;` matches the SDK (global struct, `rex/ppc/context.h:35`).
  - All four hooked functions are `DEFINE_REX_FUNC` (weak alias plus `__imp__`). Each has exactly
    one host override: `sub_8217A470` in guest_tiling, the other three in taa_probe.
  - Every call, `__savegprlr_14` / `__restgprlr_14`, `ppc_trap`, `REX_CALL_INDIRECT_FUNC` and the
    prologue in the transcription are declared in `generated/default/mcla_init.h`.
  - A text diff, run with the test's rule (trim; skip `//@`; the change block stands for the
    original line), finds the transcription identical to the generated body: 915 lines each.
  - The cvar API (`GetFlagInfo` / `->getter` / `GetFlagByName`), the namespaces
    (`mcla::launcher` in the controller and the Vulkan file) and the `vd::Adapter::luid` type all
    agree with `AdapterLuidBytes`.
  - The CMake wiring is complete. The gate discovers `*_test` targets itself, so section 7 step 4
    needs no list edit.
- **Open:** no dev-override key sets the SDK's `gpu_edram_extended`, so an overrides-file arm
  cannot activate `guest_single_tile` yet (it logs `refused_*`). Add one when the SDK name is
  final.
