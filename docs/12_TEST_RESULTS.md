# 12 TEST RESULTS

## Latest Linux validation

CI run 46638142264 compiled and ran the standalone DSP suite after the front-panel BALANCE/ZERO parameter refactor:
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

Successful Windows x64 build, run 46638142530:
- JUCE 8.0.6 configured and the custom vector GUI revision compiled with MSVC.
- VST3 bundle uploaded as artifact ID 15483961116 (2,862,668 bytes), expires 2026-12-31.
- Standalone DSP tests and calibration tool compiled.
- CTest: 3/3 passed (dsp, stage, limiter).
- Build log includes JUCE Font constructor deprecation warnings (C4996); these are warnings, not build failures.
- This successful artifact includes the custom editor and APVTS front-panel BALANCE/ZERO trims.

Important: source changes were committed AFTER that successful run and are NOT yet validated by a new build:
- independent parallel LEFT-RIGHT and LAT-VERT limiter paths with a 10 ms mode crossfade;
- 25-second plugin tail declaration;
- initial AC threshold set to the documented factory fully-clockwise position;
- mode legend correction;
- 5 ms one-pole smoothing for continuous input-gain and AC-threshold changes, plus a new test for gradual threshold engagement.
- BALANCE trim is now routed into all four limiter instances; the 6386 differential gain law uses opposing bank operating resistances, with precomputed -50/0/+50 trim tables and centre-preserving interpolation. A stage test covers the trim-dependent gain law, and the limiter test checks that opposite trim settings produce different steady-state audio gain.
- Therefore artifact 15483961116 is a verified build of the preceding revision, not the current HEAD.

FL Studio 26 and Cubase 13 load tests have not been performed.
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

## Known deviations and missing validation

- Curve 3 was used to fit k and Vdc. Its residual is a calibration residual, not independent validation.
- Curves 4 and 5 require different effective k/Vdc pairs; no physical front-panel AC threshold mapping has been established.
- Attack fit uses an assumed 90%-of-final-GR criterion. Position 4 remains about 0.82 ms in the current inferred network versus 0.4 ms in the manual.
- Historical release-to-10-dB times are approximately 0.12, 0.345, 1.013 and 2.026 s for positions 1–4, versus manual values 0.3, 0.8, 2 and 5 s. The model captures ordering but not absolute timing.
- The limiter test's release measurement starts from roughly 14 dB GR and measures to 10% of the starting GR, whereas the manual's stated times are from 10 dB limiting. These are not directly comparable.
- Not run: Steinberg VST3 validator, FL Studio 26, Cubase 13, aliasing/oversampling study, frequency response, distortion tests and comparison against a real 670.

## Validation levels

L0 compile, L1 unit tests, L2 numerical tests, L3 manual specification comparison, L4 DAW load, L5 comparison against a real hardware unit must be reported separately. Linux standalone DSP tests pass. A previous Windows VST3 build passes, but the latest GUI revision remains pending Windows validation.
