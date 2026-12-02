# 21 — DAFx-12 MODEL MAPPING

## Source status

Raffensperger, Peter, "A Wave Digital Filter Model of the Fairchild 670 Limiter", DAFx-12 (2012), full eight-page paper reviewed:
https://www.dafx.de/paper-archive/2012/papers/dafx12_submission_9.pdf

This is a peer-reviewed engineering model and a strong implementation reference. It is not a measurement of an original hardware unit. The paper compares its equations with circuit-simulation results and with digitized manual curves; its conclusion explicitly calls for comparison with original hardware.

## Model elements now added as isolated candidates

| DAFx element | Equation / data | Repository implementation | Integration status |
|---|---|---|---|
| GE 6386 remote-cutoff triode | Eq. 1 / Table 1, fitted to GE 6386 curves | `Source/dsp/Tube6386GE.h` | Candidate only; active limiter still uses old Koren-weighted model |
| Nonlinear tube WDF port | Eqs. 7–8, Newton–Raphson solve | `Source/dsp/DafxTubePort.h` | Candidate primitive only; surrounding WDF port resistance must come from the circuit network |
| Sidechain Class-B first stage | Eq. 10, φAC and φDC | `Source/dsp/DafxSidechain.h` | Candidate only |
| Sidechain Class-A stages | Eq. 11, gain 8.4, ±100 V clip | `DafxSidechain.h` | Candidate only |
| Germanium bridge and current saturation | Eqs. 12–14, Vd=0.3 V, λ=10, Rout=160 Ω, Imax=0.5 A | `DafxSidechain.h` | Candidate only |
| Six-position timing network | Fig. 8 / Table 3 | `TimingNetwork::stepCurrent()` | Candidate current-source drive; old limiter still uses voltage-source `step()` |
| Signal amplifier push/pull stage | Figs. 5–6, Eqs. 4–9 | Not integrated | Next major DSP task |
| WDF passive primitives | DAFx-12 Sec. 3, Figs. 3–4 | `WDFAdaptors.h`, `WDFLinearElements.h`, `WDFNodes.h` | Same-sample affine scattering through series/parallel/ideal-transformer nodes; internal ideal-source/Thevenin and nonlinear tube-boundary regressions pass Windows x64 CI (CTest 4/4). Full circuit topology and transformer response validation remain open |
| Signal and sidechain transformers | Table 2 | `WDFIdealTransformer.h` provides the lossless ideal two-port primitive | Winding loss/leakage/core loss and circuit tree are not integrated; model values are secondary evidence, not original-unit measurements |

## GE 6386 equation

The candidate `Tube6386GE` implements the published single-section model:

[
I_a = rac{p_1 V_{ak}^{p_2}}
{(p_3-p_4V_{gk})^{p_5},[p_6+exp(p_7V_{ak}-p_8V_{gk})]}
]

with the eight parameters from DAFx-12 Table 1. The fitted data points are taken from the original GE 6386 datasheet. The candidate is bounded to the manufacturer's 0–300 V plate-voltage range and -50–0 V fitted grid-voltage range.

The current `Tube6386.h` model remains active until the complete signal-stage topology is replaced and validated. Do not change the active tube model in isolation: the current `PushPullStage` has a simplified bias/load equation that is not the DAFx WDF topology.

## Signal amplifier facts from DAFx-12

- B+ is shown as 240 V.
- DAFx-12's modeled tube port uses a factor of two on the single-section GE 6386 equation. A schematic-derived third-party simulator and the original schematic tube designations show four 6386 triode sections per push/pull half. The original Fairchild profile therefore uses a current multiplier of four. The DAFx paper profile remains at two to reproduce its published simulation. The 6386 is a twin triode, so tube count and section count must not be conflated; the pin-level mapping must still be verified against the full high-resolution schematic before claiming exact tube-parallel topology.
- The simplified bias/balance network uses R11=R21=705 Ω and Vbal=-3.1 V.
- R12=R22=33 Ω are sensing resistors.
- RL1=RL2=100 kΩ model the sidechain loading and grid impedance.
- C1=4 µF is treated specially to avoid a delay-free loop.
- The grid bias includes Vbias=-7.2 V, attributed to the front-panel ZERO adjustment.
- The paper solves the tube/transformer WDF equations using Newton–Raphson and a unit delay in selected feedback paths.
- The output is the difference between the push and pull half outputs.

The repository's `originalIronHypothesis()` profile now uses four triode sections per half; `dafxReference()` deliberately preserves two. This does not by itself establish the full WDF topology or original transformer response. The present static scalar-gain limiter is not yet a full Fairchild signal amplifier. In particular, the front-panel ZERO and BALANCE controls must eventually affect the modeled bias/balance network, not only the meter display.

## Transformer values in the DAFx model

