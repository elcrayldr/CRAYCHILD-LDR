# 10 DSP ARCHITECTURE

Status legend: DOCUMENTED / INFERRED / FITTED / UNKNOWN.

## Current implementation state

- Parameter set contains the intended front-panel control set: input gain step, AC threshold, six time constants, three-position meter selection, stereo mode and power. DC threshold remains an internal calibration value.
- `processBlock` runs two sample-domain `LimiterChannel` feedback models in L/R or lateral/vertical mode. It is no longer a pass-through placeholder.
- The gain-control curve is generated from the fitted 6386 static model and a feedback law. It is not a full nonlinear simulation of the complete audio amplifier.
- `TimingNetwork` models the inferred S102 RC network with one-way charging. Its timing does not yet match the manual's absolute attack/release figures; see docs/07 and docs/12.
- Meter atomics are updated from two modeled 6386 plate-current banks. BAL / ZERO / BAL selector logic and front-panel balance/zero trim parameters are implemented; the exact shunt/movement transfer and VU scale are not calibrated.
- Gain tables are built in `prepareToPlay`; the current process path does not allocate memory.
- Optional calibration is read in `prepareToPlay`; calibration values are range-checked before being applied.

## Audio and control paths

**Audio path, current abstraction:** digital input -> input gain/stage gain -> sample-domain gain reduction lookup -> digital output.

**Control path, current abstraction:** modeled output sample magnitude -> effective sidechain gain and DC offset -> inferred one-way rectifier charge -> inferred timing RC network -> control voltage -> static 6386 gain-reduction lookup.

## Not implemented yet

- T101/T102/T103/T104 transformer frequency response, winding resistance, leakage inductance, magnetising inductance and core nonlinearity.
- Nonlinear tube audio-path behavior and its interaction with transformer loading.
- 12AX7, 12BH7A and 6973 sidechain amplifier dynamics.
- Full rectifier/bridge behavior and the physical control-voltage power stage.
- Verified S301 deck-by-deck stereo matrix wiring and exact V/L scaling.
- The BALANCE / ZERO / BALANCE selector now reads two modeled 6386 plate-current banks and their differential null; per-channel front-panel screwdriver BALANCE and ZERO trims are APVTS parameters saved with plugin state. The exact shunt/movement transfer and VU scale remain uncalibrated. The balance trim currently affects the meter-bank model only; audio-path asymmetry is not modeled because the nonlinear 6386 audio path is not yet implemented.
- Parameter smoothing and an oversampling decision backed by aliasing measurements. A custom vector-drawn hardware panel now replaces the generic editor in source, but its latest Windows build and visual comparison against the manual photo are pending.

## Build and validation status

- Standalone DSP headers/tests pass on Linux/g++17, including the latest meter-bank logic. The latest JUCE processor/editor source revision is awaiting its Windows/MSVC plugin build.
- JUCE 8.0.6 is fetched by CMake when no local checkout exists; a Windows x64 MSVC build of the VST3 target has succeeded (run 46635736600).
- Standalone DSP tests and the calibration tool have compiled and passed on Linux/g++17 and Windows/MSVC, including the earlier BAL/ZERO/BAL meter selector revision (run 46636819944). A Windows x64 VST3 artifact was uploaded by that run; the newer front-panel trim/custom-editor revision is pending run 46638142530.
- No Steinberg VST3 validator, FL Studio 26 load test or Cubase 13 load test has yet been performed.
