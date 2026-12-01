# 12 TEST RESULTS
Latest run: test_dsp 9 ok / 0 fail, test_stage 9 ok / 0 fail, test_limiter 3 ok / 0 fail (after Calibration refactor, rSrc 200 ohm). Calibration fits: docs/calibration_output.txt. Note: informational attack figures in test_limiter_output.txt use a +15 dBm burst and differ from the calibration tool (+20 dBm); attack time depends on overdrive.
Environment: g++ 17 (-O2 -Wall -Wextra) on Linux, standalone DSP headers. Raw outputs: test_dsp_output.txt, test_stage_output.txt, test_limiter_output.txt.
NOT run: MSVC build, JUCE plugin build (Source/PluginProcessor.cpp was edited but never compiled), VST3 validator, FL Studio 26, Cubase 13, any sample rate other than 96 kHz, aliasing/oversampling study, frequency response, distortion tests.
| Module | Test | Result |
|---|---|---|
| StereoMatrix | identity encode/decode; in-phase -> lateral only; out-of-phase -> vertical only | pass |
| TimingNetwork | order of release 1<2<3<4; pos 5,6 slower; automatic recovery lengthens with sustained charge; finite | pass |
| Tube6386 | within 15% Ip, 5% gm, 10% rp, 10% gm(-16V) of REISSUE typicals | pass (Ip +11%, rp +5%) |
| PushPullStage | idle dissipation 1.45 W/section; GR monotonic; meter current falls with CV | pass |
| Stage + feedback law | manual curve 3 (digitized by eye +-0.3 dB), RMS 0.12 dB | pass, CALIBRATED with 2 free parameters |
| LimiterChannel (sample domain, 96 kHz) | AC thr 0 = unity; curve 3 RMS 0.11 dB; finite under square-wave | pass |
Informational (not pass/fail): attack pos1 0.22 ms (manual 0.2), pos3 0.28 ms to 90% GR (manual 0.4). Release to 10% of GR from ~14 dB: 0.17, 0.50, 1.46, 2.93 s for pos 1-4 vs manual 0.3, 0.8, 2, 5 s (from 10 dB; different definition), ratio 0.57-0.73.
