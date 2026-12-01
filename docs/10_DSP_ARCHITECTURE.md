# 10 DSP ARCHITECTURE

Status legend: DOCUMENTED / INFERRED / FITTED / UNKNOWN.

## Current implementation state

- Parameter set contains the intended front-panel control set: input gain step, AC threshold, six time constants, three-position meter selection, stereo mode and power. DC threshold remains an internal calibration value.
- `processBlock` runs two sample-domain `LimiterChannel` feedback models in L/R or lateral/vertical mode. It is no longer a pass-through placeholder.
- The gain-control curve is generated from the fitted 6386 static model and a feedback law. It is not a full nonlinear simulation of the complete audio amplifier.
- `TimingNetwork` models the inferred S102 RC network with one-way charging. Its timing does not yet match the manual's absolute attack/release figures; see docs/07 and docs/12.
- Meter atomics are now updated from the modeled 6386 push-pull stage current. This is only a plate-current proxy; the exact meter switching/calibration and hardware correspondence are not validated.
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
- Parameter smoothing, oversampling decision backed by aliasing measurements, and complete front-panel GUI.

## Build and validation status

- Standalone DSP tests have historical Linux/g++17 results only; the most recent source edits have not been executed.
- JUCE 8.0.6 is fetched by CMake when no local checkout exists; a Windows x64 MSVC build of the VST3 target has succeeded (run 46635736600).
- Standalone DSP tests and the calibration tool have compiled and passed on Linux/g++17 and Windows/MSVC, including the BAL/ZERO/BAL meter selector revision (run 46636819944). A Windows x64 VST3 artifact was uploaded by that run.
- No Steinberg VST3 validator, FL Studio 26 load test or Cubase 13 load test has yet been performed.
