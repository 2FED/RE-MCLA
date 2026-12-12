# mcla - ReXGlue Recompiled Project
#
# SDK boilerplate lives in generated/rexglue.cmake.

cmake_minimum_required(VERSION 3.25)
project(mcla LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(MCLA_BUILD_DIAGNOSTIC_TESTS "Expose nonshipping pure diagnostic tests" OFF)
option(MCLA_BUILD_IMAGE_CAPTURE_TESTS "Expose experimental nonshipping image helper/client" OFF)
option(MCLA_EXPERIMENTAL_F10_WGC "Private Windows F10 image-only WGC candidate (unaccepted)" OFF)
option(MCLA_TEST_BUILD_EXPIRY "Require signed 14-day test ticket before Windows host startup" OFF)
if(MCLA_EXPERIMENTAL_F10_WGC AND NOT WIN32)
    message(FATAL_ERROR "Experimental F10 WGC is Windows-only")
endif()
if((MCLA_BUILD_IMAGE_CAPTURE_TESTS OR MCLA_EXPERIMENTAL_F10_WGC) AND WIN32)
    set(MCLA_CPPWINRT_INCLUDE_DIR "" CACHE PATH "Windows SDK cppwinrt include directory")
    if(NOT EXISTS "${MCLA_CPPWINRT_INCLUDE_DIR}/winrt/Windows.Graphics.Capture.h")
        message(FATAL_ERROR "Set MCLA_CPPWINRT_INCLUDE_DIR to the installed Windows SDK cppwinrt directory")
    endif()
    add_executable(mcla_diagnostic_image_helper WIN32 EXCLUDE_FROM_ALL
        src/mcla_diagnostic_image_helper_win.cpp)
    target_include_directories(mcla_diagnostic_image_helper SYSTEM PRIVATE "${MCLA_CPPWINRT_INCLUDE_DIR}")
    target_link_libraries(mcla_diagnostic_image_helper PRIVATE windowsapp d3d11 dxgi dwmapi user32)
    target_link_options(mcla_diagnostic_image_helper PRIVATE "LINKER:/ENTRY:wmainCRTStartup")
    add_library(mcla_diagnostic_image_client STATIC EXCLUDE_FROM_ALL
        src/mcla_diagnostic_image_client_win.cpp)
    target_link_libraries(mcla_diagnostic_image_client PRIVATE dwmapi user32 bcrypt)
    add_executable(mcla_diagnostic_image_fake_helper EXCLUDE_FROM_ALL
        tests/mcla_diagnostic_image_fake_helper.cpp)
    target_include_directories(mcla_diagnostic_image_fake_helper PRIVATE src)
    target_link_options(mcla_diagnostic_image_fake_helper PRIVATE "LINKER:/ENTRY:wmainCRTStartup")
    add_executable(mcla_diagnostic_image_client_test EXCLUDE_FROM_ALL
        tests/mcla_diagnostic_image_client_test.cpp src/mcla_diagnostic_image_client_win.cpp)
    target_include_directories(mcla_diagnostic_image_client_test PRIVATE src)
    target_compile_definitions(mcla_diagnostic_image_client_test PRIVATE MCLA_IMAGE_CLIENT_TEST_SEAM=1)
    target_link_libraries(mcla_diagnostic_image_client_test PRIVATE dwmapi user32 bcrypt)
    add_executable(mcla_diagnostic_image_fixture EXCLUDE_FROM_ALL
        tests/mcla_diagnostic_image_fixture_win.cpp)
    target_include_directories(mcla_diagnostic_image_fixture PRIVATE src)
    target_link_options(mcla_diagnostic_image_fixture PRIVATE "LINKER:/ENTRY:wmainCRTStartup")
    target_link_libraries(mcla_diagnostic_image_fixture PRIVATE
        mcla_diagnostic_image_client dwmapi user32 gdi32)
endif()
if(MCLA_BUILD_DIAGNOSTIC_TESTS)
    add_executable(mcla_diagnostic_image_protocol_test EXCLUDE_FROM_ALL
        tests/mcla_diagnostic_image_protocol_test.cpp)
    target_include_directories(mcla_diagnostic_image_protocol_test PRIVATE src)
    add_executable(mcla_diagnostic_hotkey_test EXCLUDE_FROM_ALL
        tests/mcla_diagnostic_hotkey_test.cpp)
    target_include_directories(mcla_diagnostic_hotkey_test PRIVATE src)
    target_compile_features(mcla_diagnostic_hotkey_test PRIVATE cxx_std_23)
    add_executable(mcla_diagnostic_trigger_test EXCLUDE_FROM_ALL
        tests/mcla_diagnostic_trigger_test.cpp)
    target_include_directories(mcla_diagnostic_trigger_test PRIVATE src
        third_party/rexglue-sdk/thirdparty/inja/third_party/include)
    target_compile_features(mcla_diagnostic_trigger_test PRIVATE cxx_std_23)
    add_executable(mcla_cursor_autohide_test EXCLUDE_FROM_ALL
        tests/mcla_cursor_autohide_test.cpp)
    target_include_directories(mcla_cursor_autohide_test PRIVATE src)
    target_compile_features(mcla_cursor_autohide_test PRIVATE cxx_std_23)
    # M9 host hooks: pure logic of the M9-007 cap, the KI-035 sampler and the
    # KI-037 photo-capture window; KI-035 warp probe/watchdog (l68).
    # M11-002: KI-056 album and KI-066 pursuit diagnostics. KI-071: guest XMA
    # consume ledger. M11-007d: guest lock probe / read-back completion at the lock.
    foreach(m9_hook_test IN ITEMS menu_state guest_sampler photo_capture perf_split livery_diag
            readback_sync native_refcount dev_overrides m10_defaults save_copy_guard warp_probe
            album_probe pursuit_probe xma_consume_probe lock_probe ambient_dt_probe
            step_smoother audio_filter tod guest_msaa guest_tiling guest_single_tile traffic_motion)
        add_executable(mcla_${m9_hook_test}_test EXCLUDE_FROM_ALL
            tests/mcla_${m9_hook_test}_test.cpp)
        target_include_directories(mcla_${m9_hook_test}_test PRIVATE src)
        target_compile_features(mcla_${m9_hook_test}_test PRIVATE cxx_std_23)
    endforeach()
    # KI-035 finish-race fix: the warp test checks the hook constants against
    # the generated callback and state-20 exit it mirrors.
    target_compile_definitions(mcla_warp_probe_test PRIVATE
        MCLA_WARP_GENERATED_RECOMP8="${CMAKE_CURRENT_SOURCE_DIR}/generated/default/mcla_recomp.8.cpp")
    # M11-002: the album and pursuit tests check their offsets against the
    # generated functions the hooks wrap or read.
    target_compile_definitions(mcla_album_probe_test PRIVATE
        MCLA_ALBUM_GENERATED_RECOMP49="${CMAKE_CURRENT_SOURCE_DIR}/generated/default/mcla_recomp.49.cpp")
    target_compile_definitions(mcla_pursuit_probe_test PRIVATE
        MCLA_PURSUIT_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
    # KI-071: the consume ledger test checks its layout against the generated
    # consume, create and pump functions.
    target_compile_definitions(mcla_xma_consume_probe_test PRIVATE
        MCLA_XMA_CONSUME_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
    # M11-007d: the lock probe test checks the lock core's registers and stack
    # layout against the generated code.
    target_compile_definitions(mcla_lock_probe_test PRIVATE
        MCLA_LOCK_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
    # l83 KI-054: the ambient delta test checks its hook sites, return
    # addresses and registers against the generated code. The step smoother
    # test is pure (raw timer smoothing and the hitch hold).
    target_compile_definitions(mcla_ambient_dt_probe_test PRIVATE
        MCLA_AMBDT_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
    # l87 KI-060: the audio filter test runs the generated loop body of
    # sub_82146BE0 as an interpreter against the native kernel and checks the
    # offsets against the generated code (l89: also both loops of
    # sub_82147738).
    target_compile_definitions(mcla_audio_filter_test PRIVATE
        MCLA_AFILT_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
    # l93: the time-of-day test checks its offsets, addresses and return
    # addresses against the generated update, warp and preset code.
    target_compile_definitions(mcla_tod_test PRIVATE
        MCLA_TOD_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
    # l106: the guest MSAA test checks its addresses, offsets and mode values
    # against the generated renderer creation, set-up and scene code.
    target_compile_definitions(mcla_guest_msaa_test PRIVATE
        MCLA_GMSAA_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
    # l107: the guest tiling test checks the tiling begin / end, its callers,
    # the force-4 bytes and the EDRAM rule against the generated code; the
    # KI-082 traffic motion test checks the collider's matrix branch.
    target_compile_definitions(mcla_guest_tiling_test PRIVATE
        MCLA_GTILE_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
    # l122: the one-tile rule and the transcription of sub_8217A470 against the generated body.
    target_compile_definitions(mcla_guest_single_tile_test PRIVATE
        MCLA_GST_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default"
        MCLA_GST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_compile_definitions(mcla_traffic_motion_test PRIVATE
        MCLA_TRAFMOT_GENERATED_DIR="${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
    add_executable(mcla_frame_signal_test EXCLUDE_FROM_ALL
        tests/mcla_frame_signal_test.cpp)
    target_include_directories(mcla_frame_signal_test PRIVATE src)
    target_compile_features(mcla_frame_signal_test PRIVATE cxx_std_23)
    # KI-049 (M9-006): pure Wine/Proton ancestor policy of the launcher fs guard.
    # KI-061: pure Vulkan device choice for the launcher-selected adapter.
    add_executable(mcla_vulkan_device_select_test EXCLUDE_FROM_ALL
        tests/mcla_vulkan_device_select_test.cpp)
    target_include_directories(mcla_vulkan_device_select_test PRIVATE src)
    target_compile_features(mcla_vulkan_device_select_test PRIVATE cxx_std_23)
    # M10-007 / KI-048: pure soft-cap decision, D3DKMT reader policy and MCLA_VRAM line.
    add_executable(mcla_vram_census_win_test EXCLUDE_FROM_ALL
        tests/mcla_vram_census_win_test.cpp)
    target_include_directories(mcla_vram_census_win_test PRIVATE src)
    target_compile_features(mcla_vram_census_win_test PRIVATE cxx_std_23)
    add_executable(mcla_wine_path_policy_test EXCLUDE_FROM_ALL
        tests/mcla_wine_path_policy_test.cpp)
    target_include_directories(mcla_wine_path_policy_test PRIVATE src)
    target_compile_features(mcla_wine_path_policy_test PRIVATE cxx_std_23)
    add_executable(mcla_portable_path_policy_test EXCLUDE_FROM_ALL
        tests/mcla_portable_path_policy_test.cpp)
    target_include_directories(mcla_portable_path_policy_test PRIVATE src)
    target_compile_features(mcla_portable_path_policy_test PRIVATE cxx_std_23)
    add_executable(mcla_launcher_profile_policy_test EXCLUDE_FROM_ALL
        tests/mcla_launcher_profile_policy_test.cpp)
    target_include_directories(mcla_launcher_profile_policy_test PRIVATE src)
    target_compile_features(mcla_launcher_profile_policy_test PRIVATE cxx_std_23)
    foreach(policy_test IN ITEMS launcher_library_codec launcher_preferences managed_config_policy)
        add_executable(mcla_${policy_test}_test EXCLUDE_FROM_ALL tests/mcla_${policy_test}_test.cpp)
        target_include_directories(mcla_${policy_test}_test PRIVATE src)
    endforeach()
    add_executable(mcla_portable_adapter_policy_test EXCLUDE_FROM_ALL
        tests/mcla_portable_adapter_policy_test.cpp)
    target_include_directories(mcla_portable_adapter_policy_test PRIVATE src)
    target_compile_features(mcla_portable_adapter_policy_test PRIVATE cxx_std_23)
    # KI-097: adapter identity (LUID text, receipt lines) shared by the launchers and the host.
    add_executable(mcla_launcher_adapter_identity_test EXCLUDE_FROM_ALL
        tests/mcla_launcher_adapter_identity_test.cpp)
    target_include_directories(mcla_launcher_adapter_identity_test PRIVATE src)
    target_compile_features(mcla_launcher_adapter_identity_test PRIVATE cxx_std_23)
    if(WIN32)
        add_executable(mcla_portable_child_fixture EXCLUDE_FROM_ALL
            tests/mcla_portable_child_fixture_win.cpp)
        target_compile_features(mcla_portable_child_fixture PRIVATE cxx_std_23)
    endif()
    add_executable(mcla_readback_cost_sample_test EXCLUDE_FROM_ALL
        tests/mcla_readback_cost_sample_test.cpp)
    target_include_directories(mcla_readback_cost_sample_test PRIVATE src)
    target_compile_features(mcla_readback_cost_sample_test PRIVATE cxx_std_23)
    add_executable(mcla_cpp_runtime_probe EXCLUDE_FROM_ALL
        tests/mcla_cpp_runtime_probe.cpp)
    target_compile_features(mcla_cpp_runtime_probe PRIVATE cxx_std_23)
    if(WIN32)
        # Match Release consumers: /MD, never a static-CRT false positive.
        set_property(TARGET mcla_cpp_runtime_probe PROPERTY
            MSVC_RUNTIME_LIBRARY MultiThreadedDLL)
    endif()
endif()

set(MCLA_REXGLUE_VERSION "0.20.0.8")
if(DEFINED REXSDK_VERSION AND
   NOT REXSDK_VERSION STREQUAL "" AND
   NOT REXSDK_VERSION STREQUAL "${MCLA_REXGLUE_VERSION}")
    message(FATAL_ERROR
        "MCLA-R requires ReXGlue ${MCLA_REXGLUE_VERSION}; "
        "REXSDK_VERSION is '${REXSDK_VERSION}'.")
endif()
set(REXSDK_VERSION "${MCLA_REXGLUE_VERSION}" CACHE STRING
    "Exact ReXGlue SDK version required by MCLA-R")

include(generated/rexglue.cmake)

if(MCLA_BUILD_DIAGNOSTIC_TESTS AND WIN32)
    add_executable(mcla_frame_audit_rearm_test EXCLUDE_FROM_ALL
        tests/mcla_frame_audit_rearm_test.cpp)
    target_include_directories(mcla_frame_audit_rearm_test PRIVATE src)
    target_link_libraries(mcla_frame_audit_rearm_test PRIVATE rex::runtime)
    add_custom_command(TARGET mcla_frame_audit_rearm_test POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:mcla_frame_audit_rearm_test>
            $<TARGET_FILE_DIR:mcla_frame_audit_rearm_test>
        COMMAND_EXPAND_LISTS)
endif()

if(NOT DEFINED REXGLUE_ENTRYPOINT_GENERATED_SOURCES)
    message(STATUS
        "MCLA guest sources are absent; only the mcla_codegen target is available. "
        "Run codegen, then configure again to create the native target.")
    return()
endif()

set(MCLA_GENERATED_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
set(MCLA_EXPECTED_GENERATED_SOURCE_COUNT 65)
file(REAL_PATH "${MCLA_GENERATED_ROOT}" MCLA_GENERATED_ROOT_REAL)

list(LENGTH REXGLUE_ENTRYPOINT_GENERATED_SOURCES MCLA_GENERATED_SOURCE_COUNT)
set(MCLA_GENERATED_SOURCES_UNIQUE ${REXGLUE_ENTRYPOINT_GENERATED_SOURCES})
list(REMOVE_DUPLICATES MCLA_GENERATED_SOURCES_UNIQUE)
list(LENGTH MCLA_GENERATED_SOURCES_UNIQUE MCLA_GENERATED_SOURCE_UNIQUE_COUNT)
if(NOT MCLA_GENERATED_SOURCE_COUNT EQUAL MCLA_EXPECTED_GENERATED_SOURCE_COUNT OR
   NOT MCLA_GENERATED_SOURCE_UNIQUE_COUNT EQUAL MCLA_EXPECTED_GENERATED_SOURCE_COUNT)
    message(FATAL_ERROR
        "Expected ${MCLA_EXPECTED_GENERATED_SOURCE_COUNT} unique generated sources, got "
        "${MCLA_GENERATED_SOURCE_COUNT} entries / ${MCLA_GENERATED_SOURCE_UNIQUE_COUNT} unique.")
endif()

foreach(MCLA_GENERATED_SOURCE IN LISTS REXGLUE_ENTRYPOINT_GENERATED_SOURCES)
    if(NOT EXISTS "${MCLA_GENERATED_SOURCE}")
        message(FATAL_ERROR "Generated source is missing: ${MCLA_GENERATED_SOURCE}")
    endif()
    file(REAL_PATH "${MCLA_GENERATED_SOURCE}" MCLA_GENERATED_SOURCE_REAL)
    cmake_path(IS_PREFIX MCLA_GENERATED_ROOT_REAL "${MCLA_GENERATED_SOURCE_REAL}"
        NORMALIZE MCLA_GENERATED_SOURCE_CONTAINED)
    if(NOT MCLA_GENERATED_SOURCE_CONTAINED OR
       NOT MCLA_GENERATED_SOURCE_REAL MATCHES "[.]cpp$")
        message(FATAL_ERROR
            "Generated source is outside generated/default or is not C++: "
            "${MCLA_GENERATED_SOURCE}")
    endif()
endforeach()

if(NOT EXISTS "${MCLA_GENERATED_ROOT}/mcla_init.h")
    message(FATAL_ERROR "Generated initialization header is missing: generated/default/mcla_init.h")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${MCLA_GENERATED_ROOT}/sources.cmake")

# Sources
set(MCLA_SOURCES
    src/main.cpp
    src/mcla_app.cpp
    src/mcla_cursor_autohide_sdl.cpp
    src/mcla_diagnostic_triggers_sdl.cpp
    src/mcla_diagnostics.cpp
    src/mcla_logging.cpp
)

# M9 host hooks: M9-007 menu-state cap (overrides sub_822D29E8), KI-035 F10
# guest sampler, KI-026 F10 state block and default-off probe/watchdog,
# KI-037 photo-capture pipeline wait (overrides sub_8263D120, sub_8263D1E0 and
# sub_8263EAA8). M11-002: KI-056 album diagnostic (pass-through overrides of
# sub_8263CB78, sub_8263C8B0, sub_8263C9C8 and sub_8263DCF8; default off) and
# KI-066 pursuit block and transition log (default off). KI-071: guest XMA
# consume ledger (pass-through override of sub_823ED700; default off).
# M11-007d: guest lock probe and read-back completion at the lock
# (pass-through override of sub_82421CA0; default off). l83 KI-054:
# ambient-traffic frame delta probe and kick-time delta (overrides
# sub_826D9578, sub_826D95B0, sub_822A7E28, sub_826D75D8, sub_82387A18,
# sub_826FBA60 and sub_826FA8A8; both default off). l87 KI-060: XAudio
# engine-thread filter probe and native two-bank voice filter with its
# self-check (overrides sub_82146BE0, sub_82147738 and sub_823EC248; the probe
# and the self-check default off, the native filters on since l98). l89:
# native sub_82147738 too, and probe-only
# pass-through overrides of sub_823F4450, sub_823EFD30 and sub_823EE050.
# l93: time of day (overrides sub_822F1DB0 and sub_822F1518; the MCLA_TOD log
# is always on and read-only, the controls default off). l95: the FMA stage 0
# start-up benchmark (mcla_fma_bench, default off) and the host side of the
# SDK low-latency layer (resolved by name from rexruntime.dll; a no-op with an
# SDK without it). l106: guest MSAA off (overrides sub_822E4AB0 and
# sub_822E4CC8; default off). l107: guest tiling line and scene MSAA control
# (overrides sub_8217A470; the line always on, the control default off) and
# the KI-082 traffic motion probe (overrides sub_826FA0F8; default off).
list(APPEND MCLA_SOURCES
    src/mcla_album_probe.cpp
    src/mcla_ambient_dt_probe.cpp
    src/mcla_audio_filter.cpp
    src/mcla_fma_bench.cpp
    src/mcla_guest_sampler.cpp
    src/mcla_ki026_probe.cpp
    src/mcla_lock_probe.cpp
    src/mcla_low_latency_win.cpp
    src/mcla_menu_state.cpp
    src/mcla_photo_capture.cpp
    src/mcla_pursuit_probe.cpp
    src/mcla_tod.cpp
    src/mcla_guest_msaa.cpp
    src/mcla_guest_tiling.cpp
    src/mcla_guest_single_tile.cpp
    src/mcla_taa_probe.cpp
    src/mcla_traffic_motion.cpp
    src/mcla_xma_consume_probe.cpp)
# l89 KI-060: the native voice-filter kernels are scalar recurrences. SLP
# vectorization packs their independent operations into vectors with
# shuffles and lengthens the dependency chain (host benchmark: 1.0x instead
# of 1.3x for sub_82146BE0, 0.6x instead of 1.1x for the cascade channel), so
# it is off for this file; contraction is off as in MulAdd. The result bits do
# not depend on either option.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    set_source_files_properties(src/mcla_audio_filter.cpp PROPERTIES
        COMPILE_OPTIONS "-fno-slp-vectorize;-ffp-contract=off")
endif()

# M10-001 command-processor cost split (overrides sub_82411E98 and
# sub_82412F98 when the SDK has rex/perf/perf_split.h). The option is OFF by
# default and ON only for the owner-internal measurement build l53: it sets
# d3d12_perf_split=1 at graphics-plugin load unless the user set it.
option(MCLA_PERF_SPLIT_DEFAULT "Default the SDK d3d12_perf_split cost split ON (M10-001 l53)" OFF)
list(APPEND MCLA_SOURCES src/mcla_perf_split.cpp)
if(MCLA_PERF_SPLIT_DEFAULT)
    set_source_files_properties(src/mcla_perf_split.cpp PROPERTIES
        COMPILE_DEFINITIONS MCLA_PERF_SPLIT_DEFAULT=1)
endif()

# KI-047 diag v2 (M10-001 l54): sets the SDK d3d12_livery_diag2=true at
# graphics-plugin load unless the user set it. OFF by default; ON only for the
# owner-internal diagnostic build l54. With an SDK without the cvar (the
# pinned volunteer SDK) it only logs that the cvar is unavailable.
option(MCLA_LIVERY_DIAG2_DEFAULT "Default the SDK d3d12_livery_diag2 KI-047 diagnostics ON (l54)" OFF)
list(APPEND MCLA_SOURCES src/mcla_livery_diag.cpp)
if(MCLA_LIVERY_DIAG2_DEFAULT)
    set_source_files_properties(src/mcla_livery_diag.cpp PROPERTIES
        COMPILE_DEFINITIONS MCLA_LIVERY_DIAG2_DEFAULT=1)
endif()

# KI-047 fix candidate (M10-001 l55): sets the SDK
# d3d12_readback_sync_composite=true at graphics-plugin load (synchronous,
# fenced read-back of livery-composite resolves) unless the user set it or the
# host switch mcla_readback_sync_composite is false; such builds also read the
# per-user A/B override file (see src/mcla_readback_sync.h). OFF by default;
# ON only for the owner-internal build l55. Without the option nothing is read
# or written.
option(MCLA_READBACK_SYNC_COMPOSITE_DEFAULT "Default the SDK d3d12_readback_sync_composite KI-047 fix ON with the A/B override file (l55)" OFF)
list(APPEND MCLA_SOURCES src/mcla_readback_sync.cpp)
if(MCLA_READBACK_SYNC_COMPOSITE_DEFAULT)
    set_source_files_properties(src/mcla_readback_sync.cpp PROPERTIES
        COMPILE_DEFINITIONS MCLA_READBACK_SYNC_COMPOSITE_DEFAULT=1)
endif()

# Owner-internal developer overrides (M10 l57 CPU A/B): builds with this
# option read the per-user file
# %LocalAppData%\MCLA-R-Launcher-v1\mcla-dev-overrides.txt at game start
# (whitelisted name=true|false lines, see src/mcla_dev_overrides.h) and write
# those switches unless the command line set them. OFF by default; ON only for
# owner-internal measurement builds, never for volunteer builds. Without it
# nothing is read, and the single-line l55 file of
# MCLA_READBACK_SYNC_COMPOSITE_DEFAULT builds keeps working as before.
option(MCLA_DEV_OVERRIDES "Read the owner-internal A/B override file (l57; never for volunteer builds)" OFF)
list(APPEND MCLA_SOURCES src/mcla_dev_overrides.cpp)

# M10 volunteer speed-up defaults (l65, src/mcla_m10_defaults.h): at startup
# memory_watch_census=false; at graphics-plugin load
# d3d12_readback_sync_targeted, d3d12_readback_elide_unread,
# d3d12_wrm_event_wake and d3d12_replay_batched_wake true and
# d3d12_readback_gpu_timing false; under Wine/Proton only (l66, net negative
# on Windows) also memory_watch_disarm_bridge_safe_gaps=true at startup and
# shared_memory_upload_ahead_pages=16 at graphics-plugin load; since l94 on both platforms
# d3d12_frame_lead_strict=1 (KI-074 fix). Each only when the cvar exists, still holds
# its default and the owner override file did not write it (applied after the
# MCLA_DEV_OVERRIDES file, so owner A/B arms win); the two diagnostic switches
# stay at the SDK default in MCLA_DEV_OVERRIDES builds. OFF by default; ON for
# volunteer builds (with MCLA_READBACK_SYNC_COMPOSITE_DEFAULT, which the
# targeted wait needs). Without it the module compiles to empty calls.
option(MCLA_M10_SPEEDUP_DEFAULTS "Default the M10 SDK speed-up switches ON for volunteer builds (l65)" OFF)
list(APPEND MCLA_SOURCES src/mcla_m10_defaults.cpp)
if(MCLA_M10_SPEEDUP_DEFAULTS)
    set_source_files_properties(src/mcla_m10_defaults.cpp PROPERTIES
        COMPILE_DEFINITIONS MCLA_M10_SPEEDUP_DEFAULTS=1)
endif()

# M10-003: host log line with the shader store record counts at startup
# (src/mcla_shader_store_log.h; the store parser is src/mcla_shader_store_seed.h,
# which uses the SDK's xxhash.h header-only).
list(APPEND MCLA_SOURCES src/mcla_shader_store_log.cpp)

# M10 CPU task 1: native XDK D3D resource AddRef/Release (overrides
# sub_82422160 and sub_824221D8) and XAPI Interlocked* helpers (sub_821CE080,
# sub_821CE0A0, sub_821CE0D8, sub_821CE100, sub_821CE128) without the emulated
# interrupt lock. Default on; --mcla_native_d3d_refcount=false and
# --mcla_native_xapi_interlocked=false restore the generated bodies.
list(APPEND MCLA_SOURCES src/mcla_native_refcount.cpp)

# Measured-time game timer (docs/evidence/M8-001-timebox-20261025.md). It
# overrides sub_822D2478, so it stays out of builds where the diagnostic timer
# configuration probe owns that function.
option(MCLA_RAW_TIMER_DEFAULT_ON "Default the measured-time game timer ON" ON)
if(NOT MCLA_TIMER_CONFIG_PROBE)
    list(APPEND MCLA_SOURCES src/mcla_raw_timer.cpp)
    if(NOT MCLA_RAW_TIMER_DEFAULT_ON)
        set_source_files_properties(src/mcla_raw_timer.cpp PROPERTIES
            COMPILE_DEFINITIONS MCLA_RAW_TIMER_DEFAULT=0)
    endif()
endif()

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" MCLA_VERSION)
string(STRIP "${MCLA_VERSION}" MCLA_VERSION)

if(WIN32)
    list(APPEND MCLA_SOURCES src/mcla_native_crash_win.cpp)
    list(APPEND MCLA_SOURCES src/mcla_timer_resolution_win.cpp)
    list(APPEND MCLA_SOURCES src/mcla_texture_budget_win.cpp)
    # M10-007: MCLA_VRAM census D3DKMT perf data (gdi32 entry points at run time).
    list(APPEND MCLA_SOURCES src/mcla_vram_census_win.cpp)
    # KI-061: launcher GPU choice -> SDK vulkan_device (Vulkan backend only).
    list(APPEND MCLA_SOURCES src/mcla_vulkan_device_win.cpp)
else()
    list(APPEND MCLA_SOURCES src/mcla_native_crash_stub.cpp)
endif()

if(WIN32)
    add_executable(mcla WIN32 ${MCLA_SOURCES})
else()
    add_executable(mcla ${MCLA_SOURCES})
endif()

rexglue_setup_target(mcla GPU_PLUGINS xenos)
target_compile_definitions(mcla PRIVATE MCLA_VERSION="${MCLA_VERSION}")
if(MCLA_EXPERIMENTAL_F10_WGC)
    set(MCLA_IMAGE_PIN_HEADER "${CMAKE_CURRENT_BINARY_DIR}/mcla_image_helper_pin.h")
    add_custom_command(OUTPUT "${MCLA_IMAGE_PIN_HEADER}"
        COMMAND ${CMAKE_COMMAND}
            "-DINPUT=$<TARGET_FILE:mcla_diagnostic_image_helper>"
            "-DOUTPUT=${MCLA_IMAGE_PIN_HEADER}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/scripts/write-image-helper-pin.cmake"
        DEPENDS mcla_diagnostic_image_helper "${CMAKE_CURRENT_SOURCE_DIR}/scripts/write-image-helper-pin.cmake"
        VERBATIM)
    target_sources(mcla PRIVATE "${MCLA_IMAGE_PIN_HEADER}")
    set_source_files_properties(src/mcla_diagnostics.cpp PROPERTIES
        INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}"
        COMPILE_DEFINITIONS MCLA_EXPERIMENTAL_F10_WGC=1)
    target_link_libraries(mcla PRIVATE mcla_diagnostic_image_client)
endif()

if(MCLA_DEV_OVERRIDES)
    # Target-wide: mcla_readback_sync.cpp defers to the dev-override reader.
    target_compile_definitions(mcla PRIVATE MCLA_DEV_OVERRIDES=1)
endif()

if(WIN32)
    target_link_libraries(mcla PRIVATE psapi bcrypt gdi32 user32)
    if(MCLA_READBACK_SYNC_COMPOSITE_DEFAULT OR MCLA_DEV_OVERRIDES)
        # SHGetKnownFolderPath and CoTaskMemFree for the l55/l57 override file.
        target_link_libraries(mcla PRIVATE shell32 ole32)
    endif()
    add_library(mcla_build_lease STATIC
        src/mcla_build_lease_policy.cpp src/mcla_build_lease_network_win.cpp
        src/mcla_build_lease_runtime_win.cpp src/mcla_launcher_fs_win.cpp)
    target_include_directories(mcla_build_lease PUBLIC src)
    target_link_libraries(mcla_build_lease PUBLIC bcrypt winhttp shell32 ole32 uuid)
    if(MCLA_TEST_BUILD_EXPIRY)
        target_compile_definitions(mcla PRIVATE MCLA_TEST_BUILD_EXPIRY=1)
        target_link_libraries(mcla PRIVATE mcla_build_lease)
    endif()
    add_executable(mcla_crash_handler WIN32
        src/mcla_crash_handler_win.cpp
    )
    target_compile_features(mcla_crash_handler PRIVATE cxx_std_23)
    target_link_libraries(mcla_crash_handler PRIVATE dbghelp bcrypt shell32 user32)
    add_dependencies(mcla mcla_crash_handler)

    add_executable(mcla_portable_launcher
        src/mcla_portable_launcher_win.cpp
    )
    set_target_properties(mcla_portable_launcher PROPERTIES
        OUTPUT_NAME "Launch-MCLA")
    target_compile_features(mcla_portable_launcher PRIVATE cxx_std_23)
    target_link_libraries(mcla_portable_launcher PRIVATE bcrypt user32 dxgi d3d12)
    add_dependencies(mcla mcla_portable_launcher)

    set(MCLA_LAUNCHER_SOURCES
        src/mcla_launcher_controller_win.cpp src/mcla_launcher_ui_win.cpp
        src/mcla_launcher_store_win.cpp src/mcla_launcher_fs_win.cpp
        src/mcla_launcher_writable_root_win.cpp src/mcla_launcher_process_win.cpp
        src/mcla_launcher_snapshot_win.cpp src/mcla_launcher_build_win.cpp
        src/mcla_launcher_game_win.cpp src/mcla_diagnostic_export_win.cpp
        src/mcla_diagnostic_export_ui_win.cpp src/mcla_launcher_shader_seed_win.cpp)
    # M10-003 shader store seeding (src/mcla_launcher_shader_seed_win.h):
    # header-only XXH3 from the SDK submodule. MCLA_PREWARM_SEED_DEFAULT sets the
    # launcher default; MCLA_DEV_OVERRIDES launcher builds also read
    # prewarm_seed_store=true|false from the owner override file.
    set(MCLA_XXHASH_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/rexglue-sdk/thirdparty/xxHash")
    option(MCLA_PREWARM_SEED_DEFAULT "Launcher seeds a build's shader store from the other local stores (M10-003; ON only for owner-internal builds until the A/B)" OFF)
    set(MCLA_STORE_SEED_DEFINITIONS "")
    if(NOT MCLA_PREWARM_SEED_DEFAULT)
        list(APPEND MCLA_STORE_SEED_DEFINITIONS MCLA_PREWARM_SEED_DEFAULT=0)
    endif()
    if(MCLA_DEV_OVERRIDES)
        list(APPEND MCLA_STORE_SEED_DEFINITIONS MCLA_DEV_OVERRIDES=1)
    endif()
    if(MCLA_STORE_SEED_DEFINITIONS)
        set_source_files_properties(src/mcla_launcher_shader_seed_win.cpp PROPERTIES
            COMPILE_DEFINITIONS "${MCLA_STORE_SEED_DEFINITIONS}")
    endif()
    add_executable(mcla_internal_launcher WIN32 src/mcla_launcher_main_win.cpp ${MCLA_LAUNCHER_SOURCES})
    set_target_properties(mcla_internal_launcher PROPERTIES OUTPUT_NAME "MCLA-Launcher")
    target_include_directories(mcla_internal_launcher PRIVATE src
        third_party/rexglue-sdk/thirdparty/inja/third_party/include)
    target_include_directories(mcla_internal_launcher SYSTEM PRIVATE "${MCLA_XXHASH_INCLUDE_DIR}")
    target_link_libraries(mcla_internal_launcher PRIVATE bcrypt user32 gdi32 shell32 ole32 uuid dxgi d3d12)
    target_link_libraries(mcla_internal_launcher PRIVATE mcla_build_lease)
    # Local, explicit metadata projection only. Not part of volunteer staging yet.
    add_executable(mcla_diagnostic_export_win EXCLUDE_FROM_ALL
        src/mcla_diagnostic_export_main_win.cpp src/mcla_diagnostic_export_win.cpp
        src/mcla_launcher_fs_win.cpp src/mcla_launcher_writable_root_win.cpp)
    set_target_properties(mcla_diagnostic_export_win PROPERTIES OUTPUT_NAME "MCLA-Export-Metadata")
    target_include_directories(mcla_diagnostic_export_win PRIVATE src
        third_party/rexglue-sdk/thirdparty/inja/third_party/include)
    target_link_libraries(mcla_diagnostic_export_win PRIVATE bcrypt shell32 ole32 uuid)

    if(MCLA_BUILD_DIAGNOSTIC_TESTS)
        add_executable(mcla_build_lease_policy_test EXCLUDE_FROM_ALL tests/mcla_build_lease_policy_test.cpp)
        target_link_libraries(mcla_build_lease_policy_test PRIVATE mcla_build_lease)
        add_executable(mcla_build_lease_network_win_test EXCLUDE_FROM_ALL tests/mcla_build_lease_network_win_test.cpp)
        target_link_libraries(mcla_build_lease_network_win_test PRIVATE mcla_build_lease)
        add_executable(mcla_build_lease_runtime_win_test EXCLUDE_FROM_ALL
            tests/mcla_build_lease_runtime_win_test.cpp src/mcla_build_lease_runtime_win.cpp)
        target_compile_definitions(mcla_build_lease_runtime_win_test PRIVATE MCLA_BUILD_LEASE_RUNTIME_TESTING)
        target_link_libraries(mcla_build_lease_runtime_win_test PRIVATE mcla_build_lease)
        add_executable(mcla_build_lease_probe_win EXCLUDE_FROM_ALL tests/mcla_build_lease_probe_win.cpp)
        target_link_libraries(mcla_build_lease_probe_win PRIVATE mcla_build_lease)
        add_executable(mcla_launcher_fs_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_fs_win_test.cpp src/mcla_launcher_fs_win.cpp)
        target_include_directories(mcla_launcher_fs_win_test PRIVATE src)
        target_link_libraries(mcla_launcher_fs_win_test PRIVATE bcrypt)
        add_executable(mcla_launcher_ui_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_ui_win_test.cpp src/mcla_launcher_ui_win.cpp
            src/mcla_diagnostic_export_ui_win.cpp)
        target_include_directories(mcla_launcher_ui_win_test PRIVATE src)
        target_link_libraries(mcla_launcher_ui_win_test PRIVATE user32 gdi32 shell32 ole32 uuid)
        add_executable(mcla_launcher_process_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_process_win_test.cpp src/mcla_launcher_process_win.cpp)
        target_include_directories(mcla_launcher_process_win_test PRIVATE src)
        target_compile_definitions(mcla_launcher_process_win_test PRIVATE MCLA_LAUNCHER_PROCESS_TEST_SEAM)
        add_executable(mcla_launcher_store_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_store_win_test.cpp src/mcla_launcher_store_win.cpp src/mcla_launcher_fs_win.cpp src/mcla_launcher_writable_root_win.cpp)
        target_include_directories(mcla_launcher_store_win_test PRIVATE src)
        target_link_libraries(mcla_launcher_store_win_test PRIVATE bcrypt shell32 ole32 uuid)
        add_executable(mcla_launcher_build_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_build_win_test.cpp src/mcla_launcher_build_win.cpp src/mcla_launcher_fs_win.cpp)
        target_include_directories(mcla_launcher_build_win_test PRIVATE src)
        target_link_libraries(mcla_launcher_build_win_test PRIVATE bcrypt)
        add_executable(mcla_launcher_snapshot_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_snapshot_win_test.cpp src/mcla_launcher_snapshot_win.cpp src/mcla_launcher_fs_win.cpp)
        target_include_directories(mcla_launcher_snapshot_win_test PRIVATE src)
        target_compile_definitions(mcla_launcher_snapshot_win_test PRIVATE MCLA_LAUNCHER_SNAPSHOT_TEST_SEAM)
        target_link_libraries(mcla_launcher_snapshot_win_test PRIVATE bcrypt)
        add_executable(mcla_launcher_game_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_game_win_test.cpp src/mcla_launcher_game_win.cpp src/mcla_launcher_fs_win.cpp)
        target_include_directories(mcla_launcher_game_win_test PRIVATE src)
        target_compile_definitions(mcla_launcher_game_win_test PRIVATE MCLA_LAUNCHER_GAME_TESTING)
        target_link_libraries(mcla_launcher_game_win_test PRIVATE bcrypt)
        add_executable(mcla_launcher_import_policy_test EXCLUDE_FROM_ALL tests/mcla_launcher_import_policy_test.cpp)
        add_executable(mcla_launcher_capabilities_test EXCLUDE_FROM_ALL tests/mcla_launcher_capabilities_test.cpp)
        target_include_directories(mcla_launcher_capabilities_test PRIVATE src)
        target_include_directories(mcla_launcher_import_policy_test PRIVATE src
            third_party/rexglue-sdk/thirdparty/inja/third_party/include)
        add_executable(mcla_session_report_test EXCLUDE_FROM_ALL tests/mcla_session_report_test.cpp)
        target_include_directories(mcla_session_report_test PRIVATE src)
        add_executable(mcla_shared_read_copy_win_test EXCLUDE_FROM_ALL tests/mcla_shared_read_copy_win_test.cpp)
        target_include_directories(mcla_shared_read_copy_win_test PRIVATE src)
        add_executable(mcla_diagnostic_export_policy_test EXCLUDE_FROM_ALL tests/mcla_diagnostic_export_policy_test.cpp)
        target_include_directories(mcla_diagnostic_export_policy_test PRIVATE src
            third_party/rexglue-sdk/thirdparty/inja/third_party/include)
        add_executable(mcla_diagnostic_export_win_test EXCLUDE_FROM_ALL
            tests/mcla_diagnostic_export_win_test.cpp src/mcla_diagnostic_export_win.cpp
            src/mcla_launcher_fs_win.cpp src/mcla_launcher_writable_root_win.cpp)
        target_include_directories(mcla_diagnostic_export_win_test PRIVATE src
            third_party/rexglue-sdk/thirdparty/inja/third_party/include)
        target_link_libraries(mcla_diagnostic_export_win_test PRIVATE bcrypt shell32 ole32 uuid)
        target_compile_definitions(mcla_diagnostic_export_win_test PRIVATE MCLA_DIAGNOSTIC_EXPORT_TESTING)
        add_executable(mcla_diagnostic_export_ui_win_test EXCLUDE_FROM_ALL
            tests/mcla_diagnostic_export_ui_win_test.cpp src/mcla_diagnostic_export_ui_win.cpp)
        target_include_directories(mcla_diagnostic_export_ui_win_test PRIVATE src)
        target_link_libraries(mcla_diagnostic_export_ui_win_test PRIVATE user32 gdi32 shell32 ole32 uuid)
        add_executable(mcla_launcher_controller_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_controller_win_test.cpp ${MCLA_LAUNCHER_SOURCES})
        target_include_directories(mcla_launcher_controller_win_test PRIVATE src
            third_party/rexglue-sdk/thirdparty/inja/third_party/include)
        target_include_directories(mcla_launcher_controller_win_test SYSTEM PRIVATE "${MCLA_XXHASH_INCLUDE_DIR}")
        target_compile_definitions(mcla_launcher_controller_win_test PRIVATE
            MCLA_LAUNCHER_CONTROLLER_TESTING MCLA_LAUNCHER_GAME_TESTING)
        target_link_libraries(mcla_launcher_controller_win_test PRIVATE bcrypt user32 gdi32 shell32 ole32 uuid dxgi d3d12)
        target_link_libraries(mcla_launcher_controller_win_test PRIVATE mcla_build_lease)
        add_executable(mcla_launcher_host_probe_win EXCLUDE_FROM_ALL
            tests/mcla_launcher_host_probe_win.cpp ${MCLA_LAUNCHER_SOURCES})
        target_include_directories(mcla_launcher_host_probe_win PRIVATE src
            third_party/rexglue-sdk/thirdparty/inja/third_party/include)
        target_include_directories(mcla_launcher_host_probe_win SYSTEM PRIVATE "${MCLA_XXHASH_INCLUDE_DIR}")
        target_compile_definitions(mcla_launcher_host_probe_win PRIVATE MCLA_LAUNCHER_HOST_LIFECYCLE_TEST)
        target_link_libraries(mcla_launcher_host_probe_win PRIVATE bcrypt user32 gdi32 shell32 ole32 uuid dxgi d3d12)
        target_link_libraries(mcla_launcher_host_probe_win PRIVATE mcla_build_lease)
        add_executable(mcla_render_target_probe_win EXCLUDE_FROM_ALL
            tests/mcla_render_target_probe_win.cpp
            src/mcla_launcher_build_win.cpp src/mcla_launcher_game_win.cpp
            src/mcla_launcher_process_win.cpp src/mcla_launcher_fs_win.cpp)
        target_include_directories(mcla_render_target_probe_win PRIVATE src)
        target_link_libraries(mcla_render_target_probe_win PRIVATE
            mcla_build_lease bcrypt user32 dxgi d3d12)
        add_executable(mcla_launcher_import_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_import_win_test.cpp ${MCLA_LAUNCHER_SOURCES})
        target_include_directories(mcla_launcher_import_win_test PRIVATE src
            third_party/rexglue-sdk/thirdparty/inja/third_party/include)
        target_include_directories(mcla_launcher_import_win_test SYSTEM PRIVATE "${MCLA_XXHASH_INCLUDE_DIR}")
        # M10-003: pure store parser/merger and the Windows seeding pass.
        add_executable(mcla_shader_store_seed_test EXCLUDE_FROM_ALL tests/mcla_shader_store_seed_test.cpp)
        target_include_directories(mcla_shader_store_seed_test PRIVATE src)
        target_include_directories(mcla_shader_store_seed_test SYSTEM PRIVATE "${MCLA_XXHASH_INCLUDE_DIR}")
        target_compile_features(mcla_shader_store_seed_test PRIVATE cxx_std_23)
        add_executable(mcla_launcher_shader_seed_win_test EXCLUDE_FROM_ALL
            tests/mcla_launcher_shader_seed_win_test.cpp src/mcla_launcher_shader_seed_win.cpp
            src/mcla_launcher_fs_win.cpp)
        target_include_directories(mcla_launcher_shader_seed_win_test PRIVATE src)
        target_include_directories(mcla_launcher_shader_seed_win_test SYSTEM PRIVATE "${MCLA_XXHASH_INCLUDE_DIR}")
        target_link_libraries(mcla_launcher_shader_seed_win_test PRIVATE bcrypt)
        if(MCLA_STORE_SEED_DEFINITIONS)
            target_compile_definitions(mcla_launcher_shader_seed_win_test PRIVATE ${MCLA_STORE_SEED_DEFINITIONS})
        endif()
        target_link_libraries(mcla_launcher_import_win_test PRIVATE bcrypt user32 gdi32 shell32 ole32 uuid dxgi d3d12)
        target_link_libraries(mcla_launcher_import_win_test PRIVATE mcla_build_lease)
        add_executable(mcla_launcher_ui_render_win EXCLUDE_FROM_ALL
            tests/mcla_launcher_ui_render_win.cpp src/mcla_launcher_ui_win.cpp
            src/mcla_diagnostic_export_ui_win.cpp)
        target_include_directories(mcla_launcher_ui_render_win PRIVATE src)
        target_link_libraries(mcla_launcher_ui_render_win PRIVATE user32 gdi32 shell32 ole32 uuid gdiplus)
    endif()
endif()

# Ship a discoverable host-configuration template without overwriting the
# user's mcla.toml or changing command-line-driven test roots.
add_custom_command(TARGET mcla POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/config/mcla.toml.example"
        "$<TARGET_FILE_DIR:mcla>/mcla.toml.example"
    VERBATIM)
