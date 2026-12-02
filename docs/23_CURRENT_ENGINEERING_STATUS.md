# CRAYCHILD LDR Fairchild 670 — current engineering status

Branch: `dev/precompile-finalization-dsp`

This document is an evidence ledger, not a release declaration.

## Source changes made in this branch

- Explicit `WDFResistor` elements were added for the 33 Ω plate/sensing branch and the 705 Ω cathode/balance branch in `DafxSignalStage.h`.
- `WDFVoltageSource.R` is documented as a WDF wave-reference resistance, not a physical resistor.
- Source-level regression coverage checks the explicit physical resistor values and the ideal voltage source's instantaneous scattering identity.
- The nonlinear stage now fails closed when either push/pull tube solve does not converge; failed samples are zeroed and the coupled cathode-wave state is reset rather than partially committed. A regression checks that an unconverged sample is never marked valid.
- WDF one-ports now expose the affine same-sample relation `b = gamma*a + c`; series, parallel and ideal-transformer nodes propagate it rather than treating an internal ideal voltage source as a cached one-sample reflection.
- The 6386 nonlinear solver now closes its boundary against the WDF network's affine relation in the same sample. Its current/voltage equation was aligned with the repository's voltage-wave convention `a=v+R*i`, `b=v-R*i` (no extra factor of two).
- Added a regression for an internal ideal voltage source against its exact 2 V / 50 ohm Thevenin equivalent, and another for the nonlinear tube/WDF affine boundary. These source changes still require the current CI run.
- Tests check the configured component values in all six timing positions against the cited DAFx-12 table. These tests are not measurements of hardware attack/release times.
- A Windows 2022 x64 workflow was added to configure CMake, build the VST3 and test executables, run CTest, verify a VST3 bundle, and upload the bundle as a 30-day artifact.

## Critical blockers — not closed

1. **WDF ideal-source boundary:** the previous cached-wave limitation has been addressed in source. WDF nodes now propagate the affine relation `b = gamma*a + c` for same-sample source scattering, and the nonlinear 6386 port is solved against that network relation. The internal-source and nonlinear-boundary regressions are added; mark this item closed only after the current Windows CI and numerical tests pass. This does not certify the full circuit topology.
2. **Plate/cathode orientation and DC operating point:** explicit resistors exist, but branch polarity, current reference, plate/cathode node reconstruction, and no-signal quiescent solution have not been analytically and numerically established.
3. **Push-pull/output transformer:** the current transformer tree is a single one-port equivalent and does not establish mutual winding coupling or a verified center-tapped push-pull connection. Turns-ratio sign and winding polarity remain unverified.
4. **Sidechain:** the DAFx sidechain candidate is not integrated into the active processor. The active processor still uses the legacy calibrated gain-law limiter path. There is no verified end-to-end tube/sidechain path, and no double-compression proof.
5. **Timing:** six switch component configurations are covered at source level, but attack/release response curves are not calibrated against manual traces or hardware.
6. **Oversampling:** no aliasing-versus-CPU sweep has been run; 8x remains a reference candidate, not a measured final selection.
7. **Processor integration/regression:** the new signal stage is not connected to the active audio path. The legacy path has not been removed and must remain for A/B regression.
8. **Release validation:** Windows x64 VST3 build and CTest 4/4 passed on commit `b3e585a4ace9959e2683c66487bff41c3b02cec8` (Actions run `46887830222`). This evidence predates the current fail-closed change and its regression test; the latest commit must pass CI separately. Steinberg VST3 Validator and FL Studio 26.1.7/Cubase 13 host tests remain pending.

## Next engineering gate

Run and fix the current CI for the affine WDF source-boundary implementation. Then establish the DC operating point and polarity using testable node equations before integrating any audio path. Only after that can the sidechain, compression, oversampling, and regression work be considered meaningful.

## CI

Workflow: `.github/workflows/windows-fairchild-ci.yml`

The workflow runs on relevant source, test, CMake, workflow, and documentation changes. Its result must be inspected for the exact branch head; a successful run on an earlier commit does not validate later source changes.
