# 12 TEST RESULTS

## Last recorded execution

The last recorded run, before the DSP input-hardening changes dated 2026-12-01, reported:
- test_dsp: 9 passed / 0 failed
- test_stage: 9 passed / 0 failed
- test_limiter: 3 passed / 0 failed

Environment: g++ 17 (-O2 -Wall -Wextra) on Linux, standalone DSP headers. Raw outputs: test_dsp_output.txt, test_stage_output.txt, test_limiter_output.txt.

CI run 46634770968 compiled and executed the hardened source: test_dsp, test_stage and test_limiter all completed with 0 failures. The new checks cover rejection of non-finite/out-of-range calibration values, invalid timing inputs/positions and finite limiter state/output at 44.1, 48, 88.2, 96 and 192 kHz. The offline calibration tool also compiled.

## Latest CI calibration diagnostics (run 46634872573)\n\n- Factory curve 3 fit: k=51.54, Vdc=68.45 V, RMS=0.120 dB (12 points). This is calibration, not independent validation.\n- Curve 4 fit: k=42.35, Vdc=0.00 V, RMS=0.297 dB (8 points).\n- Curve 5 fit: k=11.96, Vdc=4.30 V, RMS=0.206 dB (4 points). The sparse curve and differing fitted parameters do not establish the control mapping.\n- Attack fitter at +20 dBm, 90%-of-final-GR criterion: best effective rSrc=200 ohm, RMS error 0.052 ms for positions 1, 2, 3, 5 and 6. Position 4 remains 0.818 ms versus 0.4 ms manual and was excluded from the fit.\n- Separate informational test_limiter burst at +15 dBm measured 0.27 ms at position 1 and 0.80 ms at position 3. This is a different burst level from the +20 dBm attack fit; the manual's exact attack measurement condition remains unresolved.\n\n## Latest meter-selector tests

The BAL / ZERO / BAL selector now has a two-bank 6386 plate-current model:
- BAL position 1 reads bank A current.
- ZERO reads the bank-A minus bank-B differential, with an internal normalised zero offset.
- BAL position 3 reads bank B current.
- Per-channel R105/R205 balance trim changes the bank currents independently.
- Linux CI run 46636819786 compiled and passed the updated meter-selector checks with 0 failures. The meter-selector DSP revision passed Windows/MSVC in run 46636819944: VST3 target built, all standalone test/calibration targets compiled, CTest 3/3 passed. Artifact ID 15483640002 (2,846,652 bytes; expires 2026-12-31). The later APVTS front-panel BALANCE/ZERO trim and custom-editor revision is awaiting its Windows rebuild.

The absolute movement current, original shunt calibration and VU scale are still not calibrated. The model implements the selector logic and differential balance behavior, not a fully measured meter movement.

## Historical test coverage

| Module | Test | Last recorded result |
|---|---|---|
| StereoMatrix | identity encode/decode; in-phase -> lateral only; out-of-phase -> vertical only | pass |
| TimingNetwork | order of release 1<2<3<4; pos 5,6 slower; automatic recovery lengthens with sustained charge; finite | pass |
| Tube6386 | within 15% Ip, 5% gm, 10% rp, 10% gm(-16V) of REISSUE typicals | pass (Ip +11%, rp +5%) |
| PushPullStage | idle dissipation 1.45 W/section; GR monotonic; meter current falls with CV | pass |
| Stage + feedback law | manual curve 3 (digitized by eye ±0.3 dB), RMS 0.12 dB | pass, CALIBRATED with 2 free parameters; not independent validation |
| Meter selector | BAL bank A / ZERO differential / BAL bank B; internal balance and zero trims | pass in Linux CI run 46636819786; absolute meter scale uncalibrated |
| LimiterChannel (sample domain, 96 kHz) | AC thr 0 = unity; curve 3 RMS 0.11 dB; finite under square-wave | pass |

## Known deviations and missing validation

- Curve 3 was used to fit k and Vdc. Its residual is a calibration residual, not independent validation.
- Curve 4 cross-check RMS is 0.45 dB with a separately fitted effective Vdc; curves 2, 4 and 5 do not yet define a proven front-panel AC threshold mapping.
- Curve 5 is sparse (four points) and cannot uniquely identify a continuous control law.
- Attack fit uses an assumed 90%-of-final-GR criterion. Positions 1, 2, 3, 5 and 6 fit with effective rSrc near 200 ohm; position 4 is about 0.82 ms in the current inferred network versus 0.4 ms in the manual.
- Historical release-to-10-dB times for the timing network are approximately 0.12, 0.345, 1.013 and 2.026 s for positions 1-4, versus manual values 0.3, 0.8, 2 and 5 s. The model captures ordering but not the absolute timing.
- The limiter test's release measurement starts from roughly 14 dB GR and measures to 10% of the starting GR, whereas the manual's stated times are from 10 dB limiting. These are not directly comparable.
- Not run: MSVC build, JUCE plugin build, VST3 validator, FL Studio 26, Cubase 13, sample rates other than 96 kHz, aliasing/oversampling study, frequency response, distortion tests.

## Windows validation status

- Windows runner 46635055952 successfully configured JUCE 8.0.6 and built the `CrayLdrFairchild670_VST3` target with MSVC. This confirms the VST3 plugin target compiles on Windows for that revision.
- The same run then failed while compiling the standalone `test_limiter` executable because MSVC does not define the non-standard `M_PI` macro. The failure was isolated to the test/tool portability code, not the VST3 target.
- `M_PI` has been replaced with a C++17 `constexpr` pi constant in `Tests/test_limiter.cpp` and `tools/calibrate.cpp`. A new Windows run is pending to verify the corrected test build, calibration tool and artifact packaging.
- The successful VST3 target build is not yet a DAW load test. FL Studio 26 and Cubase 13 remain untested.

## Successful Windows build — run 46635736600

- Runner: `windows-latest`, Visual Studio/MSVC x64, CMake, JUCE 8.0.6 fetched by FetchContent.
- `CrayLdrFairchild670_VST3` built successfully.
- Standalone targets `test_dsp`, `test_stage`, `test_limiter` and `calibrate` all compiled successfully with MSVC.
- CTest result: 100% tests passed (3/3).
- Windows VST3 artifact: `CRAY-LDR-FAIRCHILD-670-Windows-x64-VST3`, artifact ID `15480709556`, 2,846,056 bytes. It expires 2026-12-31.
- The artifact is a Windows x64 VST3 build, not a verified installation or host-load test. FL Studio 26 and Cubase 13 still need manual validation.

## Validation levels

L0 compile, L1 unit tests, L2 numerical tests, L3 manual specification comparison, L4 DAW load, L5 comparison against a real hardware unit must be reported separately. None of L0-L5 is currently verified for the latest source revision.
