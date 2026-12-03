# Fairchild 670 — schematic-driven reconstruction audit

Date: 2026-12-03
Branch: `dev/precompile-finalization-dsp`

## Source hierarchy

1. Fairchild Model 670 Instruction Manual, official PDF, schematic sheet labelled MODEL 670 SCHEMATIC (PDF page 14):
   https://fairchildusa.com/wp-content/uploads/2023/12/Fairchild-Model-670-Manual.pdf
2. User-supplied Scribd copy of the one-page schematic:
   https://es.scribd.com/doc/291182343/Fairchild-670-Schematic
3. P. Lazzarini et al., “Toward a Wave Digital Filter Model of the Fairchild 670 Limiter”, DAFx-12:
   https://www.dafx12.york.ac.uk/papers/dafx12_submission_9.pdf

The Scribd preview is a single low-resolution page. The official manual schematic is the preferred readable reference. The DAFx paper is a useful reduced-order model, not a substitute for tracing the original schematic.

## Confirmed architecture and specifications

- The unit contains two limiter channels; each channel has a single push-pull audio gain stage and a separate amplifier chain that generates the DC control voltage.
- The complete stereo unit uses eight 6386 dual-triode valves: four 6386 bottles per channel, eight triode sections per channel, four triode sections in parallel on each push-pull half.
- The control chain is not simply a detector connected directly to a static gain curve. It includes the sidechain amplifier, rectification/control-voltage generation, and the timing network.
- The original manual specifies 600-ohm input and output impedances, nominal gain of 7 dB without limiting, +27 dBm clipping point, and less than 1% harmonic/intermodulation distortion up to +18 dBm output without limiting.
- Attack: 0.2 ms in positions 1, 2 and 6; 0.4 ms in positions 3, 4 and 5.
- Release from 10 dB limiting: 0.3 s, 0.8 s, 2 s, 5 s; positions 5 and 6 are program-dependent, with the published nominal behaviors 2/10 s and 0.3/10/25 s respectively.
- Threshold behavior is shaped by AC and DC threshold functions. The factory curve is not represented by one universal threshold number.

## Source-code audit (current branch)

### Production audio path
`Source/PluginProcessor.cpp` calls `chA.process()` and `chB.process()`. It does not instantiate or call `DafxFullChannel`. Therefore the current production path is still the legacy calibrated gain-law implementation, not the WDF circuit path.

### Experimental signal path
`Source/dsp/DafxSignalStage.h` constructs:
- one input transformer;
- one `DafxTubeHalfStage` for push;
- one separate `DafxTubeHalfStage` for pull;
- each half-stage owns its own `DafxNonIdealTransformerCore`.

The two transformer cores are not a physically shared HS-52 secondary/core. The cathode branches are coupled by a one-sample bidirectional delay, which is not equivalent to a jointly solved magnetic push-pull transformer.

### HS-52 model
`Source/dsp/Hs52CoupledWindingModel.h` is a three-winding linear coupled-inductor building block (push half, pull half, common secondary). It currently:
- is not instantiated in `DafxSignalStage`;
- has no explicit B+ center-tap source/network port;
- requires explicit positive leakage-inductance values, which are not supplied by the datasheet;
- does not model saturation, hysteresis, frequency-dependent losses or winding capacitance.

It must not be described as a complete HS-52 model or as integrated circuit behavior.

### Control path
`Source/dsp/DafxFullChannel.h` is a closed-loop DAFx-style prototype, but is unused by the production processor. Its sidechain and timing behavior remain a reduced-order approximation pending tracing/calibration against the original schematic and manual.

## Required implementation order

1. Transcribe the channel-A schematic into a netlist with node names, component references, values, valve section assignments, transformer winding dots and power rails. Channel B can then be checked as the corresponding numbered copy.
2. Solve the DC operating point before audio-rate processing. Report per-section plate voltage/current, grid bias, cathode voltage, dissipation, B+ current and push/pull mismatch. Reject nonphysical or unstable solutions.
3. Build the actual shared push-pull output transformer network. The center tap/B+ feed and both primary halves must be represented in the same electrical network; the common secondary load and sidechain loading must be explicit. Do not retain two independent output transformer cores.
4. Implement the signal/control interface from the schematic: the sidechain must drive the grid-control node once, with no second post-stage gain-reduction law.
5. Implement the original six timing positions and program-dependent recovery, then validate measured envelope behavior against the manual's published values.
6. Calibrate level scaling to the manual's 600-ohm and dBm reference conditions.
7. Only then route the production processor through the new circuit engine.

## Release gates

- DC operating point converges from cold start and after reset.
- Push/pull symmetry and winding polarity pass differential/common-mode tests.
- No double application of gain reduction.
- Unity/no-limiting gain, frequency response, THD/IMD, attack, all six releases, overload recovery and stereo separation are measured.
- No NaN/Inf, runaway state, denormal burst or audio-thread allocation.
- CPU and latency measured at 44.1/48/88.2/96 kHz and representative buffer sizes.
- VST3 Validator passes; then manual host checks in FL Studio and Cubase.
- GUI meter is checked with real audio playback, not only repaint/unit tests.

## Important data discipline

Do not invent HS-52 leakage inductance, winding capacitance, core hysteresis parameters, GE 6386 curves, or factory bias values. Mark unavailable quantities as unknown and use measured data or explicit sensitivity ranges. A successful build is not evidence of sonic fidelity.
