# CRAYCHILD LDR Fairchild 670 — current engineering status

Branch: `dev/precompile-finalization-dsp`

This document is an evidence ledger, not a release declaration.

## Verified source changes

- WDF ideal-voltage-source scattering propagates the same-sample affine wave relation through series and parallel adaptors. Regressions cover a Thevenin source in series, an ideal clamp in parallel, and the nonlinear 6386/WDF boundary.
- The tube stage fails closed on non-converged samples; invalid samples are zeroed and coupled cathode state is reset rather than partially committed.
- Physical 33 Ω plate/sensing and 705 Ω cathode/balance resistors are explicit WDF elements. The WDF voltage-source reference resistance is not treated as a physical resistor.
- The no-signal 6386 test checks positive plate voltage, negative grid-to-cathode bias, and per-section dissipation/current below the GE ET-T1113 limits used by the model (1.5 W / 18 mA). This is a bounded candidate operating point, not proof that the original hardware's exact quiescent bias has been reproduced.
- The six timing switch component configurations are tested against the cited DAFx-12 table. Additional regressions check fixed-release behaviour in positions 1–4 and program-dependent hold behaviour in positions 5–6. These are behavioural regressions, not measured manual attack/release curves.
- The HS-52 polarity is not a generic catalogue connection: a 2014 original-transformer discussion reports the 670 wires it out of phase and reverses primary terminal numbering in the schematic to compensate for the inverting 6386 stage. This is secondary evidence only; exact pin-to-dot mapping still needs a schematic trace.
- The output-transformer ratio hypotheses are now separated by evidence: DAFx-12 remains 9:1 full CT (4.5:1 per arm), Sowter replacement remains separate, and the reported original Triad HS-52 has manufacturer-catalog 5.6:1 overall P.P. CT ratio (2.8:1 per primary half against the full secondary). Original pin polarity, winding dots and shared-secondary coupling remain unimplemented.
- The factory VST3 program has a non-empty name (`Default`), satisfying the Steinberg program-list requirement.

## CI evidence

- Latest Windows Server 2022 x64 run passed on commit `6a3769a2d67d1ccc4567c0d711b0dda3adc12132`: [run 46921117501](https://github.com/elcrayldr/CRAYCHILD-LDR/actions/runs/46921117501).
- Build succeeded; CTest passed **4/4** (`dsp`, `stage`, `dafx_signal`, `limiter`); the Steinberg VST3 Validator reported **537 tests passed, 0 failed**; the Windows x64 VST3 bundle was produced and uploaded.
- This is build/package/validator evidence only. It does not certify the physical circuit model or active DSP path.
- Latest oversampling sweep (48 kHz, 997/7301/13111 Hz multitone, 0.8 V peak total; aligned RMS error versus the 16x FIR reference, not absolute alias power):
  - 1x: 147.077 µs/base-sample; latency 0; residual −24.43 dB
  - 2x: 289.966 µs/base-sample; latency 49; residual −39.26 dB
  - 4x: 581.047 µs/base-sample; latency 61; residual −16.39 dB
  - 8x: 1155.026 µs/base-sample; latency 65; residual −35.26 dB
  - 16x: 2312.976 µs/base-sample; latency 67; reference only
- The corrected selection logic excludes the 16x reference. Result: **NONE** of 1x/2x/4x/8x meets the −70 dB candidate target. The non-monotonic 4x residual and reported CPU cost require benchmark/method review; no final oversampling factor is selected.
- FL Studio 26.1.7 and Cubase 13 host loading, automation, save/restore, sample-rate/block-size changes, CPU and long-session tests remain external DAW checks.

## Critical blockers — not closed

1. **6386 polarity and exact DC operating point:** the candidate no-signal solution and GE maximum-rating guards are covered, but the original schematic's full branch polarity/current references and factory quiescent point have not been independently measured or fully traced.
2. **Push-pull/output transformer:** the per-arm ratio now reflects the HS-52 manufacturer 5.6:1 overall ratio in the original-iron hypothesis, while the DAFx paper retains its separate 4.5:1 per-arm setting. The current two one-port half models still do not implement shared mutual flux, the common centre tap, shared secondary current/load, winding-dot polarity or measured leakage/magnetising behaviour.
3. **Sidechain:** the DAFx sidechain candidate is not integrated into the active processor. The active processor still uses the legacy calibrated gain-law limiter path. There is no verified end-to-end tube/sidechain path and no proof against double compression.
4. **Timing:** qualitative fixed/program-dependent response tests pass, but the six attack/release curves have not been digitised and calibrated against manual traces or measured hardware.
5. **Oversampling:** latest corrected sweep selected NONE below 16x for the −70 dB residual target. Residual is only a convergence proxy; the 4x result is non-monotonic, and reported CPU cost is not suitable to accept without review. No factor is approved.
6. **Processor integration/regression:**** the new signal stage is not connected to the active audio path. The legacy path remains active and must be retained for A/B until the physical engine is calibrated.
7. **DAW validation:** FL Studio 26.1.7 and Cubase 13 still need host-side loading, stereo/LR and LAT/VERT checks, automation, state restore, sample-rate/block-size changes, CPU and long-session tests.

## Next engineering gate

Review the oversampling benchmark's normalization, alignment, CPU units and non-monotonic 4x result; do not lower the −70 dB criterion merely to force a selection. Continue the circuit work with a shared centre-tapped multiwinding output transformer, independently trace the tube branch polarity/DC point, and integrate the sidechain exactly once. Keep the legacy engine active for A/B until the physical engine is calibrated and passes regression. Final factor selection must be based on a validated convergence measure and target-CPU cost.