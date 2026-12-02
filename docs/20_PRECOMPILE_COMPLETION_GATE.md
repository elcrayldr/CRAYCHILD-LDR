# 20 — PRE-COMPILE COMPLETION GATE

## Rule

Do not start a new Windows VST3 build merely because the source has changed. First close the functional audit and the visual review. The final build is a validation gate after the implementation is frozen, not the normal development loop.

The current continuation work is on `dev/precompile-finalization-dsp`, branched from the existing `dev/precompile-finalization` history to preserve its WDF candidates and the independent `main` history. This branch is intentionally not covered by the `main`-only build workflows while the design is being completed.

## Front-panel parameter audit

| Control | APVTS parameter | GUI attachment | DSP destination | Current status / caveat |
|---|---|---|---|---|
| LEFT input gain | `inGainL` | Slider | Channel A input attenuation | Connected; physical direction still inferred |
| RIGHT input gain | `inGainR` | Slider | Channel B input attenuation | Connected; physical direction still inferred |
| LEFT-LAT threshold | `acThrL` | Slider | Channel A sidechain gain | Connected; linear taper inferred; default 10 = full clockwise |
| RIGHT-VERT threshold | `acThrR` | Slider | Channel B sidechain gain | Connected; linear taper inferred; default 10 = full clockwise |
| LEFT time constant | `timeCL` | Six-position slider | Channel A timing network | Connected; absolute attack/release mismatch remains |
| RIGHT time constant | `timeCR` | Six-position slider | Channel B timing network | Connected; right-side schematic values still need separate tracing |
| LEFT metering | `meterL` | BAL / ZERO / BAL selector | Bank A / differential / bank B meter source | Connected; meter movement scale uncalibrated |
| RIGHT metering | `meterR` | BAL / ZERO / BAL selector | Bank A / differential / bank B meter source | Connected; meter movement scale uncalibrated |
| LEFT BAL trim | `balanceL` | Small front screwdriver trim | 100 ohm pot position mapped to complementary ±50 ohm balance legs | Connected to meter-bank model; audio-path asymmetry not modeled |
| LEFT ZERO trim | `zeroL` | Small front screwdriver trim | 2.5 kohm pot position; -18.8 V to ground, nominal -7.2 V | Connected to meter null and legacy gain-law bias shift; actual WDF grid-bias network pending |
| RIGHT BAL trim | `balanceR` | Small front screwdriver trim | 100 ohm pot position mapped to complementary ±50 ohm balance legs | Connected to meter-bank model; audio-path asymmetry not modeled |
| RIGHT ZERO trim | `zeroR` | Small front screwdriver trim | 2.5 kohm pot position; -18.8 V to ground, nominal -7.2 V | Connected to meter null and legacy gain-law bias shift; actual WDF grid-bias network pending |
| Mode selector | `mode` | Two-position lever | L/R or lateral/vertical matrix routing | Connected; exact S301 winding topology remains inferred |
| Power | `power` | Mechanical toggle with pilot lamp | 10 ms wet/dry crossfade | Connected in source; click-free behavior not yet measured |

## DSP completion gate

- [x] Static source audit: all 14 APVTS parameters have matching GUI attachments and are read by the processor; no missing or orphan attachments.
- [x] Static editor audit: all 16 visible controls/components are added to the editor and receive explicit bounds in `resized()`.
- [x] Input gain and AC-threshold parameter changes have a 5 ms one-pole smoothing stage.
- [x] POWER transitions use a 10 ms linear crossfade instead of an instantaneous bypass.
- [x] Nonlinear meter-current calculations are moved out of the audio callback and run from the editor timer.
- [x] Host tail length reports 25 seconds, matching the documented maximum automatic release.
- [x] The audio callback does not allocate memory in the current limiter path.
- [x] Non-finite host input samples are sanitized before the wet/dry crossfade; a regression test covers NaN and infinity at the limiter-channel boundary.
- [ ] Verify all controls against the original manual and schematic, including direction, taper, ranges and six time-constant semantics.
- [ ] Resolve the input gain 7 dB / approximately 10 dB attenuation discrepancy.
- [ ] Establish the physical AC threshold control law across manual curves; current linear taper is an inference.
- [ ] Reconcile time-constant attack/release figures with the manual; do not treat ordering-only agreement as full calibration.
- [ ] Refit the 6386 model to original GE ET-T1113 transfer/plate curves at 100–300 V; the current model still uses Tung-Sol reissue weights.
- [x] Add separate physical `WDFResistor` elements for the 33 Ω plate/sensing branch and 705 Ω cathode/balance branch; keep `WDFVoltageSource.R` documented and used as a WDF wave-reference impedance only. A regression checks the physical element values.
- [ ] Complete the WDF topology audit before integration: verify original branch polarity/orientation, plate and cathode node equations, factory quiescent operating point, current directions, transformer winding orientation, and push-pull coupling. The candidate no-signal point and GE rating bounds now pass numerical regression, but that is not proof of the original unit's exact operating point.
- [ ] Integrate and validate the DAFx-12 WDF push/pull signal stage using the GE tube model and nonlinear tube-port solver; the current active audio path is still a static gain-law approximation.
- [x] Separate the tube-section multiplier by model profile: `dafxReference()` uses two to reproduce DAFx-12; `originalIronHypothesis()` uses four triode sections per push/pull half, consistent with the original schematic's four 6386 valves split into two triode banks. The exact pin-level interconnection remains a validation item; this does not certify the WDF topology.
- [ ] Replace the legacy ZERO control-voltage shift with the actual grid-bias network in the WDF signal stage (DAFx nominal Vbias=-7.2 V).
- [ ] Connect the front-panel BALANCE trim to the push/pull balance network (DAFx nominal R11=R21=705 ohm and Vbal=-3.1 V), not only the meter-bank current.
- [ ] Validate the bilinear current-source timing update against DAFx time-domain traces and the manual's release-time criteria; the active plugin still uses the previous voltage-source path.
- [ ] Integrate the DAFx hybrid sidechain and current-source timing network; the new candidate class is not yet active.
- [ ] Integrate complete transformer WDF trees around the ideal two-port primitive, including winding resistance, leakage inductance, magnetizing branch, core loss and interwinding capacitance; use DAFx values as secondary simulation references and preserve unresolved original-iron differences.
- [x] Run the initial 1x/2x/4x/8x/16x convergence and CPU sweep. The corrected selection excludes the 16x reference and selects NONE below 16x for the provisional -70 dB relative-residual target. [ ] Validate an absolute alias metric, resolve non-monotonic 4x results, and profile on target CPUs before selecting a production factor.
- [ ] Complete the nonlinear audio path and transformer/sidechain models, or explicitly freeze and label any remaining approximations before release.
- [ ] Validate L/R and L/V matrix behavior with mono, dual-mono, in-phase and out-of-phase test signals.
- [ ] Test automation, preset/state save-restore, sample-rate changes, denormals, NaN/Inf input and long-duration stability.

