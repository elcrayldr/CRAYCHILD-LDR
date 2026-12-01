# 20 — Audio-path fidelity status and implementation boundary

## Purpose

This document separates what is implemented from what can be claimed as a faithful reconstruction of the December 1959 Fairchild 670. A feature must not be described as hardware-accurate merely because it compiles or produces an audible effect.

## 1. 6386 audio path

Current implementation:
- The active `Tube6386` model is still fitted to Tung-Sol reissue typical data at a stated plate voltage, with a smoothness prior. A second, independently implemented candidate `Tube6386Published` has been added from Raffensperger DAFx-12 Eq. (1)/Table 1, whose paper reports fitting GE ET-T1113 curves. Its 100 V / -1.92 V current is within 15% of GE's 9.6 mA typical point and its -16 V transconductance is within 20% of GE's 100 µS remote-cutoff point. This is a candidate-model sanity check, not full curve validation; it is not yet used in the active signal path. GE ET-T1113 (August 21, 1953), pages 4-5, remains the primary curve source for further digitisation and independent validation.
- The tube model currently supplies the static push-pull stage gain-reduction law used by the limiter lookup tables.
- The production audio samples use the legacy static gain law by default. When `tubePathEnabled=1`, they pass through the instantaneous differential 6386 bank core and its feedback detector, but not a complete transformer-coupled signal amplifier. The DAFx-12 reference implementation used 8× oversampling to reduce aliasing and bilinear frequency warping. The plugin now enables an 8× JUCE FIR oversampling stage around the complete stereo processing path when `tubePathEnabled=1`, and reports its integer latency to the host. The default legacy path remains at native sample rate with zero added latency. This has been implemented in source but not yet compiled, alias-measured or CPU-profiled. The paper's own results also show transient limitations from a one-sample sidechain feedback delay and acknowledge that comparison against original hardware is still needed. A separate experimental `PushPullAudioStage` core now solves instantaneous current for two four-section banks using the published 6386 equation and opposing phase drive. Its real-time lookup uses a precomputed 601×501 bilinear table (1 V plate / 0.25 V grid spacing), warmed outside the audio thread; authored tests check interpolation error below 0.2% over the normal operating region. It returns differential plate current. Automated tests have been added to check balanced even-harmonic cancellation and imbalance-generated H2, but they have not yet been compiled or run. It is now wrapped by `TubeLimiterPath` and connected to `LimiterChannel` as an opt-in experimental path (`tubePathEnabled=1` in calibration.cfg); the default remains the legacy path. The candidate uses grid drive 38.7298 V/FS (UTC A-26 30 kΩ/600 Ω reverse-input, 7 dB default pad and CT half-winding hypothesis), output scale 30.3778 digital peak/A, `k=61.7957`, `Vdc=79.5012 V`, and the provisional 20 kΩ `zpp` value inferred from the Triad HS-52 20 kΩ CT primary. A separate static-equilibrium numerical fit to the 12 curve-3 points produced about 0.20 dB RMS after normalising output to unity at -5 dBm; this is a calibration fit, not independent validation, and its C++ regression test has not been run. The optional load-line is static. The path uses a 5 Hz safety DC blocker to reject the static output offset caused by an imbalanced push-pull pair; this only enforces the transformer's DC-blocking role and is not its measured low-frequency response. It still omits transformer dynamics, inter-bank cathode-bypass dynamics, grid current and overload memory; its nonlinear solver has not been real-time CPU-profiled. Therefore it is an experimental partial reconstruction, not yet a hardware-accurate signal path.
- The mapping from DAW full scale to the grids of the 6386 pair depends on the T101 winding connection and actual transformer ratio, which are not fully established by the available primary documentation.

Decision:
- Do not insert a guessed waveshaper or arbitrary harmonic generator into the default audio path. Doing so would create coloration, not a defensible Fairchild reconstruction.
- To complete this stage, digitise the GE ET-T1113 plate and transfer curves at multiple plate voltages, compare both candidate equations against the digitised data, select or refit the tube model, then trace/measure T101 and T102 ratios, polarity, loading and DC operating points. Implement a sample-domain or oversampled nonlinear differential stage and validate its THD spectrum and transfer curve against an original unit or a trusted circuit-level reference.

## 2. Transformer path

The manual gives transformer designators and schematic placement, plus the 600-ohm system input/output specification, but not winding data. Secondary original-unit reports plus manufacturer catalogues now constrain T101 to a reversed UTC A-26 (30 kΩ CT / 50–600 Ω line taps; nominal 7.071:1 step-up on the 600 Ω tap) and T102 to a Triad HS-52 (5.6:1, 360 H minimum, multiple line taps and published DCR). Exact Fairchild pin/tap wiring, production revision, and remaining leakage/capacitance/core-loss values are still unresolved. T103 UTC Y-6431 has a reported 1:9.7 ratio/~10 H; T104 Chicago PSO-150 has a contemporaneous 1958 10 kΩ CT/600 Ω Chicago catalogue interface; a separate Stancor catalogue lists 3.94:1.

