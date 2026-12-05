# M11 volunteer tester report on l117v (received 2026-12-05)

Read-only analysis of two F10 packages from a volunteer tester (raw copy, save items not extracted:
private/tester-bugs-20261205/). Untrusted input: only text and JSON were read; frame.bmp and the
video were decoded with ffmpeg into a scratch folder. No build, test or game run.

## Identity

- Build manifest 8BCFDD657A1C00878EE8F9C6A4EC3FCF2048D7787823D620115E6F26AECC798C = l117v
  (host 0.20.37.0, SDK v0.20.0.12 = d889a16). Platform windows (D3D12 backend, WASAPI audio, PDH
  counters: native Windows, not Wine/Proton). Mode stock (30 fps), 1920x1080 fullscreen, render
  target 1920x1080 (guest 960x540 at 2x2 scale, scene 2x MSAA, one tile).
- GPU model not recorded: local video memory budget 9,285 MB, core up to 2,100 MHz, memory clock
  9,501 MHz, 52-56 C. CPU: 16 logical, 3.7 GHz nominal, 4.0 GHz effective.
- One session, 19:02:44-19:16:24 UTC (13 min 40 s, exit code 0; the tester said about 20 minutes).
  Wheel: Thrustmaster VID 0x044F PID 0xB66E (T300RS), the only active device (1 transition).
