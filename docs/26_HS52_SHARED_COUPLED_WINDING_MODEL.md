# HS-52 shared coupled-winding model — engineering status

## Implemented
`Hs52CoupledWindingModel` is a shared-core three-winding linear model: push primary half, pull primary half and common secondary. It solves all winding currents together with a fixed-size 3x3 trapezoidal state-space companion. The mutual-inductance matrix is formed from one common magnetizing inductance and a signed turns vector; it is not two independent transformer cores.

Grounded Triad HS-52 datasheet values: full-primary magnetizing inductance minimum 360 H under the specified 1 V / 60 Hz terminal condition; primary section DCR 410 and 615 ohm; 600-ohm secondary series DCR 20.92 ohm; overall turns ratio 5.6:1.

## Explicit limitations
The datasheet does not publish leakage inductances. The model requires positive leakage values supplied by the caller. Unit tests use 1 microhenry solely as a numerical fixture, not as an HS-52 measurement or production recommendation.

No core saturation, hysteresis, frequency-dependent core loss, interwinding capacitance, or verified original Fairchild terminal wiring/dots are included. The model is not connected to the active tube-stage path. Do not switch production DSP to this model until terminal polarity is traced and a simultaneous coupled circuit solve is integrated and checked against measured transfer, phase, distortion and level data.

## Integration gate
1. Trace original T102/T202 terminal numbers and dots from the exact Fairchild schematic revision.
2. Measure leakage inductance and winding capacitance, or establish uncertainty bounds and run sensitivity analysis.
3. Couple both 6386 plate branches and the common secondary load in one simultaneous solve; do not retain isolated output cores.
4. Verify power balance, 20 Hz / 1 kHz / 20 kHz transfer, phase, push-pull cancellation, THD versus level, transient response and stability.
5. Enable only after these tests pass.
