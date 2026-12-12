# M11 l122: SDK extended EDRAM (opt-in `gpu_edram_extended`)

Date: 2026-12-12. SDK submodule `third_party/rexglue-sdk`, branch `mcla/m11-l122`, base
`b7cc959143e92f8368d561e38296eb1680509845`. The changes are uncommitted in the working tree.

**Status: implemented, not compiled.** No C++ in this change has been compiled, built, linked or
run, and no unit test has been run. The only CPU work was the fxc shader compile (25 + 22
compute shaders), each run after `wait-for-idle-pc.ps1 -Check` printed IDLE.

## Cvar and host contract

- Name and type: `gpu_edram_extended`, **bool**, default `false`, category `GPU`, lifecycle
  `kInitOnly`.
  - Defined in `src/graphics/flags.cpp:22-31` and declared in `include/rex/graphics/flags.h:43`.
  - `REXCVAR_DEFINE` registers it during static initialisation, which is before any
    `BeginTiledRendering` call.
  - This matches the host constant `kExtendedEdramCvar = "gpu_edram_extended"` in
    `src/mcla_guest_single_tile.h:41`. The host's bool-true branch is the one that applies; the
    SDK never produces the string `"extended"`.
- The cvar is read once, in `D3D12RenderTargetCache::Initialize`.
- Extended mode is used only on the D3D12 host render-target (RTV) path. It is refused, and the
  standard EDRAM is used, in two cases:
  - the ROV path: a warning is logged and the start-up line shows `refused=rov`;
  - Vulkan: the Vulkan cache logs `MCLA_EDRAM ... refused=vulkan`.
- Start-up line (`REXGPU_INFO`, printed after the RT cache is initialised,
  `src/graphics/d3d12/command_processor.cpp:1556-1567`):
  ```
  MCLA_EDRAM v=1 mode=extended tiles=4096 base_bits=12 requested=1 refused=none levers_forced_off=transfer_elide,transfer_elide_verify,extent_from_rect,extent_from_rect_verify,extent_deferred_claims,rt_update_memo2
  MCLA_EDRAM v=1 mode=standard tiles=2048 base_bits=11 requested=0 refused=none levers_forced_off=none
  ```
  This adds `requested=` and `refused=` to the requested format. They sit between `base_bits`
  and `levers_forced_off`; parse the line by key, not by position.