- Tester summary (against l81v): better overall, noticeably fewer freezes, fps stable, FFB no
  longer dropped out, FFB more interesting but still like gamepad rumble rather than real FFB
  (expected: the game's own effect set).

## Package live-20261130T190523Z-2040-1 (cockpit needles), with a video

Video: 12.6 s, 1920x1080, 60 fps, every game frame shown twice (game at 30 fps). Free roam,
cockpit view, dusk (dashboard clock 6:39-6:40 PM; state hour 18.67, night=1), 46-65 mph on Wilcox
Ave. A per-frame count of needle pixels in the cluster crop (x 660-1220, y 850-1050) and a visual
check of every candidate frame found two events (the dips at 0-2.4 s and 7.2-8.4 s are the
driver's hand over the cluster):

| Video time | Game frames | What is missing |
|---|---|---|
| 5.133 s | 1 | tach needle and the clock LCD digits |
| 5.167-5.217 s | 2 | both needles and both odometer digit strips |
| 5.25 s | 1+ | upper odometer strip only (needles back) |
| 11.433 s | 1 | tach needle only |
| 11.467 s | 1 | both needles, both odometer strips and the clock digits |

Everything else is intact in those frames: gauge faces and scale numbers, the yellow redline,
the world, the rear-view mirror housing, the HUD (minimap, HUD tach arc, speed, gear, street
name). No needle frozen at an old angle, no element drawn in a wrong place was seen. "A few
seconds" in the report is the spacing of the blinks (about one per 6 s here), each lasting
67-100 ms. Representative crops (scratch only, not committed): cluster before/during event 1,
cluster during event 2, two full frames normal against glitch.

Timing: the dashboard clock turns 6:40 at about 10.0 s of the video and the state reaches hour
18.6667 at about 20:05:24.2 local, so the video covers about 20:05:14-20:05:27 local; event 1 is
near 20:05:19.3, event 2 near 20:05:25.6 (after the F10 at 20:05:23.92). The log tail
(20:05:03-20:05:23, 447 lines, 410 of them MCLA_LIVERY_DIAG2) has no warning or error, no
freeze, hitch or device line; a focus-gained at 20:05:11.86 (the recorder; 1,887 unfocused frames
in the session) resumed the spring, constant and damper. F10 minute counters: 29.4 fps over
120 s; texture memo v2 on (verify off, so `mismatch=0` proves nothing), RT memo on (verify off),
register-write skip on (verify off), transfer elision on, extent bound on with resolve-only
deferred claims, readback misses 9, forced 10. No MCLA_VB/MCLA_VB_STALE counters: they first
exist in l118 (d889a16 has none).

Candidates: see KI-091. Against KI-088 in its simplest form: stale bytes of the same buffer would
show the previous needle (no visible change at 30 fps), so vanishing needs the address to have
held other geometry before (a per-frame linear allocator would do it). For KI-088: the in-sync
skip is live in this game, slot 95, from 80 B (one quad) upward, 0.18-0.32 hits per frame; the
missing elements are exactly per-frame CPU-written quads; the symptom heals by itself when another
request covers the pages. Our project has never driven in cockpit view in a recorded test.

Owner reproduction (5 minutes per arm, l121, stock mode, any car in cockpit view, free roam in
town at 40-60 mph, screen recording at 60 fps; expect about one blink per 5-10 s):
1. pc/default (l121 defaults, KI-088 fix on): no blink in 5 minutes points at KI-088 (or another
   l118-l121 change); read `vb_insync_skip_invalid` per minute against a chase-camera minute.
2. pc/vb-old (only the KI-088 fix off): blinks return = KI-088 confirmed.
3. If step 1 still blinks: pc/levers-off (texture memo v2, RT memo, register-write skip off),
   then pc/gpu-old (force_hidef, elision, extent off), then pc/strict-off, then pc/verify-all
   (the mismatch counters of the memo and skip levers). Blinking with all of them off: the game
   or an older defect; ask the tester whether cockpit view blinked on l81v.

## Package live-20261130T191545Z-2040-4 (vibration after repair)

FFB history (state.json wheel section, 20:14:57-20:15:45) and log tail (20:15:31-20:15:45):

- 20:14:57.78-.85: finite starts slot 4 (square) and 5 (constant): impacts; start-suppressed
  slot 3 (damper) and slot 6 (square): the game re-starts them, the wheel reports them playing.
- 20:14:58.18: resync reason=burst of slots 1, 2, 3, 6.
- 20:15:03.05: start-suppressed slot 6. 20:15:18.2 and 20:15:28.2: periodic resyncs 1, 2, 3, 6.
  20:15:22.7: start-suppressed slots 2 and 3 (race end).
- 20:15:31.2-31.6: save written twice (race result and repair).
- 20:15:34.91: menu state "game running"; 20:15:34.95: resync reason=host:resume of 1, 2, 3, 6.
- 20:15:37.65: start-suppressed slot 6: the game asks for slot 6 again in free roam.
- 20:15:44.95: periodic resync 1, 2, 3, 6. 20:15:45.67: F10 via wheel L2.
- No `action=stop`, no `update-change`, `first-update` or `create` line for any slot, no
  DEVICE_CONTROL, no `rearm`, no error. Package 1 (20:05) listed only slots 1-3, so slot 6 was
  started between 20:05:24 and 20:14:57, consistent with the damage onset.

Code path (SDK d889a16): `XInputSetState` to a wheel returns success without output
(`sdl_input_driver.cpp:465-470`); wheel forces come only from the XInputdFF hooks
(`xboxkrnl_hid.cpp`): SetEffect (create), UpdateEffect (SDL_UpdateHapticEffect), EffectOperation
(start/stop of every entry). DeviceControl (logged), SetDeviceGain, SetRumble and CancelIo are
success no-ops. An infinite effect stays running until the game stops it; the host re-runs it only
while it believes it running (resync on burst end, host signals and every 10 s; status re-arm).
The game started slot 6 itself after the repair, so the host did not invent the vibration; it
would hide a game-side stop only if the game used one of the no-op exports. In the l46 packages
slot 6 (magnitude 38 of 127, period 100 ms, gain 40 %) was also never updated: the game drives it
by start/stop, so a decay watchdog would be wrong.

What decides: the full session log (slot 6 `create` parameters and time, any stop, DEVICE_CONTROL
or XINPUTD_FF_AUDIT line around the repair); or a repeat with wheel L2 at the damage, after the
repair, after a pause/unpause and after the garage. A gamepad repeat (does pad rumble also persist
after a repair) tells the game's intent without a wheel. Minimal safe fix only if a no-op export
shows up at the repair: implement that command (DeviceControl stop-all/reset, or gain 0) for the
wheel; otherwise none (game behaviour).

## Positive findings

- KI-022: no centering or vibration loss reported in a 13.7-minute session with a race; the
  v0.20.0.4 resync is visibly active (periodic, burst, host:resume) without errors or limits.
- KI-072 / freezes: tester reports noticeably fewer freezes and stable fps against l81v.
- KI-087: lead guard relaxed, no lead-2 frames.

## Log note

About 16 lines per second of MCLA_LIVERY_DIAG2 fill the 256 KB F10 log tail, so it covers only
14-20 s. That hid the start of both bugs here. Consider rate-limiting that diagnostic in volunteer
builds or keeping the FFB/input lines in a separate ring in the F10 state.
