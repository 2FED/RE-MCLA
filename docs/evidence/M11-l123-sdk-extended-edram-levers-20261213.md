# M11 l123: extended EDRAM without the l122 lever and VRAM cost

Date: 2026-12-13. SDK submodule `third_party/rexglue-sdk`, branch `mcla/m11-l122`, base `ef58570`.
The changes are uncommitted in the working tree.

**Status: implemented, not compiled, never run.** No C++ was compiled, no CMake configure, no
ctest, no shader compile, no game or launcher run. The owner was testing on the PC today. The
default-path shader bytecode `src/graphics/shaders/bytecode/d3d12_5_1` is untouched
(`git diff --quiet` on it is clean), and nothing under `src/ui` changed.

## Why

The 2026-12-13 owner runs (`docs/M11-priorities.md`, last entry) used guest 960x540 at scale 2.
Extended mode there cost about 20 fps:

| Measure | Standard | Extended (l122) |
|---|---|---|
| GPU busy per frame | 13.9 ms | 24.7 ms |
| Depth transfer samples per frame | 32.6 M | 108.8 M |
| Colour transfer samples per frame | 33.5 M | 50.7 M |
| VRAM | 4.8 GB | 6.4 GB |
| Hitch lines | 23 | 112 |

l122 caused this in two ways:

- It forced off the levers `transfer_elide` (l108), `extent_from_rect` / the draw-extent bound
  (l110), the deferred claims (l113/l114, which feed the l112 below audit) and `rt_update_memo2`
  (l118).
- It sized every host render target for 4096 tiles.

## 1. Levers: what assumed 2048, what changed, why standard mode is bit-identical

File:line refers to the post-change working tree under `third_party/rexglue-sdk`.

### l108 `d3d12_transfer_elide_full_overwrite` and `_verify`

- **What assumed 2048:** nothing. l122 said "the proof's tile ranges are 11-bit", but
  `transfer_elision.h` has no tile arithmetic.
  - The proof is a rectangle in the destination render target's pixels.
  - It is cut from the transfer rectangles, which `Transfer::GetRectangles` builds at the runtime
    tile count since l122.
  - `RestoreElidedTransfers` re-runs the same transfers.
- **Changed:**
  - `ElideActive` no longer returns false in extended mode (`d3d12/render_target_cache.cpp:1395-1398`).
  - The verify heap is created in both modes (`:572-579`).
  - The direct apply gate no longer checks `IsEdramExtended` (`:5735`).
- **Standard mode:** the removed conditions were always true there, so the code paths are unchanged.

### l110 `d3d12_draw_extent_from_rect` and `_verify`

- **What assumed 2048:** `draw_extent_rect.h` `ExtentTilesBeyond` hard-coded
  `kExtentEdramTiles = 2048` for the wrap of the verify's "tiles beyond the bound".
- **Changed:**
  - `ExtentTilesBeyond(start, end, base, length, tile_count = kExtentEdramTiles)`
    (`draw_extent_rect.h:190-215`). The caller passes `edram_tile_count()`
    (`d3d12/render_target_cache.cpp:5640`).
  - `ExtentActive` (`:1400-1403`) and the verify heap (`:603-606`) are no longer forced off.
  - `ComputeRectExtent` / `ExtentRowsFromBottom` are screen-space and were not touched.
- **Standard mode:** the default argument and the passed count are both 2048, so the arithmetic is
  unchanged. A test compares the default against an explicit 2048 over a grid of inputs.

### l112 below audit, l113 deferred claims, l114 deferred mode

**What assumed 2048 or 11-bit bases** (`extent_below_audit.h`):

- `ForEachPart` wrapped and split at `kBelowEdramTiles = 2048`.
- `MakeBelowKey` dropped base bit 11.
- `FormatBelowKey` printed `key & 0x7FF`.
- The resolve reader masked the source key with `0x03FFFFFF` (26 bits) and a base-only reader with
  `& 0x7FF`.

