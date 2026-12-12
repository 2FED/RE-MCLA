# M11 l122: KI-097 adapter identity by LUID (2026-12-12)

KI-097 "launcher starts the game on the wrong GPU". The launcher sent only the
raw `EnumAdapters1` index of its own process. On the hybrid laptop, the game
process enumerated the adapters in a different order. This change passes the
adapter LUID, which is the same in every process, and the SDK selects by it.

**Status: implemented, NOT compiled, NOT run.** No build, CMake configure,
ctest, game or launcher was started. Nothing below has been observed working.

## Selection rules (SDK, `d3d12_adapter_selection.h`)

| `d3d12_adapter_luid` | `d3d12_adapter` | Opens | On failure |
|---|---|---|---|
| empty | >= 0 | the capable adapter with that raw ordinal (same as before) | startup fails (same as before) |
| empty | -2 | the first capable software (WARP) adapter (same as before) | startup fails |
| empty | other negative | the first capable hardware adapter (same as before) | startup fails |
| `HHHHHHHH:LLLLLLLL`, valid | ignored | the first D3D12 FL11_0-capable adapter with that LUID (WARP too, if named) | startup fails, **no fallback**; separate reasons for "no adapter has it" and "it is not FL11_0 capable" |
| set but malformed | ignored | nothing | startup fails (never treated as unset) |

The LUID text is 8 hex digits of `HighPart` (read as unsigned), a colon, then
8 hex digits of `LowPart`. Either case is parsed and upper case is written.
The SDK header (`rex::ui::d3d12`) and the host header (`mcla::launcher`)
define this format separately. Both test files check the same values.

One behaviour change also applies to the index path: the provider now probes
every adapter with `D3D12CreateDevice(..., nullptr)` before it selects. Before,
it stopped at the first match. Which adapter is chosen does not change.

## Log and error lines (game `mcla.log`)

Success (the existing `DXGI adapter:` line is kept, followed by):

```
DXGI adapter: NVIDIA GeForce RTX 5060 Laptop GPU (vendor 0x10DE, device 0x2D59)
MCLA_ADAPTER v=1 requested=index=0 luid=00000000:0000F3A7 (index ignored) opened_index=1 name="NVIDIA GeForce RTX 5060 Laptop GPU" vendor=0x10DE device=0x2D59 luid=00000000:0000F3A7 match=1
```

Without a LUID: `requested=index=1 luid=none`. With -1:
`requested=index=-1 luid=none (first hardware adapter)`.

Failure (error level). Every enumerated adapter is listed first, then the
`MCLA_ADAPTER` line, then a FatalError dialog that names the reason:

```
MCLA_ADAPTER_SEEN index=0 name="AMD Radeon(TM) 860M Graphics" vendor=0x1002 device=0x1114 luid=00000000:0000D2E1 software=0 d3d12=1
MCLA_ADAPTER v=1 requested=index=0 luid=00000000:DEADBEEF (index ignored) opened=none match=0 reason="no DXGI adapter has LUID 00000000:DEADBEEF (GPU removed, disabled or driver reset since the launcher chose it); no other adapter was selected"
MCLA_ADAPTER v=1 requested=index=0 luid=invalid opened=none match=0 reason="d3d12_adapter_luid must be HHHHHHHH:LLLLLLLL (hex), got '...'"
```

Item 4 of the brief asked for a host-side check after the device opens. I put
the requested-versus-opened line in the SDK provider instead. The SDK is the
only place that knows both values, and it cannot open a different adapter
without failing. So `match=0` only appears on a failed startup. No host
`src/mcla_app.cpp` change is needed for this.

## Launch arguments and receipt

Managed launcher (`src/mcla_launcher_controller_win.cpp`):

- `:229-264`: `Adapter` now carries an `AdapterIdentity` (index, LUID,
  vendor, device). `AdapterIndex()` is replaced by `ResolveAdapter()`, which
  resolves the name again in the launcher process at launch time. The
  `Fixture` test GPU is index 0 with LUID `00000000:0000F1F1`, vendor
  `0x10DE` and device `0x2D59`.
- `:547`, `:652`, `:886`: the call sites.
- `:947-951`: `--d3d12_adapter=<index> --d3d12_adapter_luid=<LUID>`.
- `:972`: receipt lines.

