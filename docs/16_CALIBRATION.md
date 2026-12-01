# 16 — Calibration and model parameter provenance

This document records the calibration parameters consumed by the DSP. A numerical fit is not evidence that the fitted value equals a physical component value.

## Current effective parameters

| Parameter | Default | Status | Interpretation |
|---|---:|---|---|
| `k` | 51.5 | FITTED | Effective sidechain gain used to fit the factory curve 3 |
| `vdc` | 68.5 V | FITTED | Effective DC offset used with `k` for curve 3 |
| `rSrc` | 200 ohm | FITTED / EFFECTIVE | Effective charging resistance fitted using a 90% gain-reduction criterion; not a measured transformer or rectifier source resistance |
| `zpp` | 20 kohm | PROVISIONAL / MANUFACTURER DATA | Triad HS-52 current datasheet lists a 20 kΩ CT primary; exact 1959 tap/connection must still be confirmed |
| `matrixScale` | 0.5 | UNKNOWN / PROVISIONAL | V/L encoding scale; 0.5 and 0.7071 remain plausible pending schematic winding/polarity trace |
| `dbfsToDbm` | 27 dBm | REFERENCE CHOICE | Maps digital full-scale peak to the manual's stated clipping reference; not a physical 600-ohm interface |
| `stageGainDb` | 7 dB | DOCUMENTED SPEC | Manual gain without limiting |
| `bPlus` | 240 V | DOCUMENTED / SCHEMATIC | Regulated B+ value used by the current stage model |
| `rk` | 730 ohm | INFERRED | R103 680 ohm plus half of R105 100 ohm |
| `tubePathEnabled` | 0 | OPT-IN | 0 keeps the legacy calibrated gain-law path; 1 enables the experimental instantaneous 6386 feedback path |
| `tubeGridDrive` | 38.7298 V/FS | INFERRED / PROVISIONAL | 24.524 V/FS × sqrt(30 kΩ / 600 Ω) × 10^(-7/20) ÷ 2; assumes reversed T101 A-26, 7 dB default input pad and one CT half-winding per bank |
| `tubeOutputScale` | 30.3778 digital peak/A | FITTED / PROVISIONAL | Output scaling fitted to unity at -5 dBm; absorbs unmodelled T102 ratio/loss and is not a measured transformer gain |
| `tubeK` | 61.7957 | FITTED | Sidechain gain fitted to manual curve 3 with the instantaneous tube path |
| `tubeVdc` | 79.5012 V | FITTED | Effective DC offset fitted to manual curve 3 with the instantaneous tube path |
| `balanceL`, `balanceR` | 0 ohm | PROVISIONAL | Front-panel R105/R205 balance screwdriver trim from centre; ±50 ohm equivalent range |
| `zeroL`, `zeroR` | 0 | PROVISIONAL | Internal meter null offset normalised to idle plate current; not a physical resistance value |

## Curve fitting and validation limits

- Curve 3 is the factory reference curve and was used to fit `k` and `vdc`. Its residual is therefore a calibration residual, not independent validation.
- Re-running the current offline fitter in CI gives curve 4: k=42.35, Vdc=0.00 V, RMS=0.297 dB; curve 5: k=11.96, Vdc=4.30 V, RMS=0.206 dB. These are separate two-parameter fits, not independent validation.
- The different fitted k/Vdc pairs show that the present model does not establish a physical AC/DC threshold-control mapping across curves 2, 3, 4 and 5. Curve 5 has only four points and cannot uniquely identify a continuous control law.
- Curve digitisation uncertainty is approximately ±0.3 dB according to the current project notes.
- `rSrc` depends on the selected attack-time measurement criterion and burst level. Do not label 200 ohm as the physical source impedance.
- The legacy active tube model is fitted to Tung-Sol 6386 reissue typical data at 100 V. Its plate-voltage dependence away from 100 V is extrapolated. The opt-in tube path uses the separate Raffensperger DAFx-12 equation fitted to GE ET-T1113 curves, but its complete circuit mapping remains provisional.
- The experimental tube-path static-equilibrium fit is approximately 0.20 dB RMS against the 12 curve-3 points after normalising output to unity at -5 dBm and fitting `tubeK`/`tubeVdc`. This is a calibration fit, not independent validation or a time-domain/DAW result.
- The experimental tube-path fit is conditional on `zpp=20 kΩ`, `tubeGridDrive=38.7298`, `rk=730 Ω` and the current GE-fitted tube equation. Changing any of these requires refitting `tubeOutputScale`, `tubeK` and `tubeVdc` against the reference curve.
- Transformer turns ratios, inductances, winding resistances, leakage inductance and core characteristics are not specified by the available manual data. Do not invent these values.

