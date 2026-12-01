# 12 TEST RESULTS

## Last recorded execution

The last recorded run, before the DSP input-hardening changes dated 2026-12-01, reported:
- test_dsp: 9 passed / 0 failed
- test_stage: 9 passed / 0 failed
- test_limiter: 3 passed / 0 failed

Environment: g++ 17 (-O2 -Wall -Wextra) on Linux, standalone DSP headers. Raw outputs: test_dsp_output.txt, test_stage_output.txt, test_limiter_output.txt.

Three additional checks have since been added: test_dsp now checks rejection of non-finite/out-of-range calibration values and invalid timing inputs/positions; test_limiter now includes a finite-state/output smoke test at 44.1, 48, 88.2, 96 and 192 kHz. None of these new checks has been executed. The source hardening changes also have NOT yet been compiled. Do not describe the current working tree as test-passing until those checks are run.

## Historical test coverage

| Module | Test | Last recorded result |
|---|---|---|
| StereoMatrix | identity encode/decode; in-phase -> lateral only; out-of-phase -> vertical only | pass |
| TimingNetwork | order of release 1<2<3<4; pos 5,6 slower; automatic recovery lengthens with sustained charge; finite | pass |
| Tube6386 | within 15% Ip, 5% gm, 10% rp, 10% gm(-16V) of REISSUE typicals | pass (Ip +11%, rp +5%) |
| PushPullStage | idle dissipation 1.45 W/section; GR monotonic; meter current falls with CV | pass |
| Stage + feedback law | manual curve 3 (digitized by eye ±0.3 dB), RMS 0.12 dB | pass, CALIBRATED with 2 free parameters; not independent validation |
| LimiterChannel (sample domain, 96 kHz) | AC thr 0 = unity; curve 3 RMS 0.11 dB; finite under square-wave | pass |

## Known deviations and missing validation

- Curve 3 was used to fit k and Vdc. Its residual is a calibration residual, not independent validation.
- Curve 4 cross-check RMS is 0.45 dB with a separately fitted effective Vdc; curves 2, 4 and 5 do not yet define a proven front-panel AC threshold mapping.
- Curve 5 is sparse (four points) and cannot uniquely identify a continuous control law.
- Attack fit uses an assumed 90%-of-final-GR criterion. Positions 1, 2, 3, 5 and 6 fit with effective rSrc near 200 ohm; position 4 is about 0.82 ms in the current inferred network versus 0.4 ms in the manual.
- Historical release-to-10-dB times for the timing network are approximately 0.12, 0.345, 1.013 and 2.026 s for positions 1-4, versus manual values 0.3, 0.8, 2 and 5 s. The model captures ordering but not the absolute timing.
- The limiter test's release measurement starts from roughly 14 dB GR and measures to 10% of the starting GR, whereas the manual's stated times are from 10 dB limiting. These are not directly comparable.
- Not run: MSVC build, JUCE plugin build, VST3 validator, FL Studio 26, Cubase 13, sample rates other than 96 kHz, aliasing/oversampling study, frequency response, distortion tests.

## Validation levels

L0 compile, L1 unit tests, L2 numerical tests, L3 manual specification comparison, L4 DAW load, L5 comparison against a real hardware unit must be reported separately. None of L0-L5 is currently verified for the latest source revision.
