# 18 — Transformer research and evidence grading

## Source hierarchy

1. **December 1959 Fairchild manual and schematic**: authoritative for transformer reference designators, circuit placement and pin connections. It does not publish winding ratios, magnetising inductance, leakage inductance, DCR or core material.
2. **Original-unit owner/rewinder reports on GroupDIY (2008–2010)**: useful secondary evidence for original transformer makes and some winding data. These are not Fairchild factory drawings and must be treated as reported measurements, not guaranteed production-wide specifications.
3. **Sowter replacement catalogue**: useful evidence for modern replacement interface ratios and intended circuit positions. These are replacement designs, not proof of original Fairchild winding specifications.

## Reported original iron

| Fairchild ref | Reported original type | Reported details | Confidence / caveat |
|---|---|---|---|
| T101/T201 signal input | UTC A-26 used backwards, with A-33 shield can | Original-unit report: 2,000 turns #43 + 530 turns #37 + 2,000 turns #43; 50/50 core, 21 EI laminations, 1/2 x 7/8 in stack. UTC 1949 catalogue identifies A-26 as a push-pull low-level plate-to-multiple-line transformer, 30 kΩ plate-to-plate with 50–600 Ω line taps, 30 Hz–20 kHz. Reversed from the 600 Ω line tap to the 30 kΩ CT winding, the nominal voltage step-up is sqrt(30,000/600) = 7.071:1. | Strong identity and interface evidence; exact original Fairchild pin/terminal connection and DCR/Lm/leakage/capacitance remain unverified. A-33 is separately identified by UTC as a 20 dB Hipermalloy shield. |
| T102/T202 signal output | Triad HS-52 | Original-unit report: 255 turns #31, 1,425 turns #39, 1,425 turns #39, 255 turns #31; 50/50 core, 21 EI laminations, 1/2 x 7/8 in stack. Current Triad datasheet (29 Feb 2024): push-pull plates to universal line; 20 kΩ CT / 5 kΩ primary options; 600/250/150/62.5 Ω secondary taps; 5.6:1 turns ratio; 360 H minimum inductance at 1 V/60 Hz; primary section DCR 410/615 Ω and secondary section DCR 3.23/5.82/7.37/4.50 Ω. | Strong evidence for HS-52 identity and published model interface; exact 1959 production revision and Fairchild pin/tap connection still need confirmation. |
| T103/T203 control-amplifier input | UTC Y-6431 | Original-unit dissection/winding reports: approximately 10 H; two 500-turn #38 windings and two 4,800-turn #43 windings; UI31 laminations, 15/32 in stack, 49% nickel alloy and triple shielding. An owner measured approximately 1:9.7 (600 Ω to 55.3 kΩ) at 1 kHz and reported open-circuit rise at 40 kHz. | Strong secondary evidence for ratio and construction; exact 1959 pin connection, DCR, leakage and capacitance remain unverified. |
| T104/T204 control-amplifier output | Chicago Transformer PSO-150 | Original-unit report identifies PSO-150. Chicago's 1958 catalogue lists 10 kΩ CT primary, 600/150/16/8/4 Ω secondary taps, 3.94:1 turns ratio, 200 mA DC in primary, 15 W, and 50 Hz–10 kHz response. | Strong part/interface identification from a contemporaneous catalogue; exact Fairchild tap wiring, production revision, DCR, magnetising inductance and leakage remain unverified. |

## Sowter replacement designs — not original specifications

Sowter's current Fairchild replacement catalogue identifies:
- 8346E for T101/T201: 600 ohm / 50 kohm, ratio 1+1:9+9.
- 8344E for T102/T202: 60 kohm CT / 600 ohm, ratio 9+9:1+1.
- 8345E for T103/T203: 600 ohm / 170 kohm, ratio 17+17:1+1.
- 9643S for T104/T204: 10 kohm CT / 600 ohm, ratio 4:1, with a 9.5:1 feedback winding.