## External calibration file

Optional file:
`%APPDATA%/CRAY LDR/Fairchild670/calibration.cfg`

The file uses one `key=value` pair per line. It is read in `prepareToPlay`, never in the audio callback. Unknown keys, malformed values, non-finite numbers and values outside the safety ranges below are ignored.

| Key | Accepted safety range |
|---|---:|
| `k` | 0–1000 |
| `vdc` | 0–500 |
| `rSrc` | 1–1,000,000 |
| `zpp` | 100–1,000,000 |
| `matrixScale` | 0.01–2 |
| `dbfsToDbm` | -20–60 |
| `stageGainDb` | -30–30 |
| `bPlus` | 50–500 |
| `rk` | 10–10,000 |
| `tubePathEnabled` | 0 or 1 |
| `tubeGridDrive` | 0.01–1,000 |
| `tubeOutputScale` | 0.01–100,000 |
| `tubeK` | 0–1,000 |
| `tubeVdc` | 0–500 |

These are defensive input limits, not claims about valid Fairchild component tolerances. The front-panel BALANCE and ZERO screwdriver trimmers are APVTS parameters saved with the plugin state, not calibration.cfg entries.

Example:
```ini
# Effective model calibration; preserve a copy of the defaults before editing.
k=51.5
vdc=68.5
rSrc=200
zpp=20000
matrixScale=0.5
dbfsToDbm=27
stageGainDb=7
bPlus=240
rk=730
# Experimental path is disabled by default; set to 1 only for A/B evaluation.
tubePathEnabled=0
tubeGridDrive=38.7298
tubeOutputScale=30.3778
tubeK=61.7957
tubeVdc=79.5012
```

To A/B the experimental nonlinear tube path, change only `tubePathEnabled=1` and reload the plugin so `prepareToPlay` reads the file. It affects all four internal channel instances (L/R and L/V). Keep a copy of the default file; this mode is experimental and may not yet be stable enough for production sessions.

## Front-panel meter trims

The small BALANCE and ZERO screwdriver trims beneath each metering selector are front-panel controls:
- `balanceL`, `balanceR`: ±50 ohm equivalent balance travel around the centre of the 100 ohm R105/R205 adjustment.
- `zeroL`, `zeroR`: normalised meter-null offsets in the current meter model; these are not physical potentiometer resistance values.

They are saved as APVTS parameters in the plugin state and are not read from `calibration.cfg`. The legacy default audio path still uses the static BALANCE gain law. When `tubePathEnabled=1`, BALANCE also changes the two instantaneous 6386 bank currents in opposite directions and therefore produces an H2 component. That experimental path is not yet validated in FL Studio/Cubase and remains disabled by default.

## Remaining work

1. Trace S102/S202 and T101–T104 wiring from the original schematic.
2. Establish independent curve and transient validation. The release regression starts near 10 dB GR (manual p.4 specifies release from 10 dB limiting) and measures recovery to 1 dB; that 1 dB endpoint is a project test convention, not a quoted Fairchild endpoint. Attack is measured to 90% of final GR at all six positions. Position 4 is resolved: the original time-constant table image specifies 0.8 ms, matching the model's 0.818 ms; the searchable PDF OCR had incorrectly shown 0.4 ms.
3. Digitise GE ET-T1113 original 6386 plate/transfer curves and cross-validate the published equation; the source is located but the project has not yet completed its own curve extraction.
4. Trace T101–T104 pin/tap connections and fit the published UTC A-26, Triad HS-52, UTC Y-6431 and Chicago PSO-150 ratios. Obtain missing DCR, leakage, capacitance and core-loss measurements; keep transformer dynamics non-default until these are resolved.
5. Run standalone DSP tests using the JUCE-free CMake option, then build the Windows/MSVC VST3 and run the Steinberg validator and DAW tests. The new tube-path and transformer tests have been authored but not compiled or run.