**Changed:**

- `ExtentBelowAudit` has a member `tile_count_`, default 2048, set by `SetTileCount` and kept by
  `Reset` (`:268-272`, `:614`). `ForEachPart` wraps at it (`:529-539`).
- `RenderTargetCache::ConfigureEdramTileCount` sets it (`cache.h:263-264`).
- `MakeBelowKey` puts base bit 11 at bit 26, which is where `RenderTargetKey` holds it since l122
  (`:122-137`).
- New `BelowKeyBase`, plus `MakeBelowBaseReader` for the base-only resolve reader with bit 11 at
  bit 26 (`:157-163`).
- The reader source mask is now `0x0FFFFFFF` (`:418-422`).
- `FormatBelowKey` prints the 12-bit base and a `t` suffix for a tall key (`:165-179`).
- `ExtentDeferredMode` is no longer forced to 0 (`d3d12/render_target_cache.cpp:1685-1688`).
- `GatherBelowPending` already used the runtime count; only its comment changed.

**Per-tile arrays:** none exist. The audit keeps a `std::map` of ranges, capped at 512 entries.

**Why standard mode is identical:**

- The tile count is 2048, so `ForEachPart` is unchanged.
- Bases are below 2048, so bit 26 is 0 and `MakeBelowKey` equals the l114 formula (tested over
  bases 0..2047).
- Sources built by `MakeBelowKey` have bits 26-27 at 0, so the wider mask changes no value.
- `MakeBelowBaseReader(base & 2047)` equals `reader | (base & 0x7FF)`.
- The kind mask (bits 19-25) is unchanged.
- Strings are unchanged: the suffix is empty and the base is the same. The existing
  `extent_below_audit_test.cpp` expectations still hold, by reading.

**Soundness of the deferred claims in extended mode:**

- A real range's clearer key is the raw key, including the tall bit, so a completion
  (`PerformBelowCompletions`) claims through the same host render target.
- Update chooses tall from `max(bounded, estimated)` length and clamps the estimated length the
  same way as the claimed one. So the clearer's render target covers the whole range it is owed.

### l118 `d3d12_rt_update_memo2`

- **What assumed 11 bits:** `ProjectRtUpdateInputs` kept only `color_base` / `depth_base`
  (11 bits).
- **Changed:**
  - `ProjectRtUpdateInputs(in, keep_base_bit_11 = false)` also copies `*_base_bit_11` when the flag
    is true (`rt_memo2.h:103-104`, `:148-150`, `:164-166`).
  - `CountRtInputCensus` takes the same flag (`:259-265`).
  - The command processor passes `IsEdramExtended()` (`command_processor.cpp:2724-2729`) and no
    longer forces memo2 off (`:2611-2614`).
- **Standard mode:** the flag is false, so the projection is the l118 one. Tested: the default
  equals false, and bit-11 differences are ignored.
- **Soundness with the l123 tall choice:**
  - The choice depends on the lengths, which come from the projected inputs.
  - It also depends on whether a tall render target of the surface exists. Creating or destroying a
    render target bumps the update epoch, which the hit condition compares, so equal projections
    still mean the same keys.
  - The l101 verify (`d3d12_rt_update_memo_verify`) still runs the full Update on hits.

### Levers left forced off

None. `EdramLeversForcedOff()` returns `"none"` in both modes
(`d3d12/render_target_cache.cpp:1384-1391`).

The trace refusal, the ROV refusal and the Vulkan refusal from l122 are unchanged. They are mode
refusals, not levers.

## 2. Host render-target height: tall on demand

### Design

This is the smallest sound variant of "size each RT only as tall as needed".

**The key.**

- New `RenderTargetKey::edram_tall` at bit 27 (`cache.h:314-321`), named
  `edram_ext::kRenderTargetKeyTallBit`.
