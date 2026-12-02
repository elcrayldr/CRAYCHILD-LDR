# CRAYCHILD LDR Fairchild 670 — current engineering status

Branch: `dev/precompile-finalization-dsp`

This document is an evidence ledger, not a release declaration.

## Verified source changes

- WDF ideal-voltage-source scattering propagates the same-sample affine wave relation through series and parallel adaptors. Regressions cover a Thevenin source in series, an ideal clamp in parallel, and the nonlinear 6386/WDF boundary.
- The tube stage fails closed on non-converged samples; invalid samples are zeroed and coupled cathode state is reset rather than partially committed.
- Physical 33 Ω plate/sensing and 705 Ω cathode/balance resistors are explicit WDF elements. The WDF voltage-source reference resistance is not treated as a physical resistor.
- The no-signal 6386 test checks positive plate voltage, negative grid-to-cathode bias, and per-section dissipation/current below the GE ET-T1113 limits used by the model (1.5 W / 18 mA). This is a bounded candidate operating point, not proof that the original hardware's exact quiescent bias has been reproduced.
- The six timing switch component configurations are tested against the cited DAFx-12 table. Additional regressions check fixed-release behaviour in positions 1–4 and program-dependent hold behaviour in positions 5–6. These are behavioural regressions, not measured manual attack/release curves.
- The output-transformer one-port convention is explicit: a 9:1 full centre-tapped ratio becomes 4.5:1 per primary half against the full secondary. Original HS-52 ratio and winding connection remain unverified; the DAFx-12 ratio is a provisional model baseline and the Sowter replacement is a separate profile.
- The factory VST3 program has a non-empty name (`Default`), satisfying the Steinberg program-list requirement.

## CI evidence

- Windows Server 2022 x64 build and CTest passed on commit `b86c01bc6be61aa00589e5586a0010b883f6eeeb`.
- Steinberg VST3 Validator passed on that commit: **537 tests passed, 0 failed**.
- A WDF oversampling convergence/CPU benchmark has been added to the Windows workflow. Its results are relative to a 32x FIR reference and are not hardware measurements. The current ratio/profile correction must pass a new CI run before its results are accepted.
- The CI artifact is a Windows x64 VST3 bundle; FL Studio 26.1.7 and Cubase 13 host loading, automation, save/restore and long-session tests remain external DAW checks.

## Critical blockers — not closed

1. **6386 polarity and exact DC operating point:** the candidate no-signal solution and GE maximum-rating guards are covered, but the original schematic's full branch polarity/current references and factory quiescent point have not been independently measured or fully traced.
2. **Push-pull/output transformer:** the per-arm WDF ratio convention is now consistent with a full-secondary one-port model. The current two one-port half models still do not implement shared mutual flux, the common centre tap, shared secondary current/load, winding-dot polarity or measured leakage/magnetising behaviour.
3. **Sidechain:** the DAFx sidechain candidate is not integrated into the active processor. The active processor still uses the legacy calibrated gain-law limiter path. There is no verified end-to-end tube/sidechain path and no proof against double compression.
4. **Timing:** qualitative fixed/program-dependent response tests pass, but the six attack/release curves have not been digitised and calibrated against manual traces or measured hardware.
5. **Oversampling:** a 1/2/4/8/16/32x convergence/CPU sweep now runs in CI against a 32x FIR reference. This does not yet select a final factor for the target CPU or prove absolute alias suppression on music/transient material.
6. **Processor integration/regression:** the new signal stage is not connected to the active audio path. The legacy path remains active and must be retained for A/B until the physical engine is calibrated.
7. **DAW validation:** FL Studio 26.1.7 and Cubase 13 still need host-side loading, stereo/LR and LAT/VERT checks, automation, state restore, sample-rate/block-size changes, CPU and long-session tests.

## Next engineering gate

Validate the profile and benchmark changes in CI, inspect the measured convergence/CPU table, then implement a shared centre-tapped multiwinding output transformer before switching the active processor path. Keep the legacy engine for A/B. The sidechain must be integrated exactly once, and the final oversampling factor must be selected from measured residual and target-CPU cost.
