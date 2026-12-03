# Release profile — Fairchild 670-style approximation

## Release decision

For the current practical release candidate, retain the stable legacy processor as the active audio engine. Do not force the unfinished WDF circuit candidate into the live signal path merely to claim a more complete emulation.

This build is a **Fairchild 670-style dynamics processor using a calibrated approximation**. It is not a component-by-component circuit emulation and must not be described as a fully circuit-accurate Fairchild 670.

## Active audio path

The actual route is in `Source/PluginProcessor.cpp`:

- LEFT-RIGHT mode processes the two channels independently through `LimiterChannel::process()`.
- LAT-VERT mode encodes to lateral/vertical, processes the two components, then decodes.
- The limiter uses an output-feedback detector and a precomputed gain-reduction law.
- `PushPullStage` and the tube model are used to derive the static gain-reduction table and meter-current estimates. They are **not** solving the instantaneous audio waveform through a nonlinear 6386 stage.
- `TimingNetwork::step()` provides the active six-position envelope behaviour.
- The output is returned through a 10 ms power/bypass crossfade.

The active route has one gain-reduction mechanism. Do not add a second gain-reduction stage on top of it.

## Functional front-panel detector controls

The current active legacy audio path also exposes two explicit detector controls per channel:

- DC THRESHOLD: normalized trim 0..10, default 5.0. It scales the fitted detector DC offset from 0.5x to 1.5x; the default preserves the previous factory-curve calibration. This is a practical control mapping, not a claim that the original front-panel taper or R117 calibration has been recovered.
- SC FILTER: detector-only first-order high-pass, 0 Hz bypass to 300 Hz. The filter is applied to the output-feedback signal before the detector rectification/envelope path; it does not EQ the audible output. The cutoff range and one-pole topology are a documented approximation pending a verified original schematic transfer function.
- LINK L/R applies the left channel's input gain, AC threshold, time constant, DC threshold and SC filter settings to the right channel in the audio thread, including host automation. Meter selectors and calibration trims remain independent.

These controls are deliberately implemented in the active legacy path rather than by activating the unfinished WDF sidechain, so they do not introduce a second gain-reduction stage.

## What is represented

- Independent left/right dynamics channels.
- LEFT-RIGHT and LAT-VERT matrix operation.
- Input gain, AC threshold and six-position time-constant controls.
- Output-feedback compression behaviour.
- ZERO trim influence on the legacy control-voltage/gain-reduction path.
- BAL A / ZERO / BAL B meter selection and a model-derived meter indication.
- Finite-input protection and click-reduced power switching.
- Calibration overrides through the existing `calibration.cfg` mechanism.

## Deliberate approximations and limitations

- The active audio path does not include instantaneous nonlinear 6386 waveform distortion.
- The active audio path does not include the input/output transformer frequency response, saturation, shared centre-tapped secondary or winding interaction.
- The active sidechain is the calibrated legacy feedback/gain-law path, not the newer DAFx WDF sidechain.
- The BALANCE trim currently affects the meter-bank model; it does not create push/pull audio-stage asymmetry in the active legacy audio path.
- Absolute attack/release curves are not fully calibrated against digitised traces of every position from the 1959 manual.
- Meter movement and absolute scale are not hardware-calibrated.
- The WDF signal stage, GE 6386 tube port, DAFx sidechain, current-source timing network and transformer trees are experimental candidates. They are not connected to the active plugin route.
- The oversampling benchmark applies to that experimental WDF candidate, not the active legacy route. Its high measured CPU cost and non-monotonic residual mean no WDF oversampling factor is approved. Do not enable it in the release build.

## Safe release wording

Use: **“CRAY LDR Fairchild 670-style dynamics processor — calibrated approximation.”**

Do not claim:
- exact original Fairchild circuit reproduction;
- original HS-52 transformer saturation or shared-winding behaviour;
- full GE 6386 nonlinear audio-stage modelling in the active path;
- hardware-measured attack/release or THD performance.

## Next optional engineering phase

If the user later chooses to pursue the full circuit model, integrate the WDF signal stage and sidechain only after:
1. a shared centre-tapped push-pull transformer model is implemented or a documented equivalent is selected;
2. the 6386 branch polarity and DC operating point are independently checked;
3. input/output scaling is calibrated to the manual's 600-ohm and dBm references;
4. the complete sidechain controls the tube/grid path exactly once;
5. the audio path passes waveform, frequency-response, distortion, stability and CPU tests.

Until then, keep the current active route stable and preserve the WDF candidate code for research/A-B comparison.


Packaging note: after the Windows build, CTest and Steinberg VST3 Validator pass, the same CI job creates and uploads one ZIP containing the source, tests, documentation and validated VST3. Use that artifact for the Antigravity GUI handoff.