```
gpu NVIDIA GeForce RTX 5060 Laptop GPU
adapter 0
adapter_luid 00000000:0000F3A7
adapter_vendor 0x10DE
adapter_device 0x2D59
scale 2
```

Portable launcher (`src/mcla_portable_launcher_win.cpp`):

- `:1137-1171`: `ResolveNamedAdapter` returns the whole candidate.
- `:1240-1244`: an inherited `REX_D3D12_ADAPTER_LUID` is now refused, like
  `REX_D3D12_ADAPTER`.
- `:1249-1275`: the stdout line now shows the index, LUID and PCI ids. The
  `--verify-adapter-only` JSON gains a field, `"d3d12_adapter_luid":"..."`
  (an addition only; nothing in the repository parses this JSON).
- `:1422-1428`: both flags are passed to the game.

Policy (`src/mcla_portable_adapter_policy.h`):

- `AdapterCandidate` gains defaulted fields: `luid_high`, `luid_low`,
  `vendor_id`, `device_id`.
- New `SelectExactAdapterCandidate`; `SelectExactAdapter` delegates to it.
- `ValidateExplicitGpuConfig` now also forbids `d3d12_adapter_luid` in the
  immutable TOML when a named adapter is used (TOML is applied after the
  command line).

Why the index is still passed: an l122+ SDK ignores the index whenever the LUID
is set, so the index cannot reproduce KI-097 there. An older build started from
this launcher does not know the LUID cvar. CLI11 stashes the unknown cvar, and
`FinalizeInit` only logs a warning (`src/core/cvar.cpp:558-628`). Such a build
therefore keeps exactly its previous index behaviour; without the index it
would fall back to "first hardware adapter", which on this laptop is also the
iGPU. The fixture test also still expects `d3d12_adapter=0`.

## Host game side

