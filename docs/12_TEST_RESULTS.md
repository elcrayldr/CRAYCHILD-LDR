# 12 TEST RESULTS

## Last validated baseline (before current development branch)

CI run 46638142264 compiled and ran the standalone DSP suite after the earlier front-panel BALANCE/ZERO parameter refactor. These results do NOT validate the later meter GUI, aspect-ratio handling, input/threshold smoothing, power crossfade, or engraved selector work:
- `test_dsp`: passed.
- `test_stage`: passed, including independent 6386 bank-current and BAL/ZERO/BAL meter selector checks.
- `test_limiter`: passed, including finite-state checks at 44.1, 48, 88.2, 96 and 192 kHz.
- The standalone calibration tool compiled and its curve/attack diagnostics ran in the same workflow.
- No compiler warnings or test failures were reported in the run.

## Calibration diagnostics

Latest fitter output (CI run 46634872573):
- Factory curve 3: k=51.54, Vdc=68.45 V, RMS=0.120 dB (12 points). This is calibration, not independent validation.
- Curve 4: k=42.35, Vdc=0.00 V, RMS=0.297 dB (8 points).
- Curve 5: k=11.96, Vdc=4.30 V, RMS=0.206 dB (4 points). Its sparsity prevents a unique continuous control-law fit.
- Attack fitter at +20 dBm, 90%-of-final-GR criterion: best effective rSrc=200 ohm, RMS error=0.052 ms for positions 1, 2, 3, 5 and 6. Position 4 remains 0.818 ms versus 0.4 ms manual and was excluded from the fit.
- Separate informational test_limiter burst at +15 dBm measured 0.27 ms at position 1 and 0.80 ms at position 3. This is a different burst level from the +20 dBm attack fit; the manual's exact attack measurement condition remains unresolved.

## Meter selector model

The BAL / ZERO / BAL selector now has a two-bank 6386 plate-current model:
- BAL position 1 reads bank A current.
- ZERO reads the bank-A minus bank-B differential, with a normalised zero trim.
- BAL position 3 reads bank B current.
- Per-channel R105/R205 balance trim changes the bank currents independently.
- The BALANCE and ZERO trims are front-panel screwdriver controls, exposed as APVTS parameters and saved with plugin state.
- The absolute movement current, original shunt calibration and VU scale are still not calibrated. The model implements selector and differential balance behavior, not a fully measured meter movement.
- Linux CI run 46638142264 passed the meter-selector and balance tests.

## Windows validation

Previously verified baseline, run 46636819944:
- JUCE 8.0.6 fetched by CMake; MSVC x64 VST3 target built successfully.
- Standalone DSP tests and calibration tool compiled; CTest 3/3 passed.
- Artifact ID 15483640002, 2,846,652 bytes, expires 2026-12-31.
- This baseline predates the latest editor and DSP refinements now being assembled on `dev/precompile-finalization`.

Latest revision:
- The latest source is being developed on `dev/precompile-finalization` specifically to avoid repeated builds while controls and visuals are still changing.
- No compile or test result is claimed for the current branch. Do not trigger a new build until the implementation and visual review are complete.
- FL Studio 26 and Cubase 13 load tests have not been performed.

## Historical module coverage

| Module | Test | Last recorded result |
|---|---|---|
| StereoMatrix | identity encode/decode; in-phase -> lateral only; out-of-phase -> vertical only | pass |
| TimingNetwork | release ordering; automatic recovery; finite state | pass |
| Tube6386 | comparison with Tung-Sol reissue typicals | pass within documented tolerances |
| PushPullStage | idle dissipation; monotonic GR; meter current versus control voltage | pass |
| Stage + feedback law | factory curve 3 RMS 0.12 dB | calibrated with 2 free parameters; not independent validation |
| Meter selector | BAL bank A / ZERO differential / BAL bank B; balance and zero trims | pass on Linux |
| LimiterChannel | threshold behavior, curve 3 and hard square-wave finite output | pass |

## Current branch additions awaiting tests

