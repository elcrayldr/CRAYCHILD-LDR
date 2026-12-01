# 08 STEREO MATRIX (partial, NOT traced)
## Documented
- Manual p.2: inputs go through a matrixing network into vertical and lateral, limited independently, then recombined by a second matrix. Upper channel = lateral, lower = vertical (p.10).
- Schematic legend: S301 MATRIXING, POS 1 LEFT & RIGHT, POS 2 LATERAL & VERTICAL. Note 7: all switches shown CCW except S301.
- S301 has ten SPDT decks in two banks: A-E (input side, near J301 terminals 1-17) and F, G, W(?), J, K (output side). The deck lettered "W" is probably H or another letter: UNK.
- R111 (33 ohm, 1W) and R211 (33 ohm, 1W) sit in the matrix-area wiring.
- Separation spec: 60 dB L-R, 40 dB V-L.
## Observed but unresolved
- The matrix appears to be done by switching the half-windings of T101/T201 (windings 1-2 and 3-4, each with a 180 ohm 1% shunt) rather than a separate M/S network. INFERRED only; deck wiring not traced.
- Gain, polarity and phase of both matrices: UNK until wiring is traced.
## Method note
Automatic net extraction from the scan is unreliable (crossings without dots). Needs manual deck-by-deck tracing at full resolution, cross-checked against T101/T201 pins.

## Automated tracing attempt (result: NOT reliable)
A direction-aware wire tracer (tools_exploratory/trace*.py) was run on the 300 dpi render: horizontal/vertical segment extraction, junction-dot detection, crossing rejection. Terminal/contact circle detection returned noisy results (contacts of S301 decks not isolated; many false circles), so no deck net list was produced. Do not use its output. S301 stays UNKNOWN until traced by hand with annotated overlays.
Secondary sources: a GroupDIY builder reports that the 670 documents he had did not include the matrixing circuitry; this scan does draw the S301 decks, so the switching is present but its electrical function is still unconfirmed.

## Period-logic model used for now (INFERRED, implemented)
Stereo disk practice of 1959: lateral = L+R (in phase), vertical = L-R (out of phase). Documented requirements: upper channel = lateral, lower = vertical; recombined to L/R; unity gain unlimited. Implemented as an exact inverse pair (Source/dsp/StereoMatrix.h). Tests: reconstruction error < 1e-12, in-phase input is purely lateral, out-of-phase purely vertical.
Implemented effective separation: after recombination, a symmetric leakage coefficient of 0.001 reproduces the specified 60 dB L-R separation, and 0.01 reproduces the specified 40 dB V-L separation. Regression tests verify the resulting ratios. This is an effective output model of the published separation figures, NOT a reconstruction of the physical S301 contact/resistor/winding topology. Real scaling, winding polarities and whether the matrix is wound into T101/T201 or T102/T202 remain UNKNOWN until S301 is traced.