## GUI completion gate

- [x] Two vertically stacked analog meters on the left.
- [x] Cream meter faces, dark mechanical housings and moving needles.
- [x] Meter selector rendered as a three-position BAL / ZERO / BAL control.
- [x] ZERO trim positioned left and BALANCE trim positioned right beneath each meter selector.
- [x] Input gain scales show 0–20 in 2 dB markings; threshold scales show 0–10 in 1-unit markings; time constant selectors show 1–6.
- [x] Time-constant knobs are visually smaller than the main gain/threshold knobs.
- [x] Mode selector is a two-position hardware lever at the right.
- [x] ON is a mechanical toggle with a pilot lamp and 5 A fuse holder at the left.
- [x] Digital value readouts are omitted; physical pointers and engraved scales provide the front-panel setting.
- [x] CRAY LDR wordmark occupies the original lower-panel brand position; no Fairchild wordmark is reproduced.
- [x] Resizing preserves the 1200:640 design aspect ratio instead of stretching controls.
- [ ] Render the JUCE editor and inspect an actual screenshot at minimum, default and maximum sizes.
- [ ] Compare all control centers, relative sizes, labels and panel proportions against a high-resolution original front photograph.
- [ ] Check that no labels, tick marks, trimmers or controls overlap at any supported size.
- [ ] Check host scaling at 100%, 125%, 150% and 200% Windows display scaling.
- [ ] Confirm mouse hit areas, double-click reset, automation feedback and preset restore for every control.
- [ ] Finalize the logo lettering, panel finish, meter illumination, screws and small hardware details after the rendered review.

## WDF and transformer integration gate

- [x] Two-pass WDF series, parallel and matched-transformer tree nodes added.
- [x] Replace cached ideal-source reflections with an affine same-sample WDF boundary `b = gamma*a + c`; internal-source/Thevenin and nonlinear tube-boundary regressions pass Windows CI (CTest 4/4 on commit `6a3769a`).
- [x] WDF RC divider analytic step-response regression test added.
- [x] DAFx-12 non-ideal transformer core and signal-input wrapper added.
- [x] DAFx-12 signal-input, signal-output and sidechain-input parameter sets added.
- [x] Compile and execute the WDF node, RC divider, tube-boundary and signal-stage smoke/regression tests under Windows x64 CI (CTest 4/4). [ ] Add transformer frequency/phase-response comparisons; finite-output smoke tests are insufficient.
- [ ] Compare transformer frequency/phase response against DAFx-12 figures, not merely finite-output smoke tests.
- [ ] Cross-check the original signal-input transformer winding orientation against the schematic; the current WDF model follows DAFx-12 Np/Ns=9.
- [ ] Trace the original tube pins and reconcile DAFx multiplier two with four triode sections per push/pull half.
- [ ] Implement the four-coil sidechain output transformer and tertiary feedback winding.
- [ ] Integrate transformer and nonlinear tube ports into the active signal path.
- [ ] Replace the legacy ZERO effective-CV shift with the actual grid-bias network in the WDF stage.
- [ ] Connect BALANCE to push/pull branch asymmetry in the audio path; it currently affects the meter-bank model only.
- [ ] Calibrate the meter movement, shunt and absolute plate-current/VU scale.

## Final validation gate — only after all above items are closed

1. Build Windows x64 VST3 with pinned JUCE 8.0.6 and MSVC.
2. Build all standalone DSP tests and the calibration tool.
3. Run CTest and every numerical regression test.
4. Run Steinberg VST3 validator.
5. Install and load in FL Studio 26 on Windows.
6. Install and load in Cubase 13 on Windows.
7. Test stereo routing, automation, preset save/restore, bypass transitions and CPU load.
8. Archive the exact source commit, build log, test logs and VST3 artifact.

## Reporting rule

Report separately:
- Implemented in source.
- Static code review completed.
- Compiled.
- Unit/regression tests passed.
- VST3 validator passed.
- Loaded and tested in FL Studio.
- Loaded and tested in Cubase.
- Compared against real Fairchild 670 hardware.

Never collapse these into a single claim such as “fully verified”.
