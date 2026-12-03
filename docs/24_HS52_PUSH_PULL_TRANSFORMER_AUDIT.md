# HS-52 push-pull output transformer audit

Status: manufacturer reference data captured; a shared three-port push/pull magnetic state-space/WDF building block now exists and is regression-tested. The complete Fairchild plate-supply, tube, CT and secondary-load network is not yet integrated. Do not activate the experimental WDF path as a Fairchild 670 circuit emulation.

## Manufacturer data

Triad identifies the HS-52 as an output transformer for **push-pull plates to universal line**. The 600-ohm and 250-ohm secondary connections are balanced centre-tap connections. Published nominal data:

| Parameter | Published value |
|---|---:|
| Primary | 20 kΩ CT / 5 kΩ parallel |
| Secondary taps | 600 / 250 / 150 / 62.5 Ω |
| Overall turns ratio | 5.6:1 |
| Minimum primary inductance | 360 H, 1 V at 60 Hz, terminals 1–4 with 2+3 shorted |
| Primary DCR sections | 410 Ω (1–2), 615 Ω (3–4) |
| Secondary DCR sections | 3.23 Ω (5–6), 5.82 Ω (6–7), 7.37 Ω (8–9), 4.50 Ω (9–10) |
| Gain at 1 kHz, Rs=20 kΩ, RL=600 Ω | −15.6 dB |
| Response at 20 Hz / 20 kHz relative to 1 kHz | −1.35 dB / 0.00 dB |
| Phase at 20 Hz / 20 kHz | +8.3° / +0.06° |
| CMRR at 60 Hz / 1 kHz | 86.4 dB / 85.6 dB |

The 5.6:1 ratio reflects 600 Ω to 18.816 kΩ, close to the nominal 20 kΩ CT primary. The complete series DCR sums from the published winding sections are 1025 Ω primary and 20.92 Ω secondary for the 600-ohm connection.

Sources:
- Triad HS-52 manufacturer datasheet (29 February 2024): https://www.triadmagnetics.com/Asset/HS-52_2-29-24-1-.pdf
- Triad HS-52 product page, including push-pull application and balanced CT note: https://www.triadmagnetics.com/item/audio-transformers/hermetically-sealed-low-level-audio-transformers/hs-52
- Triad HS-series catalogue: https://catalog.triadmagnetics.com/Asset/HS-Series-1.pdf

## What the current code does not model

`DafxNonIdealTransformerCore` is a one-port equivalent using the published DAFx-12 simulation parameter set. Its `signalOutput()` values (35.7 H magnetizing inductance, 5 Ω primary resistance, 100 µH primary leakage, 1 Ω secondary resistance, 400 µH secondary leakage, 1 pF interwinding capacitance and a 375 Ω secondary load) are **not HS-52 measurements**.

`DafxSignalStage` currently creates a separate transformer core for each tube half. The two halves therefore do not share one centre-tapped primary and one common secondary/load. Subtracting the two independent outputs after their individual transformers is not equivalent to a coupled push-pull transformer.

`Hs52TransformerReference.h` records manufacturer values. `Hs52CoupledWindingModel.h` now models two signed primary half-windings and one common secondary with a shared magnetizing inductance matrix, published winding DCR and explicitly supplied leakage values. `WDFThreePortConnection.h` and `WDFThreePortNonlinearConnection.h` solve the simultaneous three-port interconnection, with the magnetic state advanced once per converged sample. `DafxTubeWdfPort` exposes the GE 6386 plate-conduction law and its reflection derivative for nonlinear coupling.

This is a linear magnetic-core model with a nonlinear tube one-port building block, not yet a full Fairchild amplifier. Leakage values in regression fixtures are synthetic, and the manufacturer sheet does not publish leakage, interwinding capacitance, core loss or saturation data. The CT B+ source network, exact Fairchild wiring/dot assignment, and both plate/cathode branches still need to be assembled and validated.

## Required implementation before WDF integration

1. Complete the integration of the existing coupled push-pull network into the signal stage: two primary half-windings, one shared magnetic core and one shared secondary/load, with the B+ centre-tap source represented explicitly.
2. Preserve winding polarity and centre-tap orientation from the actual HS-52 connection diagram. Do not infer dot polarity from turns ratio alone.
3. Include measured primary/secondary DCR and the 360 H minimum magnetizing-inductance reference. Leakage, interwinding capacitance and core-loss values must be sourced or measured; do not silently reuse DAFx-12 placeholders as HS-52 data.
4. Connect both GE 6386 nonlinear ports and their plate-supply/cathode networks to the shared transformer. Solve the two nonlinear tube halves jointly through the transformer and secondary load; do not advance transformer state twice per sample during an iterative solve.
5. Validate at 600 Ω against Triad's gain, frequency response, phase and CMRR data, then test DC imbalance, unequal tube halves, low-frequency saturation and alternative secondary loads.

Until these conditions are met, keep the WDF path experimental and keep the legacy processor path clearly labelled as a Fairchild-inspired approximation.
