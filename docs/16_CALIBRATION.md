# 16 — Calibration and model parameter provenance

This document records the calibration parameters consumed by the DSP. A numerical fit is not evidence that the fitted value equals a physical component value.

## Current effective parameters

| Parameter | Default | Status | Interpretation |
|---|---:|---|---|
| `k` | 51.5 | FITTED | Effective sidechain gain used to fit the factory curve 3 |
| `vdc` | 68.5 V | FITTED | Effective DC offset used with `k` for curve 3 |
| `rSrc` | 200 ohm | FITTED / EFFECTIVE | Effective charging resistance fitted using a 90% gain-reduction criterion; not a measured transformer or rectifier source resistance |
| `zpp` | 10 kohm | UNKNOWN | T102 plate-to-plate reflected load; curve 3 static fit is weakly sensitive to it |
| `matrixScale` | 0.5 | UNKNOWN / PROVISIONAL | V/L encoding scale; 0.5 and 0.7071 remain plausible pending schematic winding/polarity trace |
| `dbfsToDbm` | 27 dBm | REFERENCE CHOICE | Maps digital full-scale peak to the manual's stated clipping reference; not a physical 600-ohm interface |
| `stageGainDb` | 7 dB | DOCUMENTED SPEC | Manual gain without limiting |
| `bPlus` | 240 V | DOCUMENTED / SCHEMATIC | Regulated B+ value used by the current stage model |
| `rk` | 730 ohm | INFERRED / CONFLICTING | Legacy meter model uses R103 680 ohm plus half of R105 100 ohm; DAFx-12 WDF model instead uses R11=R21=705 ohm. Reconcile the actual pot network before using either as a physical audio-stage value |
| `balanceL`, `balanceR` | 0.5 position | SCHEMATIC-DERIVED / PROVISIONAL | 100 ohm front-panel R105/R205 pot position; mapped to ±50 ohm offsets. Legacy meter model applies this around rk=730 ohm; WDF candidate uses DAFx nominal R11=R21=705 ohm. Exact network transfer remains unresolved |
| `zeroL`, `zeroR` | 0.383 position | SCHEMATIC-DERIVED / PROVISIONAL | 2.5 kohm linear front-panel pot between -18.8 V and ground; nominal wiper -7.2 V (DAFx-12 grid-bias reference) |

The -18.8 V ZERO-pot rail, 2.5 kohm pot value and 100 ohm BALANCE pot value are taken from a third-party schematic-derived bench simulator, not from a factory measurement. Treat those physical pot details as provisional until the original schematic artwork is traced at pin/component level. DAFx-12 independently uses nominal grid bias Vbias=-7.2 V and balance values R11=R21=705 ohm, Vbal=-3.1 V.

## Curve fitting and validation limits

- Curve 3 is the factory reference curve and was used to fit `k` and `vdc`. Its residual is therefore a calibration residual, not independent validation.
- Re-running the current offline fitter in CI gives curve 4: k=42.35, Vdc=0.00 V, RMS=0.297 dB; curve 5: k=11.96, Vdc=4.30 V, RMS=0.206 dB. These are separate two-parameter fits, not independent validation.
- The different fitted k/Vdc pairs show that the present model does not establish a physical AC/DC threshold-control mapping across curves 2, 3, 4 and 5. Curve 5 has only four points and cannot uniquely identify a continuous control law.
- Curve digitisation uncertainty is approximately ±0.3 dB according to the current project notes.
- `rSrc` depends on the selected attack-time measurement criterion and burst level. Do not label 200 ohm as the physical source impedance.
- The current tube model is fitted to Tung-Sol 6386 reissue typical data at 100 V. Its plate-voltage dependence away from 100 V is extrapolated. Original GE ET-T1113 (8-54) transfer and plate curves at 100–300 V have now been located; refitting to these original curves is required before claiming accuracy near the Fairchild operating region.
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

These are defensive input limits, not claims about valid Fairchild component tolerances. The front-panel BALANCE and ZERO screwdriver trimmers are APVTS parameters saved with the plugin state, not calibration.cfg entries. BALANCE is represented as a 0–1 pot position (0.5 nominal); ZERO is represented as a 0–1 pot position (7.2/18.8 nominal).

Example:
```ini
# Effective model calibration; preserve a copy of the defaults before editing.
k=51.5
vdc=68.5
rSrc=200
zpp=10000
matrixScale=0.5
dbfsToDbm=27
stageGainDb=7
bPlus=240
rk=730
```

## Front-panel meter trims

The small BALANCE and ZERO screwdriver trims beneath each metering selector are front-panel controls:
- `balanceL`, `balanceR`: 0–1 position of the 100 ohm R105/R205 trimmer pair; the current meter model maps this to complementary ±50 ohm offsets around 705 ohm nominal legs.
- `zeroL`, `zeroR`: 0–1 position of the 2.5 kohm ZERO trimmer between -18.8 V and ground. Position 7.2/18.8 gives the DAFx-12 nominal -7.2 V grid bias.
- The legacy gain-law path converts ZERO movement into an equivalent control-voltage shift with 5 ms smoothing. This is a functional approximation; the full WDF signal stage must apply the actual grid bias and cathode/balance network.

They are saved as APVTS parameters in the plugin state and are not read from `calibration.cfg`. The BALANCE trim currently affects the meter-bank model only; push/pull audio-path asymmetry is not yet modeled. The exact R105/R205 transfer law remains provisional until the schematic is traced pin by pin.

## Remaining work

1. Trace S102/S202 and T101–T104 wiring from the original schematic.
2. Establish independent curve and transient validation, including a consistent attack/release measurement definition.
3. Digitize the original GE 6386 ET-T1113 transfer/plate curves at 100–300 V, refit the Koren-section model, and validate against held-out curve points.
4. Obtain transformer measurements or keep transformer behavior ideal and explicitly provisional.
5. Run the Steinberg VST3 validator and DAW tests. Linux standalone tests and one Windows/MSVC VST3 build have passed; the meter selector and DSP passed Windows/MSVC in run 46636819944; the newer APVTS front-panel BALANCE/ZERO trim and custom editor revision is awaiting Windows validation.
