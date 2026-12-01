# 10 DSP ARCHITECTURE (draft, Phase 1)
Status legend: DOCUMENTED / INFERRED / UNKNOWN.

## Scaffold state
- Parameter set = original panel controls only (input gain step, AC threshold, time constant 1-6, metering 3-pos, mode, power) per channel. DC THRESHOLD not exposed (DOCUMENTED internal adjustment).
- processBlock is a transparent pass-through placeholder. There is NO limiter yet.
- Meters are not driven (0). They must come from modeled control-tube plate currents.
- Not compiled or loaded in any DAW. JUCE 8.0.6 not bundled.

## Planned structure (INFERRED from schematic crops)
Audio path: T101 -> 6386 push-pull bridge (V101-V104, balance R105, trimmer C114 left only) -> T102 -> output.
Sidechain: T102 secondary -> pads R145-R150 -> T103 -> V105 12AX7 -> V106 12BH7A -> V107/V108 6973 -> T104 -> CR101-104 -> S102 RC network -> gain-control bias.
Supply: V301 rectifier, L301, regulated B+ via V302 EL34 / V303 6084 / V304 5651 (240 V adj R313).
Matrix: S301 multi-deck switch (A..K) reconfigures transformer windings/routing; exact network pending trace.

## Numerical approach (to be decided in Phase 3)
Candidates: WDF with nonlinear root (per Raffensperger), or nonlinear state-space. Oversampling decided after measurement.

## Implemented (update)
Source/dsp: Tube6386.h (fitted variable-mu), PushPullStage.h (operating point, GR vs CV, meter current), TimingNetwork.h (S102 RC network, one-way charge), StereoMatrix.h, LimiterChannel.h (sample-domain feedback loop). PluginProcessor now runs two LimiterChannels (L-R or lateral/vertical via matrix); power off = bypass. Gain tables built in prepareToPlay, none allocated in processBlock.
NOT in the audio path yet: transformer model, tube distortion (the gain law is static-calibrated), sidechain amplifier dynamics, oversampling, parameter smoothing, balance/zero calibration controls, GUI.
