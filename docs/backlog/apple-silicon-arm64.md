# Apple Silicon / ARM64 optimization backlog

Status: future platform track; preserve while x86-64/Steam Deck work continues.

Primary reference: Whatcookie, [PS3 emulation is fast on ARM now](https://www.youtube.com/watch?v=-aI_XEwmKFk), plus the corresponding [RPCS3 release history](https://github.com/RPCS3/rpcs3/releases).

## Transferable ARM64 work

The RPCS3 work is relevant to a possible Apple Silicon port because it shows where generic LLVM IR can lower poorly on ARM and where architecture-specific lowering can materially improve performance and power. Do not copy instruction sequences without proving Xbox 360 guest semantics and measuring generated AArch64 code.

1. **Host timer and busy-wait calibration**
   - Identify every host counter used by translated wait loops and derive thresholds from its real frequency.
   - Never carry x86 TSC constants to ARM64 unchanged.
   - Before changing the existing MCLA completion poll, identify the writer, units, wrap behavior and synchronization semantics of the guest thread field at `+0x58`.

2. **Pause/yield lowering**
   - Do not translate x86 `pause` to ARM `yield` by name alone.
   - Evaluate `ISB`, `WFE`/`SEV`, or an OS wait according to the actual producer/consumer protocol and Apple ARM behavior.
   - Measure latency, host CPU, package power and missed-wake safety independently.

3. **VMX/AltiVec shuffle lowering**
   - Audit Xbox 360 `vperm` and related byte-shuffle operations for direct AArch64 `TBL`/`TBX` implementations.
   - Add constant-mask and splat fast paths before a fully general fallback.
   - Keep a reference implementation and randomized differential tests because selector, zero-fill and lane semantics differ between guest VMX and host instructions.

4. **Vector compare, mask and gather-bit operations**
   - Look for LLVM scalarization or long generic sequences in compare-to-mask, gather bits, byte sums and checksum operations.
   - Evaluate NEON/SVE2 dot-product or multiply-accumulate forms when they match exact integer semantics and the target feature is present.

5. **Variable shifts and rotates**
   - Express masked and out-of-range guest behavior explicitly; do not depend on LLVM poison/undefined shift behavior.
   - On SVE2-capable hosts, evaluate `XAR` and native variable-shift patterns; retain NEON and scalar fallbacks for Apple CPUs without the required SVE generation.

6. **Floating-point lowering**
   - Use FMA only where the guest instruction is fused by specification or differential tests prove the required rounding behavior.
   - Audit min/max, NaN, signed-zero and comparison semantics before substituting native ARM instructions.

7. **Feature detection and multiversioning**
   - Report exact ARM64 features to LLVM and select specialized implementations at runtime or package build time.
   - Maintain a conservative baseline path; Apple Silicon generations must not be assumed to expose the same NEON/SVE/SVE2/I8MM features as Android ARM systems.

8. **Hardware-assisted waiting**
   - Prototype cache-line/event waits only after mapping the real ownership protocol.
   - Avoid the rejected MCLA `WaitOnAddress` design's producer-side callback, lock and waiter scan overhead; a future design needs a direct or lock-free notification path.

9. **Loop layout and instruction-cache pressure**
   - Compare rolled and unrolled hot loops. Smaller code can beat aggressive unrolling when the translated program already stresses the instruction cache.
   - First candidates remain the LZX aligned-block decoder and hot audio/DSP loops, with exact-state and output tests.

## What also applies to the current x86-64 work

The architecture-specific instructions differ, but the workflow applies now: map sampled hot guest addresses to generated host assembly, identify expensive or scalarized lowering, build a bit-exact differential microbenchmark, then validate the candidate in the game. The first x86-64 audit should cover VMX shuffles, variable shifts/rotates, compare masks, LZX loop layout and the audio/DSP chain.

The existing Steam Deck results remain authoritative for current decisions: naive yielding, timed sleeping and the first address-wait implementation did not improve the game; the completion threshold is not yet proven to be a host timer; and CPU improvements must be checked against APU power and GPU saturation rather than assumed to raise frame rate.