Table 2 gives the following WDF model values. These are parameters used by the paper's simulation, not factory winding measurements:

| Transformer | Rp | Lp | Rs | Ls | Cw | Turns ratio stated in paper |
|---|---:|---:|---:|---:|---:|---:|
| Signal input | 10 Ω | 4 mH | 50 Ω | 1 mH | 210 pF | Np/Ns=9 |
| Signal output | 5 Ω | 100 µH | 1 Ω | 400 µH | 1 pF | Np/Ns=1/9 |
| Sidechain input | 10 Ω | 2 mH | 50 Ω | 1 mH | 10 pF | Np/Ns=1/17 |

The output ratio notation conflicts with some modern replacement catalogue interpretations. Preserve the paper's exact notation and do not silently substitute it for an original Triad HS-52 winding ratio.

## Sidechain mapping

The paper treats the AC threshold control as an effective voltage-divider ratio φAC in [0,1]. It reports that the paired 100 kΩ pots and 24 kΩ resistors produce an effective 76 kΩ piecewise-linear taper. The DC threshold is a 100 kΩ linear internal screw adjustment, represented by φDC. The model uses:

- φDC' = 12.2(φDC + 0.1)
- Vpot = φAC * VRload / 2
- Vstage1 = softplus(Vpot-φDC') - softplus(-Vpot-φDC')
- Vstage3 = clamp(8.4 * Vstage1, -100 V, +100 V)
- Vdiff = |Vstage3| - previous Vsc
- Bridge current and current saturation from Eqs. 12–14.

The candidate code accepts VRload from a future sidechain input-transformer model. It does not invent the transformer gain or loading. The timing-network current-source method now uses trapezoidal/bilinear companion models for CT, CU and CV, matching the paper's discretization family. It still needs numerical comparison against the paper's time-domain traces and the manual release criteria.

## Timing network cross-check

DAFx-12 Table 3 independently confirms the six-position timing-network component values already encoded in `TimingNetwork::configure()`:

| Position | CT | CU | CV | RT | RU | RV |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 2 µF | 8 µF | 20 µF | 51.9 kΩ | open | open |
| 2 | 2 µF | 8 µF | 20 µF | 149.9 kΩ | open | open |
| 3 | 4 µF | 8 µF | 20 µF | 220 kΩ | open | open |
| 4 | 8 µF | 8 µF | 20 µF | 220 kΩ | open | open |
| 5 | 4 µF | 8 µF | 20 µF | 220 kΩ | 100 kΩ | open |
| 6 | 2 µF | 8 µF | 20 µF | 220 kΩ | 100 kΩ | 100 kΩ |

The current-source timing-network method was added as a candidate. The existing voltage-source method remains active until the DAFx sidechain is calibrated and integrated.

## Oversampling and model limitations

DAFx-12 renders at 44.1 kHz with 8x oversampling and explains that oversampling reduces aliasing and errors caused by bilinear discretization and fictitious feedback delays. It also notes transient errors from the sidechain unit delay, and that its no-limiting gain differs from the manual. The paper reports substantial odd-harmonic distortion in its model and explicitly says hardware comparison is needed.

Therefore:
- 8x is the published reference setting, not an automatically accepted final setting. Measure aliasing and CPU before fixing it.
- Do not claim hardware fidelity from a match to the paper's circuit simulation.
- Compare no-limiting gain, static curves, transient response and distortion against the 1959 manual and, if possible, an original 670.
- Keep the current active path until the candidate WDF signal stage and sidechain are integrated and pass regression tests.

## Current status

**Do not integrate `DafxSignalStage` into the active processor yet.** The candidate was corrected on `dev/precompile-finalization-dsp` to instantiate the 33 Ω plate/sensing resistor and 705 Ω cathode/balance resistor as explicit `WDFResistor` elements. The ideal `WDFVoltageSource` objects retain separate wave-reference impedances. A source-level regression was added for the physical resistor values. This does **not** close the topology audit: polarity, current orientation, physical plate/cathode node reconstruction, quiescent operating point, transformer winding orientation, and push-pull coupling still require analytical and numerical validation. Do not integrate the candidate into the active processor yet.

The candidate GE triode model, nonlinear WDF tube-port solver, current-source timing-network method and DAFx sidechain equations have been added to the development branch. The WDF source boundary and tube connection have been reformulated as a same-sample affine scattering problem and the current Windows x64 CI passes (CTest 4/4; Steinberg validator 537/537). This verifies the implemented tests and package, not the physical circuit topology. None of these candidates is connected to the active plugin signal path. The oversampling sweep currently selects no factor below 16x at the provisional -70 dB relative-residual target. No Windows build is authorized as a release build until the pre-compile gate in `docs/20_PRECOMPILE_COMPLETION_GATE.md` is closed.
