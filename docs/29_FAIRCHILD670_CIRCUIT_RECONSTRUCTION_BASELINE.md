# Fairchild 670 circuit reconstruction baseline

Status: reference baseline for the circuit-faithful implementation phase. This document does not claim that the current plugin is a complete circuit emulation.

## Primary source

The Fairchild Model 670 instruction manual (December 1959; current Fairchild-hosted copy) includes the complete Model 670 schematic and operating specifications:

- https://fairchildusa.com/wp-content/uploads/2023/12/Fairchild-Model-670-Manual.pdf
- Schematic: manual schematic sheet, PDF page 14.
- Specifications and controls: manual pages 4–7.
- Balance/zero and threshold adjustment procedure: manual pages 11–12.

The schematic must be treated as the circuit authority. DAFx-12 is a useful published nonlinear/WDF modelling reference, but it is not the Fairchild schematic and must not silently replace its component values or topology.

## Hardware-level facts from the manual

- Two limiter channels; selectable LEFT-RIGHT or LAT-VERT matrix operation.
- Eight GE 6386 tubes in the complete unit.
- One push-pull audio gain-control stage per limiter channel.
- A separate amplifier/power chain generates the high-level DC control voltage.
- Nominal input and output impedances: 600 ohms.
- Nominal no-limiting gain: +7 dB.
- Published response: 40 Hz–15 kHz, ±1 dB.
- Published distortion: below 1% under the stated manual test conditions.
- Attack: 0.2 ms in positions 1, 2 and 6; 0.4 ms in positions 3, 4 and 5.
- Release from 10 dB limiting: 0.3 s, 0.8 s, 2 s and 5 s in positions 1–4; positions 5 and 6 are program-dependent.
- Variable compression ratio, specified as 1:1 to 1:20 above the predetermined threshold.
- Metering selectors measure the plate current of each control-tube bank; BAL / ZERO / BAL are calibration functions, not a generic output-level meter.

The manual also describes two distinct threshold adjustments: the front-panel AC threshold and an internal DC threshold. A single generic threshold parameter is not a complete representation of the original calibration procedure.

## Reconstruction constraints

### Audio path

1. Preserve the actual two-channel push-pull signal topology shown on the schematic.
2. Model the two halves as one coupled push-pull stage, not as two unrelated single-ended amplifiers whose outputs are subtracted after separate transformers.
3. If the reported Triad HS-52 output transformer is used, represent its two primary halves, centre tap/B+ connection and one shared secondary/load. Do not equate an ideal three-port transformer alone with the complete transformer.
4. Keep primary winding DCR, secondary winding DCR, magnetizing inductance, leakage and winding polarity explicit. Where the manufacturer does not publish a parameter, mark it unknown or measure it; do not silently substitute DAFx-12 values and label them HS-52 measurements.
5. The nonlinear GE 6386 bank must use the correct four triode sections per push-pull half, with the schematic's plate, grid and cathode networks and a verified DC operating point.
6. Audio-stage asymmetry must arise from actual branch parameters and BALANCE adjustment, not from an arbitrary post-stage harmonic control.

### Control-voltage path

1. Reconstruct the separate sidechain amplifier, rectifier and switched timing network from the schematic.
2. The sidechain must control the 6386 grid bias once. Do not cascade a second static gain-reduction law after the nonlinear audio stage.
3. Implement all six attack/release positions, including program-dependent recovery in positions 5 and 6.
4. Keep AC threshold, internal DC threshold, ZERO and BALANCE semantically distinct.
5. Metering must report the modelled control-tube bank current/differential current in the three selector positions. Calibrate needle travel and scale separately from gain reduction in dB.

### Calibration and validation

The following are release gates, not optional documentation:

- DC operating point for both 6386 banks: plate voltage, grid-to-cathode voltage, cathode voltage, total bank current, per-section current and per-section dissipation.
- Push/pull symmetry and BALANCE/ZERO adjustment behaviour.
- Transformer polarity, CT current balance and common-secondary loading.
- 600-ohm input/output gain calibration to the manual's +7 dB nominal gain.
- Frequency response against the manual's 40 Hz–15 kHz ±1 dB specification.
- THD and intermodulation tests at the manual's stated operating points.
- Attack and release measurements using the manual's 10 dB limiting reference, including positions 5 and 6 under isolated and sustained bursts.
- Stereo separation in LEFT-RIGHT and LAT-VERT modes.
- Stability, denormal behaviour, worst-case CPU and oversampling/aliasing measurements.
- Windows x64 VST3 validation plus real FL Studio and Cubase playback tests.

## Current repository status (audit)

The production processor currently calls `LimiterChannel::process()`. That is a calibrated feedback/gain-law approximation, not instantaneous nonlinear GE 6386 audio processing.

`DafxFullChannel` is a closed-loop DAFx-12 hybrid prototype. It is not the original Fairchild sidechain schematic.

`DafxSignalStage` currently instantiates two independent `DafxNonIdealTransformerCore` objects. Its push and pull outputs are not yet connected through one shared HS-52 centre-tapped primary and common secondary.

`Hs52CoupledWindingModel` and the three-port WDF nonlinear interconnection are research building blocks. They do not yet include the complete Fairchild B+ centre-tap source, verified plate/cathode branch topology and integrated GE 6386 bank.

The default leakage fixtures used by transformer tests are synthetic because the cited HS-52 datasheet does not publish leakage inductance, core saturation or hysteresis data.

## Implementation order

1. Transcribe the relevant schematic nets and component values into a pin/net connectivity table; independently review winding dots and B+ routing.
2. Solve and test the original 6386 DC operating point before any audio-rate integration.
3. Implement the shared CT transformer plus both nonlinear tube banks as one same-sample coupled solve.
4. Validate the signal stage with static transfer, waveform, THD, frequency-response and load tests.
5. Reconstruct and integrate the separate control-voltage amplifier, rectifier and six-position timing network.
6. Replace the active approximation only after the integrated circuit model passes the regression gates above.
7. Perform GUI, VST3 and real DAW validation; preserve the approximation as an A/B fallback until the circuit model is accepted.

A successful compile, VST3 validator run or isolated WDF unit test is necessary but does not, by itself, establish circuit fidelity.