A parameterised `TransformerModel` has now been added as a separate DSP component. It solves a linear two-winding equivalent circuit with primary/secondary winding resistance and leakage inductance, magnetising inductance, core-loss resistance, inter-winding capacitance and a reflected load using trapezoidal state-space integration. It is intentionally parameter-only: there are no baked-in Fairchild values, no saturation/hysteresis, and it is not connected to the active plugin path. `TransformerProfiles.h` now transcribes the DAFx-12 input, output and sidechain research parameter sets separately; callers must provide the surrounding source/load impedances, and the profiles must not be mistaken for original-unit transformer data. A new standalone test target covers preparation, passband gain, finite response and invalid-parameter rejection; these tests have not yet been compiled or run.

Decision:
- The default path remains neutral (unity transfer); no undocumented LF roll-off, HF resonance, phase shift, hysteresis or saturation is added.
- Secondary winding reports and replacement catalogue values remain evidence references only, not factory specifications.
- The new `TransformerModel` and UTC A-26, Triad HS-52, UTC Y-6431, Chicago PSO-150 and DAFx-12 profiles remain separate experimental components, not active processing. They must not be enabled by default on the strength of a replacement catalogue or research-paper parameter set alone; first reconcile the A-26/HS-52 pin/tap topology against the Fairchild schematic and measure or bound the missing parasitics; T103/T104 still need independent data.

## 3. BALANCE trim and differential stage

Implemented in source:
- BALANCE trim is passed from the APVTS front-panel parameter into both LEFT-RIGHT and LAT-VERT limiter paths.
- The trim is clamped to +/-50 ohm-equivalent, smoothed with the existing 5 ms parameter smoothing, and applied to the two 6386 bank operating resistances in opposite directions.
- The differential small-signal gain law is calculated from both bank operating points, and the limiter gain tables are precomputed at -50, 0 and +50 ohm-equivalent trim; piecewise interpolation preserves the exact centre/factory curve while varying the two extremes. This avoids rebuilding expensive tube tables on the audio thread.
- BAL/ZERO/BAL meter current calculations continue to use the same opposing bank resistance offsets.
- A DSP unit test checks that the two trim endpoints change the modeled differential gain law and remain normalised to zero gain reduction at zero control voltage.
- In the opt-in `TubeLimiterPath`, `PushPullAudioStage` solves the two 6386 bank currents separately for every sample using opposite grid drive and opposite cathode-resistance trim. This makes BALANCE generate real modeled push-pull asymmetry and H2, rather than only changing a static gain table.
- The integrated limiter test checks H2 cancellation at centre and measurable H2 at +50 ohm-equivalent trim; another test checks 5 ms BALANCE automation for a large sample discontinuity. A 5 Hz DC blocker removes the trim-induced DC component.

Limit:
- The default legacy path still uses the static differential gain/GR lookup and therefore does not generate tube-stage H2. Instantaneous asymmetry exists only in the opt-in experimental tube path.
- The experimental H2 behavior is a circuit-model result, not a measured match to an original Fairchild 670; it still needs THD-versus-trim comparison against an original unit or a trusted circuit-level reference.
- The absolute relationship between front-panel screwdriver travel and resistance is inferred from the 100-ohm balance element and centre setting; it still needs confirmation against the original schematic/pot tolerance or an original unit.

## Validation still required

- Digitise the GE ET-T1113 curves and compare the active Koren fit and the new published-equation candidate against those curves, not just the two typical-point checks.
- Run standalone DSP tests without downloading JUCE using `cmake -S . -B build-dsp -DCRAY_BUILD_PLUGIN=OFF -DCRAY_BUILD_DSP_TESTS=ON`, then build and run CTest. The CMake option is now available; this configuration has not yet been executed.
- Rebuild current HEAD with Windows MSVC/JUCE 8.0.6.
- Run all standalone DSP tests, including the new BALANCE trim test.
- Verify that all four limiter instances receive the correct channel trim and that changing BALANCE produces no clicks or block-boundary discontinuity.
- Validate the new transformer state-space implementation in the final Windows/DSP test pass; then parameterise a clearly identified DAFx-12 research profile and keep it separate from original-unit data.
- Validate the opt-in `TubeLimiterPath` regression test, then replace the provisional input/output scales with a fully coupled T101/T102 model and verify the provisional 20 kΩ plate load against the original pin/tap connection; add transformer loading and cathode-bypass dynamics before considering it as the default audio path.
- Measure the implemented 8× FIR oversampling path for alias rejection, latency reporting in FL Studio/Cubase and CPU cost. Do not select a lower factor without comparative spectral measurements.
- Measure THD and frequency response only after the nonlinear audio path and transformer data are implemented; current values must not be represented as original-unit specifications.
- Load and audition in FL Studio 26 and Cubase 13. No DAW validation is claimed by this document.

## BALANCE model clarification (test correction)

The two trim directions are electrically mirror-symmetric in the current static small-signal model: +50 ohm and -50 ohm must produce the same differential gain magnitude, while both may differ from the centred 0-ohm condition. The unit tests now assert this symmetry instead of incorrectly expecting the two opposite endpoints to differ. This is a correction to the test expectation, not evidence that instantaneous push-pull asymmetry or even-order distortion has been implemented.