- A tall key's host render target has `RenderTargetTileRows(pitch, 4096)` rows. Any other key has
  `RenderTargetTileRows(pitch, 2048)` rows, which is exactly the l121 standard render target.
- The new `GetRenderTargetHeight(key)` and `GetRenderTargetTileRows(pitch, msaa, tile_count)`
  (`cache.cpp:979-1018`) keep the guest and host clamps.
- The two-argument `GetRenderTargetHeight` stays the largest height. It is used for the Update
  estimate cap, the resolve-clear clipping and the Vulkan framebuffer.
- `CreateRenderTarget` sizes by key on D3D12 (`d3d12/render_target_cache.cpp:2835-2836`) and on
  Vulkan, where it is always standard (`vulkan/render_target_cache.cpp:2083-2084`).
- The stencil-uniform clip uses the key height (`d3d12/render_target_cache.cpp:6397`).

**Update** (`cache.cpp:721-830`) computes all lengths first, then decides the height, then creates
the render targets.

- A draw's render targets are tall when either:
  - a claim (`max(bounded, estimated)`) ends past the standard render target's coverage
    (`edram_ext::NeedsTallRenderTarget`, `cache.cpp:1020-1030`) **and** the height estimate is
    below the height cap, so it is a real viewport or scissor bound and not "8192 rows";
  - or a tall render target of one of them already exists. This is sticky
    (`EdramTallRenderTargetExists`), so no surface moves back and forth between two render
    targets.
- All render targets of a draw get the same height, as in standard mode. The accumulated-binding
  check also compares the height (`cache.cpp:915-920`), so the bound render targets never mix
  sizes.

**Clamping in extended mode.** If the draw is not tall and the tall height really is taller,
every length (claimed and estimated) is clamped to the standard coverage.

- A draw cannot write past the host render target it is bound to, so a longer claim would only
  move ownership of tiles the draw cannot write.
- In standard mode the coverage is never below the length, so nothing changes there.
- When the clamps make both heights equal, nothing is clamped, which is l122 behaviour.

**Resolve clears** (`cache.cpp:1332-1369`). The cleared render target is tall when the clear's own
rectangle ends past the standard coverage, or when a tall one exists. A standard-height rectangle
lies inside the standard render target.

**Snapshot render target** (trace only, refused in extended mode). It is tall in extended mode,
because it covers the whole EDRAM.

**Data between the two heights** moves through ordinary ownership transfers: a tall key is a
different render target. No new transfer code was needed.

### Why it is sound

- Every claim of a standard key fits the standard render target:
  - Update decides tall from the largest relative end, or clamps to the coverage.
  - Resolve clears decide from their end.
  - Deferred completions stay inside the clearer's original range.
  - Transfers, dumps and resolves read only owned ranges.
- 64bpp keys cover `rows x 2 x pitch` (at least 4096 tiles) at the standard height, so they are
  never tall.

### Expected effect

These are the target, not measured:

- **Guest one-tile layout** (depth [0,1472), colour [1472,2944), pitch 16 at 2x): each surface ends
  1472 tiles after its base, inside the 2048 tiles of the standard render target. So no tall render
  target is created, and colour past tile 2047 still works. Unit-tested.
- **A 960x540 or 1280x720 workload with surfaces below 2048:** the same keys and the same heights
  as standard mode. The one exception is a draw whose real (non-capped) height estimate passes the
  standard height.

### Not ported

Canary-style growth on demand (xenia-canary `4ae7c9f5`: per-render-target height, `GrowRenderTarget`
with transfers, clipping everywhere) was considered and rejected as larger and more invasive. Only
the file list and a grep of its render-target-cache patch were read, through `gh api` into the job
scratch folder. No Canary code was ported in l123.

### EDRAM buffer

`edram_size_bytes() x scale_x x scale_y` is one buffer: 20 MiB at 1x, 80 MiB at 2x2 (standard
mode: 10 / 40 MiB). It stays at the full extended size because the extended resolve shaders wrap at
4096.