- Coordinator contract (from the host agent's guest trace). The SDK side satisfies it as follows:
  - The depth surface is at base B (expected 0) and covers tiles [0,1472). The colour surface is
    at B+1472 (`RB_COLOR_INFO` base 0x5C0) and covers [1472,2944). `RB_SURFACE_INFO` is
    0x14010500 (pitch 1280, 2x MSAA).
  - In extended mode, ownership, transfers, clears, dumps and resolves wrap at 4096. The colour
    range [1472,2944) therefore stays one extent. Unit test: "guest one-tile layout does not
    wrap at 4096".
  - Bases are read with 12 bits in extended mode (`GetColorBase` / `GetDepthBase`), so a B other
    than 0, or bit 11 set, also works.
  - The host render target for pitch 16 tiles at 2x is 256 tile rows (2048 px) instead of 128
    (1024 px), which covers 2944 tiles.
- **Hi-Z.** The SDK does not model or bound Hi-Z anywhere:
  - `RB_SURFACE_INFO.hiz_pitch` (bits 18-31) is read only by `trace_viewer.cpp:1202` for
    display. `rt_memo2.h:44` notes it is never read.
  - `kill_pix_post_hi_z` is only an occlusion-query flag in `command_processor.cpp:1813`.
  - No Hi-Z memory or tile budget exists.
  - So 40 x 92 = 3680 Hi-Z tiles (against the stock 2560) has no effect in the SDK. Whether the
    real Xenos would overflow Hi-Z is a guest/hardware question; this change does not answer it.

## Design as implemented

- **Tile count and base width are fixed at start-up.**
  - Standard: `xenos::kEdramTileCount` = 2048 tiles, 11-bit bases.
  - Extended: `xenos::kEdramTileCountExtended` = 4096 tiles, 12-bit bases
    (`xenos::kEdramBaseTilesBitsExtended`).
  - `RenderTargetCache::edram_tile_count_` holds the value (default standard).
    `D3D12RenderTargetCache::Initialize` sets it through `ConfigureEdramTileCount`, before the
    EDRAM buffer and `InitializeCommon`. Vulkan never calls it.
- **Why 4096 / 12 bits rather than Canary's 8192 / 13 bits.**
  - The guest needs 2944 tiles.
  - 12 bits is the full width of the R400 base field.
  - It costs half the VRAM of 8192.
  - The extra bit goes into unused bit positions, so every standard-mode packed value is
    unchanged. The cost is 20 MiB of EDRAM buffer at scale 1x.
- **New pure helpers** in `include/rex/graphics/util/edram_extended.h`:
  - `IsExtended`, `BaseTilesBits`, `TileCountLog2`, `SizeBytes`, `WrapTiles`.
  - `DecodeBaseFromRegister`.
  - `SplitWrappedRange`: the l121 two-extent ownership split, at the runtime count.
  - `RenderTargetTileRows`.
  - `TransferSourceToDest` and `TransferSourceToDestAsRead`.
  - `PackDumpOffsets`.

  At tile count 2048, each helper returns exactly what the l121 code computed at the same site.
- **Register decoding.** `reg::RB_COLOR_INFO::GetColorBase(count)` and
  `reg::RB_DEPTH_INFO::GetDepthBase(count)` return `(base | bit11 << 11) & (count - 1)`.
  - In standard mode this equals the old `color_base` / `depth_base` (bit 11 ignored).
  - Bit 12 is never read.
- **Field renames, so that a missed reader fails to compile instead of losing bit 11:**
  - `RenderTargetKey`: `base_tiles` is renamed to `base_tiles_low` (bits 0-10). New
    `base_tiles_bit_11` at bit 26 (previously unused). New `GetBaseTiles` / `SetBaseTiles`.
    Standard keys keep their raw values, so the raw layout in `extent_below_audit.h` and the
    static_assert at `cache.cpp:431` remain valid.
  - `draw_util::ResolveEdramInfo`: `base_tiles` is renamed to `base_tiles_low`. New
    `base_tiles_bit_11` at bit 30 (unused before). New `GetBaseTiles` / `SetBaseTiles`.
  - `draw_util::ResolveCoordinateInfo`: new `edram_tile_count_log2:4` at bits 22-25. It is
    written only in extended mode.
  - `draw_util::GetResolveInfo` takes a new mandatory `edram_tile_count` argument.
- **D3D12 TransferAddressConstant.** The constant is full (10 + 10 + 12 bits).
  - In extended mode `source_to_dest` stores (dest - source) mod 4096 as a value in
    [-2048, 2047].
  - The generated transfer shader sign-extends the 12-bit field, adds it, then masks with
    `edram_tile_count() - 1`, so the source-relative tile index is exact. Unit-tested over
    bases including bit-11 values.
- **D3D12 DumpOffsets** are packed with `PackDumpOffsets` at `edram_base_tiles_bits()`:
  12 + 11 bits in standard mode (identical to the l121 bitfield), 13 + 12 in extended. The
  C++-generated dump shader extracts the same runtime widths and wraps with the runtime mask.
- **Resolve shaders.** A second, extended-only DXBC set is selected per pipeline in extended
  mode. See the shader section below.
- **ROV.** Refused (see above). Unchanged code that relies on this refusal:
  - the ROV-only EDRAM addressing in `dxbc_translator_om.cpp:326,1931`;
  - `D3D12CommandProcessor` ROV system constants (`command_processor.cpp` around 9273/9527/9547);
  - the `resolve_rov_clear_*` pipelines.
- **Tracing.** The trace format holds a fixed 10 MiB snapshot.
  - `D3D12CommandProcessor::RequestFrameTrace` and the new `BeginTracing` override refuse
    tracing when `gpu_edram_extended` is set (warning line `MCLA_EDRAM trace refused: ...`). They
    check the cvar rather than the cache because `trace_gpu_stream` can begin tracing before
    `SetupContext` runs.
  - As guards, `InitializeTraceSubmitDownloads` returns false and `RestoreEdramSnapshot` skips,
    with a warning, in extended mode.
  - `trace_writer.cpp`, `trace_player.cpp` and the default trace format are unchanged.

## Changed sites (file:line in the working tree)

SDK root is `third_party/rexglue-sdk`. Each entry gives the post-change line ranges and what
changed there.

- `include/rex/graphics/xenos.h:423-438`. New constants and static_asserts:
  - `kEdramTileCountExtended`, `kEdramBaseTilesBitsExtended`, `kEdramTileCountMax`,
    `kEdramTileSizeBytes`.
- `include/rex/graphics/registers.h:748-754, 853-856`. `GetColorBase` and `GetDepthBase`.
- `include/rex/graphics/flags.h:43`; `src/graphics/flags.cpp:22-31`. The cvar.
- `include/rex/graphics/util/draw.h`:
  - 350-370: ResolveEdramInfo rename, bit 30 and accessors.
  - 390-394: coordinate log2 field.
  - 624-629: `GetResolveInfo` signature.
- `src/graphics/util/draw.cpp`:
  - 23: include.
  - 756: tile span uses `GetBaseTiles`.
  - 776-779: signature and assert.
  - 910-914: log2.
  - 1066-1075: depth base.
  - 1091-1109: colour base.
- `include/rex/graphics/util/edram_extended.h`: new file.
- `include/rex/graphics/util/transfer_census.h`:
  - 59, 65-66: comment.
  - 312-318: signature-key bits 57/58 carry base bit 11 of source/destination.
  - 460-463: format.

  `XferRtDesc::Pack` is unchanged at 26 bits, because the signature key packs two descriptors
  side by side.
- `include/rex/graphics/pipeline/render_target/cache.h`:
  - 29: include.
  - 211-223: `edram_tile_count()`, `edram_base_tiles_bits()`, `IsEdramExtended()`,
    `edram_size_bytes()`, `WrapEdramTiles()`.
  - 256-265: `ConfigureEdramTileCount`.
  - 298-322: RenderTargetKey.
  - 367: debug name.
  - 414-426: `GetRangeRectangles` / `GetRectangles` take `edram_tile_count`.
  - 710-711: member.
- `src/graphics/pipeline/render_target/cache.cpp`:
  - 175-201: GetRangeRectangles.
  - 342, 355: ownership init and destroy.
  - 518-531: Update bases.
  - 667-746: Update distances and keys.
  - 905-907: RT height.
  - 1021-1025: dump rectangles.
  - 1059-1203: resolve clear.
  - 1250-1262: snapshot RT height is runtime.
  - 1283-1347: snapshot ranges and debug.
  - 1385-1393: WouldOwnership split.
  - 1408-1430: below-pending.
  - 1481-1508: ChangeOwnership asserts and OnClaim.
  - 1563-1565: transfer rectangles.
  - 1639-1647: ChangeOwnership split.
- `include/rex/graphics/d3d12/render_target_cache.h`:
  - 68-74: requested, refusal, `EdramLeversForcedOff`.
  - 311-315: extended shader table.
  - 664-667: DumpOffsets note.
  - 936: XferDescOf.
  - 989-991: members.
- `src/graphics/d3d12/render_target_cache.cpp`:
  - 197-247: `shaders_edram_extended` namespace and `kResolveCopyShadersEdramExtended`.
  - 343-362: ROV refusal, `ConfigureEdramTileCount`, EDRAM buffer of `edram_size_bytes()`.
  - 503-506: per-pipeline table selection.
  - 575-607: l108 and l110 verify init forced off.
  - 830: upload pool.
  - 1388-1410: `EdramLeversForcedOff`, `ElideActive`, `ExtentActive`.
  - 1691-1692: `ExtentDeferredMode`.
  - 1873-1887: GetXferSourceRects.
  - 2123-2124: GetResolveInfo call.
  - 2516-2520, 2588-2595: trace guards.
  - 4102-4106, 4693-4695: transfer-shader wrap masks.
  - 5250-6040: 16 `GetRectangles` / `GetRangeRectangles` calls and `GetBaseTiles()`.
  - 5739: direct elide gate.
  - 6148-6166: `source_to_dest`.
  - 6257: GetRenderTargetHeight caller (generic, runtime).
  - 6946-7022: dump-shader runtime widths and mask.
  - 7607-7615: DumpOffsets packing.
- `include/rex/graphics/d3d12/command_processor.h:91-93`; `src/graphics/d3d12/command_processor.cpp`:
  - 683-702: trace refusal.
  - 1556-1567: MCLA_EDRAM line.
  - 2606-2611: memo2 forced off.
- `src/graphics/vulkan/render_target_cache.cpp`: compile fixes only. Vulkan is always standard.
  - 199-205: refusal log.
  - 1349: GetResolveInfo.
  - 2424-2436: `GetBaseTiles`.
  - 4849-5289: rectangle calls.
  - 5387-5400: `source_to_dest` (unchanged arithmetic).
  - 6333-6334: dump offsets.
- New shader sources: `src/graphics/shaders/xenia_xesl/` (see below).
- New extended bytecode: `src/graphics/shaders/bytecode/d3d12_5_1_edram_extended/` (22 headers).
- New test: `tests/unit/graphics/edram_extended_test.cpp`.

Unchanged and intentionally standard-only:
- `extent_below_audit.h` (`kBelowEdramTiles` 2048, 0x7FF decode). It only fills from rows a
  bound left, and the bound is forced off, so it stays empty. `OnResolve` returns early when
  empty.
- `draw_extent_rect.h` (`kExtentEdramTiles` 2048).
- `rt_memo2.h` (11-bit projection).
- The livery diag logs at `command_processor.cpp` around 3772/4784, which print 11-bit bases.
- The 12-bit raw keys in `gpu_category_timing.h`.

## Levers in extended mode

- **l101 `d3d12_rt_update_memo`: kept.** It compares raw registers, which is exact for 12-bit
  bases. When `d3d12_rt_update_memo2` is requested, it still implies l101.
- **l118 `d3d12_rt_update_memo2`: forced off.** `rt_memo2.h` projects bases to 11 bits. Its
  census still runs if `d3d12_rt_update_memo_verify` is on. That census is diagnostic only and
  may misattribute bit-11 differences.
- **l108 `d3d12_transfer_elide_full_overwrite` and `_verify`: forced off.** `ElideActive()` is
  false, the verify heap is not created, and the direct apply site is gated.
- **l110 `d3d12_draw_extent_from_rect` and `_verify`: forced off.** `ExtentActive()` is false and
  the verify heap is not created.
- **l113/l114 `d3d12_draw_extent_deferred_claims` / `_mode`: forced off.** `ExtentDeferredMode()`
  returns 0. They need the l110 bound anyway.
- **l112 below audit: inert** (empty, see above).
- **l107 `d3d12_stencil_transfer_uniform` (and its verify): kept.** It is independent of the
  tile count. It uses `GetXferSourceRects`, which now passes the runtime count, and the census,
  which now carries bit 11.
- **l109 transfer diagnostics, census and lazy verify: kept.** The census signature carries
  bit 11.

## Shaders

- **Provenance (proven by parsed byte arrays).** Our 109 headers in
  `src/graphics/shaders/bytecode/d3d12_5_1` equal xenia-project/xenia master
  `cbbaae8ead58c5d578ea3150d99c6ea22d0bd959` (2026-01-04): 109 same, 0 different. Only our own
  `resolve_downscale_cs.h` is extra.
- **Canary cannot be used directly.**
  - Canary `6bef1fbed1` and Xenia `c7f6134` do not match: Canary uses raw (ByteAddressBuffer)
    EDRAM views, while ours are typed uint4.
  - Canary `4ae7c9f538a1e0dc758be29d1d8f8df69e47cb37` is 146 commits after `437a7280cf`, the
    EDRAM single-sample layout rewrite. Its shaders therefore assume a different EDRAM layout
    from our C++ and cannot be used as-is.
  - Only the idea and the runtime wrap were ported.
- **Toolchain.** Local fxc 10.1 (Windows SDK 10.0.26100.0 x64) with Xenia's recipe
  `fxc /D SHADING_LANGUAGE_HLSL_XE=1 /T cs_5_1 /Vn <id> /Fh <id>.h` reproduced 5/5 sampled
  cbbaae8 headers byte for byte.
- **Sources.** `src/graphics/shaders/xenia_xesl/{gpu/shaders/*,ui/shaders/xesl.xesli}` are the
  cbbaae8 files plus Xenia's BSD-3 `LICENSE`. Edits:
  - `edram.xesli`: `bool wrap` becomes `uint wrap_tiles`, and the address is taken
    `% (tile size * wrap_tiles)`. This is the Canary 4ae7c9f runtime-wrap form, with
    attribution.
  - `resolve.xesli`: `XeResolveInfo.edram_wrap_tiles`. Under `XE_EDRAM_EXTENDED`, base bit 11 is
    read from edram_info bit 30 and the wrap from coordinate_info bits 22-25. Otherwise the
    wrap is 2048.
  - Resolve callers pass `edram_wrap_tiles` (7 sites). Host-depth-store callers pass `0u`
    (3 sites; they never wrapped).
- **Line endings.** `sed` turned the edited files from CRLF to LF; 32 xesl files are still
  CRLF. The endings are mixed, but fxc does not care.
- **Default bytecode is byte-untouched.** `git status` shows no change under `d3d12_5_1`. In
  addition, `build_edram_extended_dxbc.py verify-standard` compiled the 25 affected shaders
  (22 resolve, 3 host depth store) from the edited sources without the define. All 25 were
  byte-identical to the checked-in headers, so the edits are neutral in standard mode.
- **Extended set.** `build_edram_extended_dxbc.py extended` builds it with
  `/D XE_EDRAM_EXTENDED=1` into `bytecode/d3d12_5_1_edram_extended/`.
  - The headers use the same `/Vn` identifiers as the standard ones, so they are included in
    namespace `shaders_edram_extended`.
  - The 4 `resolve_clear_*` headers are generated but not referenced, because they are ROV-only.
  - Disassembly check: the extended clear shader has `ushr` by 30, `ubfe` 4 bits at 22,
    `bfi` of 1 bit at 11, and `udiv` by a variable. The default shader has `udiv` by
    `l(0x00280000)`.

SHA-256 of the extended headers:

```
7d892d34add6b9f0fe3ee29f21cdb9f1acf90d1604f7cf441ec20f53c7a64905  resolve_clear_32bpp_cs.h
fd800693e2ff799d80993ad6f745c21338edfef9741a17fa455e707597fc11e1  resolve_clear_32bpp_scaled_cs.h
9a128188aa5cbc73b652fb31d3b8b88dc728f1d9057be712a7b0e758ac0af3d4  resolve_clear_64bpp_cs.h
43f94f08ac18bd087b9808071b6f4e928546a0ddfc42568f375816b7c913d32c  resolve_clear_64bpp_scaled_cs.h
6e7ddfc384c618efe63c718f2249afd72f4536869702d81729a7a1608201fd0f  resolve_fast_32bpp_1x2xmsaa_cs.h
c90ca4b686a742c2889f673a1ec133e0725f6e99f0b0d965bce05542ef87c9f0  resolve_fast_32bpp_1x2xmsaa_scaled_cs.h
aea10dad503aea526302342f81ef8ee8018d4ff5cc8f0374ead1978d5022c5fe  resolve_fast_32bpp_4xmsaa_cs.h
c7b4dffc7ec290eae76e43e855aabe7d8da64e2b545528b3835126f5bfee7490  resolve_fast_32bpp_4xmsaa_scaled_cs.h
2540cfae2fffcee965e622b864b7c69a45f344ffc290fd16281cc8333816b535  resolve_fast_64bpp_1x2xmsaa_cs.h
2b7ba4758e2086dcd07891c1c2a4d90e3a250edf0e566a81b2f62a166522d7c1  resolve_fast_64bpp_1x2xmsaa_scaled_cs.h
c916a9019377760160652f1f1db585cae86f0670834c4408dcc6df86b90f16e5  resolve_fast_64bpp_4xmsaa_cs.h
d3b7e0db313c9d93274887a8bd8a61944df2bd5e07e5d0d3e5f52d740e5cde7d  resolve_fast_64bpp_4xmsaa_scaled_cs.h
33c7bac9225e00e1d5762727f9fb164a234dff2aa54e635e85a33cc38a971839  resolve_full_8bpp_cs.h
a17746e0d184a41b50d0381f9fb73d54664ddf2a67c3ee39ca29c4bbdbbff0c8  resolve_full_8bpp_scaled_cs.h
66704c4d24ceed9d4db14d08ec209270185da3ea4922e80d000db2dcb65ce83e  resolve_full_16bpp_cs.h
587aae8ffd84fa2304e819aabf8df88f17c198b543343f0c4253cc05722cfb1e  resolve_full_16bpp_scaled_cs.h
18e4a75158dfddf636bd83436be49f2e9bfd4e871f7b26fd6e5c76105628c531  resolve_full_32bpp_cs.h
7a710b518e101d29a2603c73e67dc1513c8ff3e5c140da87adde24e54c3f41e9  resolve_full_32bpp_scaled_cs.h
a190c2bc998661bb8e50e596652a4d241dd407fa54e3b283fb9cc28447344ee6  resolve_full_64bpp_cs.h
a3ac628a8e4215357f75668f9a9968fc6c55304935787cf055cf06f341b95616  resolve_full_64bpp_scaled_cs.h
b2d76d13e7061cc91fc36ced2b292f9131b82d3d48d852e791ed6691d43d3290  resolve_full_128bpp_cs.h
6955b36368a9fcca3daea5774b86f4c651ae47d1d5cc25ca15e433733fc3c367  resolve_full_128bpp_scaled_cs.h
```

Source and tool hashes:

```
bf2e0100c2e4ab3495ed242b8302ef0cefca32e02fe17b01ec9f4427acfb01c6  xenia_xesl/gpu/shaders/edram.xesli
cb1a0dd140542ee180590e499bbc09bf5756d96bcca46ef6d0ee334681f0a134  xenia_xesl/gpu/shaders/resolve.xesli
2e89102c03930d536c2753acdbcbf0ceb8b07efb11eb9a5804e87f36ff176aee  xenia_xesl/build_edram_extended_dxbc.py
3d58f25c15634b6ec01d1f133ef798209ae06626ab8d2227b6223d5a9f5113f4  xenia_xesl/LICENSE
c960205f71d61908d767c6a27b57915241b194b42ec624bf595a782b5377f406  include/rex/graphics/util/edram_extended.h
b532c68642331a73e6df7af5acea011ec15a7bb3bb3a503eca86e8aab2812e47  tests/unit/graphics/edram_extended_test.cpp
```

## Attribution

- **Xenia.** Copyright (c) 2015 Ben Vanik and the Xenia developers, BSD-3-Clause.
  - The xesl sources are from xenia-project/xenia `cbbaae8`.
  - The LICENSE is copied to `src/graphics/shaders/xenia_xesl/LICENSE`.
- **Xenia Canary** `4ae7c9f5`, "[GPU] Extended 40MB EDRAM path", BSD-3-Clause.
  - Ported: the extended-EDRAM idea and the runtime `wrap_tiles` form of `XeEdramOffset32bpp`.
  - The extra bits in unused positions, 4096 tiles and 12-bit bases are MCLA-R's own choices.
  - Attribution comments are in `edram.xesli`, `edram_extended.h`, `xenos.h` and the test.
- **GPL sources were not opened.** Nothing under `private/larecomp-compare/src` and no copy of
  the RenanQueiroz, holdmysocks or mzzvxm mcla-recomp/LARecomp code was opened.

## What is NOT verified

1. **Nothing was compiled.** Errors are possible: a missing include, a missed `base_tiles`
   reader, a const-correctness slip, or a `fmt` argument mismatch. The renames are meant to turn
   any missed reader into a compile error.
2. **No test was run, including the new unit tests.**
3. **No runtime check.** There is no game run and no RenderDoc or PIX inspection. Unchecked
   runtime behaviour includes:
   - the extended resolve shaders reading the right EDRAM addresses;
   - transfers and dumps across tile 2047;
   - the doubled RT heights.
4. **VRAM cost was not measured.** Every host render target is twice as tall in extended mode,
   so VRAM per RT doubles. For example, 1280x2048 at 2x MSAA and 32bpp is about 21 MB, against
   about 10.5 MB standard. The EDRAM buffer is also 20 MiB x scale^2. There is no Canary-style
   on-demand RT growth; this is a measurable risk on the 8 GB card.
5. **Resolution scaling > 1 with extended mode** is reasoned only:
   - the buffer is scaled by scale^2;
   - the scaled extended shaders were built;
   - `HostDepthStoreRectangleConstant.y_pixels_div_8` (10 bits) covers 2048 px x 3.
6. **The extended disassembly was checked only on the clear shader.** The other 21 extended
   shaders share the same `resolve.xesli` decode.
7. **The mixed line endings** in the xesl sources may matter if a repository-wide
   `.gitattributes` normalises them.

## Tests (new, not run)

`tests/unit/graphics/edram_extended_test.cpp`, Catch2, tag `[edram_extended]`:

- constants;
- register base decoding with bits 11 and 12 (standard ignores bit 11, extended never reads
  bit 12, guest 0x5C0);
- `SplitWrappedRange` equal to a verbatim l121 split at 2048 over a grid of inputs;
- the guest one-tile layout not wrapping at 4096 (and wrapping at 2048), a wrap at 4096, and a
  bit-11 base;
- `RenderTargetTileRows`;
- `ResolveEdramInfo` packing: standard unchanged, bit 30, and the shader-side decode at
  bit 13 / bit 30;
- `ResolveCoordinateInfo` log2 at bits 22-25 with the low 22 bits unchanged;
- `TransferSourceToDest`: standard equal to the l121 12-bit field; extended in range, and the
  shader's masked sum exact;
- `PackDumpOffsets` equal to the l121 {12, 11} bitfield, and the extended {13, 12} layout;
- the census signature key carrying bit 11 in bits 57/58.

## CMake lines to add (not edited)

`third_party/rexglue-sdk/tests/unit/CMakeLists.txt`: in the `add_executable(unit_tests ...)`
list, for example after `graphics/transfer_census_test.cpp`, add:

```
    graphics/edram_extended_test.cpp
```

No other CMake change is needed:
- the extended bytecode headers are checked in and `#include`d from
  `src/graphics/d3d12/render_target_cache.cpp`;
- `build_edram_extended_dxbc.py` is a manual regeneration tool and is not part of the build;
- `edram_extended.h` is header-only.

## Regenerating and re-verifying the shaders

```
python -I src/graphics/shaders/xenia_xesl/build_edram_extended_dxbc.py verify-standard
python -I src/graphics/shaders/xenia_xesl/build_edram_extended_dxbc.py extended
```

`verify-standard` must report 25 of 25 identical. `--fxc <path>` overrides the fxc search
under Windows Kits.

## Next actions

1. Add the CMake test line.
2. On an idle PC, build the SDK and the host, then run the `[edram_extended]` tests and the
   full unit suite. Fix compile errors, if any.
3. Run in standard mode first. Confirm `MCLA_EDRAM ... mode=standard ... levers_forced_off=none`
   and unchanged behaviour.
4. Run with `gpu_edram_extended=true` and the host guest single-tile change. Check the
   `MCLA_EDRAM` line, the scene, the resolves and the VRAM.