These are valuable circuit-interface references, but they are modern replacement designs. Do not silently substitute their ratios or magnetic parameters for the original UTC, Triad or Chicago parts.

A 2010 GroupDIY post lists the Sowter part numbers against the wrong T101/T102/T103 designators. The current Sowter catalogue labels are used above; the forum mapping is not adopted.

## Third-party simulator values — hypotheses only

A separate interactive Fairchild 670 circuit simulator publishes its own transformer parameters:
- T101: 600 ohm to 55.3 kohm, 4 H primary, 3 mH leakage.
- T102: 1.5 kohm to 600 ohm, 20 H primary, 4 mH leakage.
- T103: 600 ohm to 173 kohm, 10 H primary, 3 mH leakage.
- T104: 10 kohm plate-to-plate, 5 H per primary half, 1.25 H secondary, 222 mH feedback winding and coupling factor 0.999.

These are simulator model values, not measurements published by Fairchild. The simulator also labels T101 as UTC Y-6431, which conflicts with the original-unit reports identifying T101 as UTC A-26 and T103 as UTC Y-6431. Its T102 1.5 kohm:600 ohm interface also conflicts sharply with Sowter's 60 kohm CT:600 ohm replacement design. Preserve these as competing hypotheses; do not silently select one.

The simulator's timing-network notes agree with the general roles of C109/R137, R141/R138, C113/C111 and the slow C110/C112 branches. They do not prove the exact switch-deck charging paths. In particular, the current model's position-4 attack anomaly may arise because C111 is treated as direct capacitance for both charging and release; this must be checked against the actual diode and S102 deck wiring.

Reference: https://bench.swellamps.com/compressor-varimu-stereo-1959/

## Additional control-transformer evidence — UTC Y-6431 and Chicago PSO-150

### T103/T203 — UTC Y-6431

An original-unit owner measured approximately 1:9.7 at 1 kHz (600 Ω to 55.3 kΩ) and reported an open-circuit rise around 10 dB at 40 kHz. A separate dissection report identifies approximately 10 H, two 500-turn #38 windings and two 4,800-turn #43 windings, UI31 laminations, 49% nickel alloy, 15/32 in stack and triple shielding. The reported winding connection is cross-coil, so the 1:9.7 measured ratio is preferred over deriving a ratio from turn counts alone. The code profile fixes the reported ratio and approximate 10 H only; all unreported parasitics remain caller-supplied.

### T104/T204 — Chicago PSO-150

The original-unit report identifies Chicago PSO-150 for the control-amplifier output. Chicago's contemporaneous 1958 catalogue lists the PSO-150 as a 10 kΩ CT primary with 600/150/16/8/4 Ω secondary taps, 200 mA maximum DC in the primary, 15 W rating and 50 Hz–10 kHz frequency response. A separate Stancor catalogue no. 207 listing for PSO-150 gives a 3.94:1 turns ratio. The code profile fixes the published ratio only; DCR, magnetising inductance and leakage/capacitance remain caller-supplied.

## Manufacturer data — UTC A-26

The UTC 1949 catalogue identifies A-26 as a push-pull low-level plate-to-multiple-line transformer: 30 kΩ plate-to-plate and 50–600 Ω line taps, specified 30 Hz–20 kHz. The original-unit report says the Fairchild T101/T201 used this transformer backwards with an A-33 shield. If the 600 Ω line tap is the input and the 30 kΩ CT winding drives the grids, the nominal voltage step-up is 7.071:1. This is now the basis for the provisional tubeGridDrive calibration (24.524 V/FS × 7.071 × 10^(-7/20) ÷ 2 = 38.73 V/FS per bank, assuming the default 7 dB input pad and one CT half-winding per bank). It remains conditional on the actual Fairchild pin/tap connection; the catalogue does not provide the winding DCR, magnetising inductance, leakage or interwinding capacitance needed for a full dynamic model. The DAFx-12 paper's separate Np/Ns=9 input-transformer model is a competing simplified assumption, not the A-26 catalogue ratio; its port convention and relation to the original T101 connection remain unresolved. The utcA26ReverseInput() profile therefore fixes only the nominal ratio and requires all unreported parasitics from the caller.

