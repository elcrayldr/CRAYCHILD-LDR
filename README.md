# CRAY LDR — FAIRCHILD 670

Windows x64 VST3 project built with JUCE 8.0.6 and C++17.

This repository is an ongoing engineering reconstruction. It deliberately separates the existing calibrated limiter path from the experimental nonlinear tube path. **The current HEAD is not declared release-ready or hardware-accurate.**

## Current implementation

- Custom vector-drawn Fairchild-style front panel with APVTS parameter/state handling.
- Existing legacy limiter path retained as the default.
- Experimental 6386 differential audio path available through calibration configuration; it models two push-pull banks, load-line interaction, detector feedback, and BALANCE-dependent asymmetry.
- Experimental path uses 8x JUCE FIR oversampling and reports its host latency.
- BALANCE and ZERO trims are persisted as plugin parameters.
- Calibration parser rejects malformed, non-finite and out-of-range values.

## Experimental tube path

The experimental path is **disabled by default**. To enable it, create or edit:

`%APPDATA%\\CRAY LDR\\Fairchild670\\calibration.cfg`

Set:

```ini
tubePathEnabled=1
```

The current provisional calibration assumes:
- T101 is a UTC A-26 used in reverse from its 600-ohm line tap to the 30-kilohm CT winding (nominal 7.071:1 step-up).
- The input attenuator's default position contributes 7 dB attenuation and each push-pull bank receives one CT half-winding.
- T102 is a Triad HS-52 with a provisional 20-kilohm CT plate load.
- The tube-path output scaling and sidechain constants are fitted to the digitised-by-eye factory curve 3 points; they are not independent measurements of an original unit.

The tube path remains experimental. It does not yet include a fully coupled, dynamically validated T101/T102 transformer network, grid-current model, complete sidechain amplifier, or measured original-unit harmonic/frequency-response validation.

## Transformer evidence

The repository includes separate non-default parameter profiles for:
- T101/T201 — UTC A-26 reverse-input hypothesis.
- T102/T202 — Triad HS-52 current manufacturer data.
- T103/T203 — UTC Y-6431 reported ratio and inductance.
- T104/T204 — Chicago PSO-150 / Stancor catalogue data.

The profiles fix only the published or reported interface data. Missing pin/tap topology, production-revision differences, leakage inductance, interwinding capacitance, winding losses and core nonlinearity remain explicit unknowns. None of these profiles is currently inserted into the active audio path.

See `docs/18_TRANSFORMER_RESEARCH.md` and `docs/20_AUDIO_PATH_FIDELITY.md`.

## Build and tests

Requirements:
- Windows x64
- Visual Studio 2022 / MSVC
- CMake 3.22+
- JUCE 8.0.6 (fetched by CMake if no local `JUCE/` checkout exists)

Full build:

```powershell
cmake -S . -B build -DCRAY_BUILD_PLUGIN=ON -DCRAY_BUILD_DSP_TESTS=ON
cmake --build build --config Release --target CrayLdrFairchild670_VST3 test_dsp test_stage test_limiter test_transformer test_oversampling calibrate --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

JUCE-free DSP test build:

```powershell
cmake -S . -B build-dsp -DCRAY_BUILD_PLUGIN=OFF -DCRAY_BUILD_DSP_TESTS=ON
cmake --build build-dsp --config Release --parallel 2
ctest --test-dir build-dsp -C Release --output-on-failure
```

The JUCE-free build does not include `test_oversampling`; that test requires the JUCE-enabled configuration.

## Validation status

- Automated tests have been added for the tube model, push-pull harmonics, BALANCE behavior, transformer profiles, calibration parsing and 8x oversampling alias rejection.
- The latest calibration-validation CI failure was traced to an obsolete expected default and corrected in the test source.
- The latest HEAD has **not** been rebuilt after the current changes.
- No current-HEAD FL Studio 26 or Cubase 13 load/audition validation is claimed.
- No original Fairchild unit A/B, THD sweep, frequency-response measurement or transformer saturation comparison has been completed.

GitHub Actions are temporarily set to manual dispatch during this implementation phase to avoid builds being triggered by every incremental commit.
