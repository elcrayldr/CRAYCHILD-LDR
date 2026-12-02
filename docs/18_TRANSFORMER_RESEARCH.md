# 18 — Transformer research and evidence grading

## Source hierarchy

1. **December 1959 Fairchild manual and schematic**: authoritative for transformer reference designators, circuit placement and pin connections. It does not publish winding ratios, magnetising inductance, leakage inductance, DCR or core material.
2. **Original-unit owner/rewinder reports on GroupDIY (2008–2010)**: useful secondary evidence for original transformer makes and some winding data. These are not Fairchild factory drawings and must be treated as reported measurements, not guaranteed production-wide specifications.
3. **Sowter replacement catalogue**: useful evidence for modern replacement interface ratios and intended circuit positions. These are replacement designs, not proof of original Fairchild winding specifications.

## Reported original iron

| Fairchild ref | Reported original type | Reported details | Confidence / caveat |
|---|---|---|---|
| T101/T201 signal input | UTC A-26 used backwards, with A-33 shield can | GroupDIY reports 2,000 turns #43 + 530 turns #37 + 2,000 turns #43; 50/50 core, 21 EI laminations, 1/2 x 7/8 in stack. Another post describes two 2,000-turn #43 sections and a 528/530-turn #37 winding. | Strong secondary report from a person handling an original transformer; exact terminal series/parallel and shielding effect still need a pin-level trace. |
| T102/T202 signal output | Triad HS-52 | Reported winding sections: 255 turns #31, 1,425 turns #39, 1,425 turns #39, 255 turns #31; 50/50 core, 21 EI laminations, 1/2 x 7/8 in stack. Triad's 1979–80 catalog specifies 20 kΩ CT to 600 Ω, 5.6:1 overall, P.P. plates to line. | The manufacturer catalog corroborates 5.6:1 overall; the likely 1425+1425 primary / 255+255 secondary grouping is consistent. Original unit pin assignment, winding dots and DCR/Lm/leakage still need tracing or measurement. |
| T103/T203 control-amplifier input | UTC Y-6431 | Reported as an approximately 10 H transformer. Winding report lists 500 turns #38 and 4,800 turns #43 on each of two coils; UI31 laminations, 15/32 in stack, 49% nickel alloy and triple shielding. | Detailed secondary winding report. Exact winding assignment/series-parallel connection must be traced from the original pinout before deriving the effective ratio. |
| T104/T204 control-amplifier output | Chicago Transformer PSO-150 | Original type reported by an owner/rewinder; exact original winding data not found in the cited posts. | Type identification is secondary evidence; electrical parameters remain unknown. |

## Manufacturer HS-52 catalog evidence

Triad's 1979–80 catalog lists HS-52 as a push-pull plate-to-line transformer with a 20 kΩ centre-tapped primary (also 5 kΩ connection), 600/250/150/62.5 Ω secondary options and 5.6:1 overall turns ratio. Its catalog DCR values are 815 Ω primary and 30 Ω secondary. The current Triad HS-52 datasheet (published 29 February 2024) independently specifies 5.6:1 and P.P. plates-to-universal-line use. It further gives section DCRs (1–2: 410 Ω; 3–4: 615 Ω; secondary sections: 3.23/5.82/7.37/4.50 Ω), minimum inductance of 360 H measured across 1–4 with 2+3 shorted at 1 V/60 Hz, and a 20 Hz–20 kHz response. Under Rs=20 kΩ/RL=600 Ω it reports −1.35 dB at 20 Hz, 0 dB at 20 kHz, +8.3° phase at 20 Hz, 0.06° at 20 kHz, and THD+N values of 0.009% (+24.5 dBu), 0.04% (0 dBu) and 0.4% (−20 dBu) at 1 kHz. The datasheet says its graph data came from a random sample measured with an Audio Precision APX555. These are useful present-production HS-52 bench targets only; they do not prove the 1959 Fairchild-installed unit has identical DCR, inductance, loading, pinout or winding-dot orientation.

Reference for current-production measurements: Triad HS-52 datasheet, publish date 2024-02-29, https://www.triadmagnetics.com/Asset/HS-52_2-29-24-1-.pdf. The datasheet's DCR and 360 H minimum inductance can guide a separate current-production profile and transformer regression; do not silently copy them into the original-iron profile.

## Output winding polarity evidence