## Manufacturer data — Triad HS-52

The original-unit report identifying T102/T202 as Triad HS-52 can now be cross-checked against Triad's current manufacturer datasheet (publish date 29 February 2024). It explicitly lists the application as push-pull plates to universal line and publishes the 5.6:1 ratio, primary/secondary impedance options, winding-section DCR, 360 H minimum inductance at 1 V/60 Hz, frequency-response points (-1.35 dB at 20 Hz and 0 dB at 20 kHz relative to 1 kHz), phase (+8.3° at 20 Hz; +0.06° at 20 kHz), and THD+N examples. These are specifications for the current HS-52 model, not a guarantee that every 1959 Fairchild-fitted HS-52 had identical production details or tap wiring. The original-unit winding report and manufacturer's current pinout must still be reconciled against the Fairchild schematic before assigning individual pins. A separate `triadHS52CurrentDatasheet()` profile now fixes only the published 5.6:1 ratio and 360 H minimum; source/load, DCR selection and unreported leakage/capacitance/core-loss values must be supplied explicitly. It is not connected to the active tube path.

## Published circuit-model parameter set (DAFx-12) — a separate hypothesis

Raffensperger's 2012 DAFx-12 paper publishes a WDF model parameter set for its simplified signal amplifier. It is useful as a reproducible research baseline, but it is not a Fairchild factory transformer specification and does not resolve the conflicts between reported original iron and replacement data.