The transfer vertex upload pool page is sized by `edram_tile_count()` (about 0.75 MiB instead of
0.4 MiB); a single transfer can span 4096 tiles. The EDRAM snapshot exists only for traces, which
are refused in extended mode.

## 3. Log lines

**Start-up line** (`command_processor.cpp:1557-1572`):

```
MCLA_EDRAM v=1 mode=extended tiles=4096 base_bits=12 requested=1 refused=none levers_forced_off=none rt_height=tall_on_demand
MCLA_EDRAM v=1 mode=standard tiles=2048 base_bits=11 requested=0 refused=none levers_forced_off=none rt_height=standard
```

`rt_height=` is a new key at the end. Parse by key.

**New on-change line** (`cache.cpp:1032-1058`, `NoteEdramUse`; at most about 16 bucket lines plus
one line per tall render target):

```
MCLA_EDRAM_USE v=1 reason=claim|tall_rt mode=extended tiles=4096 max_tile=<n> claims_beyond_2047=<n> tall_rts_created=<n> tall_rts_live=<n> rts_live=<n>
```

- `max_tile` is the highest absolute EDRAM tile any ownership claim has covered this session,
  after the wrap split (`ChangeOwnership`, `cache.cpp:1819-1827`).
- `claims_beyond_2047` counts claims that reach tile 2048 or above.
- When the line is printed:
  - `reason=claim`: `max_tile` enters a new 256-tile bucket;
  - `reason=tall_rt`: a tall render target is created (`GetOrCreateRenderTarget`,
    `cache.cpp:1501-1505`).
- The line is also printed in standard mode, where `max_tile` is at most 2047 and
  `tall_rts_created` is 0.

How to read it:

- `max_tile` of at least 2048 proves the extended range is used.
- `tall_rts_created=0` proves the tall path was not needed.

## 4. Tests (new, not run)

`tests/unit/graphics/edram_extended_levers_test.cpp`, tag `[edram_extended]`. CMake line added to
`tests/unit/CMakeLists.txt` after `graphics/edram_extended_test.cpp`:

```
    graphics/edram_extended_levers_test.cpp
```

The cases:

- **Coverage:** the standard-height coverage is at least 2048 and the tall coverage at least 4096
  for every pitch 1..255. 64bpp at the standard height is at least 4096.
- **`NeedsTallRenderTarget` thresholds:** pitch 16 at 2048/2049; 64bpp never; clamped equal heights
  never; pitch 24 with padding rows (86 x 24).
- **Guest one-tile layout:** no tall render target; highest tiles 2943 / 1471; bucket 11.
- **`HighestTileOfExtents` / `EdramUseBucket`:** the wrap at 4096 and at 2048; the bucket edges.
- **`ExtentTilesBeyond`:** the default equals explicit 2048 on a grid; it matches a brute-force
  reference at 2048 and 4096; the guest example past tile 2047; a wrapped example at 4096.
- **Below keys:**
  - standard `MakeBelowKey` equals the verbatim l114 formula for bases 0..2047;
  - bit 11 at bit 26;
  - the `b2944`, `res@b2500` and tall `t` strings;
  - the kind and chain unaffected by bits 26/27.
- **Below audit:**
  - the default count is 2048, with the standard wrap split;
  - at 4096 there is no wrap at 2048 but a wrap at 4096;
  - `Reset` keeps the count;
  - a resolve completes a real range [2400,2944) with the 12-bit base reader;
  - a wrapped claim at 4096 is counted as 6 + 14 tiles.
- **memo2:**
  - standard ignores bit 11 (the default equals false);
  - extended distinguishes bit 11 for colour and depth;
  - the 12-bit base is kept, and the projection is idempotent;
  - the census "rescued" differs by mode.