A December 2014 GroupDIY discussion specifically about the Triad HS-52 OPT used in the Fairchild 670 reports that the 670 connects the HS-52 out of phase, with the primary terminal numbering reversed on the Fairchild schematic to restore the desired signal polarity after the inverting 6386 push-pull stage. This is useful secondary evidence that the HS-52 polarity cannot be wired by a generic catalogue convention. It is not a factory winding-dot drawing and does not, by itself, establish every original terminal-to-plate and secondary-to-output connection. Before implementing signs in the multiwinding model, trace the dots against Fairchild drawing 1A-96039 and the Triad HS-52 terminal diagram, then add a polarity regression that verifies common-mode cancellation and differential signal addition.

Source: GroupDIY, “Triad HS-52 OPT 20K-600”, Dec. 17, 2014, https://groupdiy.com/threads/triad-hs-52-opt-20k-600.58139/.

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

## Published DAFx-12 WDF parameter set — model data, not factory measurements

The full eight-page DAFx-12 paper has now been reviewed. Its Table 2 publishes WDF transformer parameters for its simulation:
- Signal input: Rp=10 ohm, Lp=4 mH, Rs=50 ohm, Ls=1 mH, Cw=210 pF, Np/Ns=9.
- Signal output: Rp=5 ohm, Lp=100 uH, Rs=1 ohm, Ls=400 uH, Cw=1 pF, Np/Ns=1/9.
- Sidechain input: Rp=10 ohm, Lp=2 mH, Rs=50 ohm, Ls=1 mH, Cw=10 pF, Np/Ns=1/17.

These are simulation-model parameters, not measurements of an original UTC A-26, Triad HS-52 or UTC Y-6431. The stated signal-output ratio Np/Ns=1/9 conflicts with some replacement-catalogue interpretations; preserve both as competing evidence. The DAFx paper also reports the signal-stage input/output transformer ratios and a hybrid WDF/black-box sidechain model; mapping is documented in docs/21_DAFX_MODEL_MAPPING.md.

The paper's own limitations matter:
- The model was compared to circuit simulation and digitized manual curves, not to an original hardware unit.
- Its no-limiting gain differs from the manual.
- It reports substantial odd-harmonic distortion and transient errors from unit delays in the sidechain.
- It uses 8x oversampling to reduce aliasing and bilinear discretization errors.
- The authors explicitly call for quantitative/qualitative comparison with original hardware.

Use DAFx-12 as a strong reproducible model baseline, not as proof of the original transformer's exact magnetic behavior.

## Consequences for the DSP model

- The present `zpp=10 kohm` value in `Calibration.h` remains an UNKNOWN model placeholder. The HS-52 catalog's 20 kΩ CT primary impedance is manufacturer evidence for the transformer type, but the Fairchild schematic's exact T102 loading and connection must still be traced before changing the modeled `zpp`. The 60 kΩ CT value of Sowter 8344E remains replacement-only evidence.
- No transformer saturation curve, B-H loop, core area/stack, primary DCR, secondary DCR, magnetising inductance, leakage inductance or interwinding capacitance is yet established well enough for a faithful nonlinear transformer model.
- T101 and T103 have reported winding/core details that can guide a later parameterised model, but the winding connections must be reconciled with the schematic first.
- T102 has a reported winding section count and core description, but not a verified winding connection.
- T104 has the weakest original electrical evidence; its replacement's 10 kohm CT / 600 ohm interface must remain a replacement reference only.
- Until a transformer is measured or its winding/pin topology is fully resolved, the safe implementation is to keep transformer behavior ideal/provisional and expose any experimental model as explicitly non-default. Do not add arbitrary saturation, low-frequency roll-off or HF resonance merely to make the plugin sound coloured.

## References

- Fairchild December 1959 manual and schematic: https://thehistoryofrecording.com/Manuals/Fairchild/Fairchild_670_stereo_limiting_amplifier_instructions_Schematics.pdf
- GroupDIY, “Winding Specs Of Audio Transformers For The Fairchild 670” (Jan 2008): https://groupdiy.com/threads/winding-specs-of-audio-transfomerers-for-the-fairchild-670.26024/
- GroupDIY, “Fairchild 660/670 Transformers” (Mar 2010): https://groupdiy.com/threads/fairchild-660-670-transformers.38020/
- Sowter, “Vintage Compressor Transformers A to K” (replacement designs 8344E/8345E/8346E/9643S): https://www.sowter.co.uk/acatalog/VINTAGE-COMPRESSOR-TRANSFORMERS-A-to-K.html