- `src/mcla_vulkan_device_win.cpp` (KI-061 mapping): reads
  `d3d12_adapter_luid`. When it is valid, the Vulkan device is matched by that
  LUID (PCI ids come from this process's DXGI adapter with the same LUID).
  The ordinal is used only when the LUID is empty. A malformed LUID is logged
  and not mapped. The log line gains ` by LUID <x>`, ` by index` or the
  malformed note.
- `src/mcla_dev_overrides.h`: no change needed. No override writes
  `d3d12_adapter`.
- New `src/mcla_launcher_adapter_identity.h`: a pure header with the LUID
  format and parse, `AdapterLuidBytes` (the in-memory Win32 LUID layout used
  by the Vulkan match), `FormatPciId`, `AdapterReceiptLines`, and
  `ClassifyLuidCvar`.

## REQUIRED companion changes (outside my edit scope; the primary must apply)

1. **F10 export breaks without this.** `src/mcla_diagnostic_export_policy.h:148-160`
   `Receipt()` accepts only an allowlist of keys. A receipt with
   `adapter_luid`/`adapter_vendor`/`adapter_device` makes the export fail.
   Change:
   ```cpp
   constexpr std::array<std::string_view, 7> optional{
       "render_target","guest_mode","capability_policy","capability_record",
       "adapter_luid","adapter_vendor","adapter_device"};
   ...
   Require(fields.contains("adapter_luid") == fields.contains("adapter_vendor") &&
           fields.contains("adapter_luid") == fields.contains("adapter_device"));
   ```
   Add a case to `tests/mcla_diagnostic_export_policy_test.cpp`: the fixture
   receipt (line 26-28) plus the three lines still projects, and a receipt
   that has only `adapter_luid` is rejected.
2. **The VRAM budget reads the wrong GPU without this.**
   `src/mcla_texture_budget_win.cpp:135-164` `FindAdapter()` follows
   `d3d12_adapter` as an index in the game process. In the KI-097 case that is
   the iGPU, so the budget, the soft cap and the D3DKMT census would measure
   the AMD adapter while the game renders on NVIDIA. Patch:
   ```cpp
   #include "mcla_launcher_adapter_identity.h"
   // in FindAdapter():
   std::string luid_text;
   if (const auto* info = rex::cvar::GetFlagInfo("d3d12_adapter_luid"); info && info->getter)
     luid_text = info->getter();
   mcla::launcher::AdapterLuid luid;
   const auto kind = mcla::launcher::ClassifyLuidCvar(luid_text, luid);
   if (kind == mcla::launcher::LuidRequest::kMalformed) return nullptr;
   const int32_t wanted = ConfiguredAdapterIndex();
   if (kind == mcla::launcher::LuidRequest::kNone && wanted == -2) return nullptr;
   ...
   const bool match = kind == mcla::launcher::LuidRequest::kValid
       ? (uint32_t(desc.AdapterLuid.HighPart) == luid.high && desc.AdapterLuid.LowPart == luid.low)
       : wanted >= 0 ? int32_t(i) == wanted : (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0;
   ```
   A more robust alternative is to take the LUID from the live device
   (`ID3D12Device::GetAdapterLuid()`), if the budget code can reach the
   provider.
3. `scripts/build-portable-campaign-bundle.ps1:130` and
   `scripts/test-portable-campaign-bundle.ps1:317`: add `d3d12_adapter_luid`
   to the protected keys next to `d3d12_adapter`.
4. Optional: `third_party/rexglue-sdk/include/rex/ui/flags.h:45`: add
   `REXCVAR_DECLARE(std::string, d3d12_adapter_luid);` if SDK code ever needs
   `REXCVAR_GET` outside the provider. The host reads the cvar by name.

## CMake lines to add

Host `CMakeLists.txt`, next to `mcla_portable_adapter_policy_test` (line 152):

```cmake
    # KI-097 (l122): pure adapter LUID identity (launchers, Vulkan mapping).
    add_executable(mcla_launcher_adapter_identity_test EXCLUDE_FROM_ALL
        tests/mcla_launcher_adapter_identity_test.cpp)
    target_include_directories(mcla_launcher_adapter_identity_test PRIVATE src)
    target_compile_features(mcla_launcher_adapter_identity_test PRIVATE cxx_std_23)
```

Add it to whatever gate list runs `mcla_portable_adapter_policy_test`. No
tracked script in this worktree lists the host tests.

SDK `third_party/rexglue-sdk/tests/unit/CMakeLists.txt`, in the `unit_tests`
source list after `ui/low_latency_test.cpp`:

```cmake
    ui/d3d12_adapter_selection_test.cpp
```

## Tests written (none run)

- SDK `tests/unit/ui/d3d12_adapter_selection_test.cpp` (Catch2, tag
  `[adapter_selection]`): LUID round trip and malformed inputs; an empty LUID
  keeps the index kinds; a LUID wins over the index (KI-097 order); the raw
  index opens the other GPU (documents the bug); malformed, absent and
  incapable LUID all fail; a LUID can name WARP; the index rules (-1, -2,
  out of range, incapable); ordinals are matched rather than positions.
- Host `tests/mcla_launcher_adapter_identity_test.cpp` (new): LUID format and
  parse, cvar classification, LUID bytes equal to the memcpy'd Win32 LUID,
  Vulkan selection by LUID in the KI-097 order, PCI id format, receipt lines,
  flag name.
- Host `tests/mcla_portable_adapter_policy_test.cpp` (extended): the candidate
  keeps the LUID and ids; the index API is unchanged; `d3d12_adapter_luid` is
  forbidden in the named-adapter TOML and allowed for a backend-only choice.
- Host `tests/mcla_launcher_controller_win_test.cpp` (extended): the fixture
  child requires `--d3d12_adapter_luid=00000000:0000F1F1`, and the receipt
  must contain `adapter 0`, `adapter_luid`, `adapter_vendor 0x10DE` and
  `adapter_device 0x2D59`.

## Not verified / open

- Nothing compiled or run. Watch for compile issues in particular: the
  `REXCVAR_DEFINE_STRING(...).lifecycle(kInitOnly)` chain, the `ComPtr`
  `&entry.adapter` in the provider, and the lambda inside the launcher's
  argument initializer list.
- Not checked on hardware: whether the LUID really is identical in the
  launcher process and the game process on the owner's laptop. That is the
  documented DXGI contract (a LUID is stable until reboot or adapter restart),
  but KI-097 itself was an unexplained difference between processes. The first
  owner session should compare `adapter_luid` in `launch-receipt.txt` with the
  `luid=` value in the `MCLA_ADAPTER` line of `mcla.log`.
- A driver reset or adapter re-enable between launch and the game start
  changes the LUID. That now fails startup with a clear message instead of
  opening another GPU, which is intended.
- `docs/known-issues.md` KI-097 row not updated (primary owns status).