The tests do not cover `RenderTargetCache::Update`, `GetRenderTargetHeight(key)`,
`KeyNeedsEdramTall` or the resolve-clear choice. They need the cache class (D3D12 / register file),
which has no unit harness. The pure pieces they call are tested.

## What is NOT verified

1. Nothing compiled. Possible issues include:
   - the new `RenderTargetKey` bit-field position: there is a debug-only `assert_true` in
     `InitializeCommon` (`cache.cpp:340-348`) and a static_assert on the named constants;
   - an overload ambiguity, a missing include, or a `const` slip.
2. No test was run, old or new.
3. No runtime check: no game, no RenderDoc/PIX, no VRAM or fps measurement. The claim that
   extended mode now costs nearly nothing at 960x540 is a design expectation only. It needs the
   owner A/B with `MCLA_XFER*`, `MCLA_VRAM*`, `MCLA_EDRAM*` and the new `MCLA_EDRAM_USE`.
4. The 2026-12-13 session logs were not read. The cost attribution in the brief was taken as
   given.
5. Mixed-height binding is avoided by design: one height per draw, plus the accumulated check. It
   was not confirmed against the D3D12 debug layer.
6. The elide (l108) and the bound (l110) were re-enabled by reading the code. Neither verify has
   been run in extended mode.

## Risks (ranked)

1. **Heuristic "height estimate below the cap"** in the tall decision. A guest draw that really
   writes past the standard height with no viewport or scissor bound (estimate at the cap) gets the
   standard render target. Writes past it are lost, as they would be in standard mode. l122 had
   kept them.
   - *Detection:* clipping artefacts only in extended mode; `MCLA_EDRAM_USE` `max_tile` /
     `tall_rts_created`.
2. **Clamping claims to the standard coverage** in extended mode (only when not tall). In l122 such
   claims reached up to 4096 tiles, so tiles past the coverage now stay with the previous owner. The
   reasoning is that the draw cannot write there. The risk is a read path that relied on the larger
   claim.
3. **Sticky tall cascade:** once a surface is tall, every draw using it makes all its render
   targets tall, and each tall render target means one extra short-to-tall transfer. This costs
   VRAM only when the tall path is exercised; `tall_rts_live` shows it.
4. **Re-enabled levers in extended mode** have never run there, so their verifies (`_verify`
   cvars) should be run once in extended mode before trusting the fast paths.
5. **Compile risk** from the `Update` restructure (the three loops) and the new overloads.

## Files changed (SDK)

- `include/rex/graphics/util/edram_extended.h` (sha256 `2f6de8d9...d0d5`): new helpers
  `kRenderTargetKeyTallBit`, `RenderTargetCoveredTiles`, `NeedsTallRenderTarget`,
  `kEdramUseLogBucketTiles`, `HighestTileOfExtents`, `EdramUseBucket`.
- `include/rex/graphics/util/extent_below_audit.h` (`3a908645...cd5b`).
- `include/rex/graphics/util/draw_extent_rect.h` (`7e0d4e93...1b67`).
- `include/rex/graphics/util/rt_memo2.h` (`f2b0b5b2...85c0`).
- `include/rex/graphics/pipeline/render_target/cache.h`.
- `include/rex/graphics/d3d12/render_target_cache.h`: comment only.
- `src/graphics/pipeline/render_target/cache.cpp`.
- `src/graphics/d3d12/render_target_cache.cpp`.
- `src/graphics/d3d12/command_processor.cpp`.
- `src/graphics/vulkan/render_target_cache.cpp`: per-key height call only.
- `tests/unit/CMakeLists.txt` (one test source line).
- `tests/unit/graphics/edram_extended_levers_test.cpp`: new (`2f99fd3f...0d5`).

## Licence

Only the idea of growing render targets on demand was considered from Xenia Canary `4ae7c9f5`
(BSD-3); no code was taken in l123, so no new attribution is needed. The l122 attribution is
unchanged. No GPL source (including `private/larecomp-compare/src`) was opened.