For that paper's signal-amplifier model:
- Input transformer ratio is stated as Np/Ns = 9; output transformer ratio is stated as Np/Ns = 1/9 (retain the paper's port convention; do not silently reinterpret it).
- Both signal transformers use Rc = 10 kΩ and Lm = 35.7 H in the paper's circuit model. This Lm is about ten times lower than Triad's current HS-52 datasheet minimum of 360 H for T102; the winding convention or simplification behind this discrepancy is unresolved, so do not substitute the DAFx value for the HS-52 value.
- Table 2 input: Rp = 10 Ω, Lp = 4 mH, Rs = 50 Ω, Ls = 1 mH, Cw = 210 pF.
- Table 2 output: Rp = 5 Ω, Lp = 100 µH, Rs = 1 Ω, Ls = 400 µH, Cw = 1 pF.
- Its sidechain-input transformer uses Rp = 10 Ω, Lp = 2 mH, Rs = 50 Ω, Ls = 1 mH, Cw = 10 pF; the paper states Rc = 50 kΩ, Lm = 5.7 H and Np/Ns = 1/17 for that sidechain input model.

These values are now transcribed into `Source/dsp/TransformerProfiles.h` as explicitly labelled **DAFx-12 reference profiles** for signal input, signal output and sidechain input. External source/load impedances are caller-supplied. They are not measurements of T101/T102/T103/T104. The paper itself describes a simplified model and reports modelling choices; do not silently promote these numbers to original Fairchild component values or combine them with the UTC/Triad winding reports as if they were the same unit.

## Consequences for the DSP model

- `Calibration.h` now uses `zpp=20 kohm` as a PROVISIONAL T102 load based on the Triad HS-52 current datasheet's 20 kΩ CT primary and the original-unit report identifying HS-52 in T102. This is stronger than the prior 10 kΩ placeholder, but the original Fairchild pin/tap connection and production revision still need confirmation. Sowter's 60 kΩ CT replacement value is not used as the original load.
- A first numerical attempt to fit the current four-state `TransformerModel` to the HS-52 datasheet's 20 Hz/1 kHz/20 kHz magnitude and phase points, while fixing the published 5.6:1 ratio and 360 H minimum, did not reproduce all points simultaneously. The assumed source/DCR pin mapping or the simplified equivalent topology is insufficient; no fitted parasitics were promoted to code.
- T102's current HS-52 datasheet publishes 360 H minimum magnetising inductance and winding-section DCR; it does not publish leakage inductance, interwinding capacitance or a B-H loop. T101's A-26 catalogue gives interface impedance but not complete dynamic parasitics. A full nonlinear transformer model remains uncalibrated.
- Accordingly, the default legacy DSP path remains transformer-neutral. The opt-in tube path uses a fitted scalar output conversion that absorbs unknown T102 ratio/loss, plus a 5 Hz DC blocker; it does not yet run a dynamic transformer model. This avoids inventing frequency response, saturation, phase shift or loss. The separate `TransformerModel` profiles remain non-default until the winding connections and missing parasitics are reconciled.
- T101/T201 now has a catalogued A-26 30 kΩ CT / 50–600 Ω interface and a provisional 7.071:1 reverse-input ratio; winding connection and all dynamic parasitics remain unresolved. T103 still has reported winding/core details but requires a pin-level trace.
- T102/T202 are now strongly identified as Triad HS-52 by an original-unit report cross-checked against the manufacturer's current datasheet. The 5.6:1 interface and 360 H inductance are published; the exact 1959 pin/tap connection, production revision, and leakage/capacitance/core-loss parameters remain unresolved.
- T104/T204 now has a contemporaneous Chicago 1958 PSO-150 catalogue interface (10 kΩ CT to 600 Ω, 3.94:1, 50 Hz–10 kHz); exact Fairchild tap wiring and dynamic parasitics remain unverified.
- Until a transformer is measured or its winding/pin topology is fully resolved, the safe implementation is to keep transformer behavior ideal (unity transfer in the digital signal path) and expose any experimental model as explicitly non-default. Do not add arbitrary saturation, low-frequency roll-off or HF resonance merely to make the plugin sound coloured.

## References

- Fairchild December 1959 manual and schematic: https://thehistoryofrecording.com/Manuals/Fairchild/Fairchild_670_stereo_limiting_amplifier_instructions_Schematics.pdf
- GroupDIY, “Winding Specs Of Audio Transformers For The Fairchild 670” (Jan 2008): https://groupdiy.com/threads/winding-specs-of-audio-transfomerers-for-the-fairchild-670.26024/
- GroupDIY, “Fairchild 660/670 Transformers” (Mar 2010): https://groupdiy.com/threads/fairchild-660-670-transformers.38020/
- Sowter, “Vintage Compressor Transformers A to K” (replacement designs 8344E/8345E/8346E/9643S): https://www.sowter.co.uk/acatalog/VINTAGE-COMPRESSOR-TRANSFORMERS-A-to-K.html
- Triad Magnetics, HS-52 manufacturer datasheet, publish date 29 February 2024: https://www.triadmagnetics.com/Asset/HS-52_2-29-24-1-.pdf
- UTC, 1949 Ultra Compact Audio Units catalogue, A-26 specification (page 11): https://www.casa.co.nz/transformers/UTC-Catalogue-1949_20p.pdf
- GroupDIY, UTC Y-6431 ratio measurement (2005): https://groupdiy.com/threads/utc-y-6431-trafo-info.5342/
- GroupDIY, UTC Y-6431 dissection and core data (2009): https://groupdiy.com/threads/f670-t103-203-transformer-question.35482/
- Chicago Transformer, 1958 catalogue, PSO-150 specification (page 22): https://www.worldradiohistory.com/Archive-Catalogs/Suppliers/Chicago-Transformers-Catalog-ctc-1958.pdf
- Stancor, Transformer Catalogue no. 207, PSO-150 turns ratio listing (page 12): https://www.steampoweredradio.com/pdf/stancor/stancor%20transformer%20catalog%20number%20207.pdf