- 5 ms one-pole smoothing for input gain and AC-threshold automation.
- 10 ms linear crossfade for POWER on/off instead of an instantaneous bypass.
- Host-reported tail length set to the documented 25-second maximum release.
- Nonlinear meter-current calculations moved from the audio callback to the editor timer.
- Regression tests added for input-gain smoothing and NaN/Inf input handling; not executed yet.
- Release diagnostic changed to drive at +15 dBm (approximately 9.6 dB GR on curve 3) and measure recovery to 1 dB residual GR. The manual gives release from 10 dB limiting but does not state the endpoint criterion; the new diagnostic makes its own endpoint explicit. Not executed yet.
- Custom vector editor refinements: cream meter faces, physical BAL/ZERO/BAL selector positions, ZERO-left / BAL-right trims, exact 0–20 (2 dB), 0–10 (1-unit) and 1–6 scales, two-position AGC lever, power toggle and aspect-ratio-preserving resize.
- The APVTS meter choices now distinguish BAL A / ZERO / BAL B for host automation while the panel itself retains the original BAL / ZERO / BAL legends.
- Original GE 6386 ET-T1113 (8-54) transfer and plate curves at 100–300 V have been located. A separate `Tube6386GE.h` candidate implements the published DAFx-12 Eq. 1 / Table 1 fit to those curves; it is not yet integrated into the active signal path.
- A separate `DafxSidechain.h` candidate implements DAFx-12 Eqs. 10–14, `DafxTubePort.h` implements the nonlinear WDF tube-port solve from Eqs. 7–8, `TimingNetwork::stepCurrent()` adds the current-source timing-network form, and `WDFIdealTransformer.h` implements the lossless ideal-transformer two-port, and `WDFAdaptors.h` / `WDFLinearElements.h` add energy-conserving adaptors and reactive one-ports. These candidate models have not been integrated, compiled or executed. The current-source update now uses trapezoidal/bilinear companion models; it still needs numerical comparison with DAFx time-domain traces.
- `DafxBiasNetwork.h` maps the ZERO pot's schematic-derived -18.8 V to 0 V range to nominal -7.2 V, and BALANCE to complementary ±50 ohm movement around 705 ohm legs. The ZERO position now shifts the legacy gain-table lookup with 5 ms smoothing; this is an effective bias approximation, not the complete tube grid/cathode circuit.
- APVTS BALANCE and ZERO parameters now represent physical pot positions (0–1), with nominal defaults 0.5 and 7.2/18.8 respectively.
- `DafxTubePort::solve()` now exposes `parallelSections`: default 2 reproduces the DAFx paper, while 4 is available for the schematic-derived bank interpretation. Tests cover both counts, but the original pin-level schematic trace must decide which count is correct.
- The current active limiter still uses the earlier static gain-law and voltage-source sidechain approximation.

## Known deviations and missing validation

- Curve 3 was used to fit k and Vdc. Its residual is a calibration residual, not independent validation.
- Curves 4 and 5 require different effective k/Vdc pairs; no physical front-panel AC threshold mapping has been established.
- Attack fit uses an assumed 90%-of-final-GR criterion. Position 4 remains about 0.82 ms in the current inferred network versus 0.4 ms in the manual.
- Historical release-to-10-dB times are approximately 0.12, 0.345, 1.013 and 2.026 s for positions 1–4, versus manual values 0.3, 0.8, 2 and 5 s. The model captures ordering but not absolute timing.
- The limiter test's release measurement starts from roughly 14 dB GR and measures to 10% of the starting GR, whereas the manual's stated times are from 10 dB limiting. These are not directly comparable.
- Not run: Steinberg VST3 validator, FL Studio 26, Cubase 13, aliasing/oversampling study, frequency response, distortion tests and comparison against a real 670.

## Added but not yet executed in CI

The current development branch adds regression cases for:
- GE 6386 tube-port Newton convergence with both 2- and 4-section configurations, plus invalid/no-root rejection.
- DAFx sidechain AC/DC threshold ordering, stage-three clipping and finite state from 44.1 to 192 kHz.
- WDF series/parallel adaptor power conservation and voltage/current constraints.
- WDF capacitor/inductor port resistances and delayed-wave polarity.
- WDF ideal-transformer matched ratio and power conservation.
- ZERO/BALANCE physical trimmer mapping.
- ZERO trimmer's effective bias shift changing the legacy limiter gain.

These tests are source additions only. They have not been compiled or run. They must pass before any VST3 packaging.

## Validation levels

L0 compile, L1 unit tests, L2 numerical tests, L3 manual specification comparison, L4 DAW load, L5 comparison against a real hardware unit must be reported separately. The earlier standalone DSP tests and Windows VST3 build passed on older commits. The current development branch has not been compiled or executed; all new changes remain unverified until the final validation phase.
