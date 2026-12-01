# 10 DSP ARCHITECTURE

Status legend: DOCUMENTED / INFERRED / FITTED / UNKNOWN.

## Current implementation state

- Parameter set contains the intended front-panel control set: input gain step, AC threshold, six time constants, three-position meter selection, stereo mode and power. DC threshold remains an internal calibration value.
- `processBlock` runs two sample-domain `LimiterChannel` feedback models in L/R or lateral/vertical mode. It is no longer a pass-through placeholder.
- The gain-control curve is generated from the fitted 6386 static model and a feedback law. It is not a full nonlinear simulation of the complete audio amplifier.
- `TimingNetwork` models the inferred S102 RC network with one-way charging. Its timing does not yet match the manual's absolute attack/release figures; see docs/07 and docs/12.
- The GUI timer calculates meter movement from two modeled 6386 plate-current banks; only control voltage and power state are published atomically by the audio callback. BAL / ZERO / BAL selector logic and front-panel balance/zero trim parameters are implemented; the exact shunt/movement transfer and VU scale are not calibrated.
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
- The BALANCE / ZERO / BALANCE selector reads two modeled 6386 plate-current banks and their differential null; per-channel front-panel screwdriver BALANCE and ZERO trims are APVTS parameters saved with plugin state. The exact shunt/movement transfer and VU scale remain uncalibrated. BALANCE changes the modeled bank-current balance; it does not yet model audio-path asymmetry because the nonlinear 6386 audio path is not implemented.
- A 5 ms one-pole smoothing stage now ramps input gain and AC-threshold changes; a 10 ms linear crossfade ramps the POWER switch between wet processing and dry bypass.
- Oversampling remains undecided pending aliasing measurements. The custom vector-drawn panel has cream analog meter faces, hardware selectors and engraved scales; final rendered visual review and Windows build remain pending.

## Build and validation status

- Earlier standalone DSP tests passed on Linux/g++17. The current development-branch source changes (meter GUI, aspect-preserving layout, smoothed gain/threshold, and power crossfade) have not yet been compiled or executed; do not treat the earlier CI results as validation of this revision.
- JUCE 8.0.6 is fetched by CMake when no local checkout exists; a Windows x64 MSVC build of the VST3 target has succeeded (run 46635736600).
- Previous Windows builds and tests apply only to earlier commits. The development branch is intentionally being assembled without triggering builds; compile and DAW validation are deferred until the implementation and visual review are complete.
- No Steinberg VST3 validator, FL Studio 26 load test or Cubase 13 load test has yet been performed.
