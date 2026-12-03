# HS-52 three-port WDF connection

## Implemented

`Hs52CoupledWindingModel` now exposes a read-only affine scattering law `b = S a + offset`. `WDFThreePortConnection` connects the transformer simultaneously to three affine WDF one-ports using:

`(I - Gamma*S) a = Gamma*offset + c`

The algebraic interconnection is solved before the transformer state is advanced exactly once per sample. This avoids advancing the shared magnetic state separately for the push, pull and secondary ports.

The regression test connects a nonlinear one-port to the push half, a termination to the pull half and one 600-ohm load to the common secondary. It checks same-sample wave closure and equivalence to the transformer terminal-voltage state-space update. `WDFThreePortNonlinearConnection` also supplies a damped Newton solve for nonlinear one-ports whose reflection functions and derivatives are pure during trial iterations. The transformer and all three loads are committed once after convergence.

`DafxTubeWdfPort` now wraps the GE 6386 plate-current law as a pure one-port reflection function and exposes its analytic reflection derivative. Its dedicated regression test checks convergence, finite output, non-zero four-section bank current and derivative agreement with a central finite difference.

## Not yet integrated into the 6386 signal stage

The two existing `DafxTubeHalfStage` instances still own independent one-port output transformer cores. The new connection and GE 6386 one-port adapter are tested building blocks, not yet the complete push-pull amplifier. The tube branches still need their plate-supply, cathode/bias and grid-drive networks refactored as simultaneous nonlinear WDF ports and solved together with the shared transformer and secondary load. The GE 6386 adapter models plate conduction only; it is not by itself a complete tube branch.

The 1 µH leakage values used in tests are synthetic numerical fixtures only. Triad's HS-52 datasheet does not publish leakage inductance. No saturation, hysteresis, frequency-dependent core loss or winding capacitance is inferred from those fixtures.

## Integration gate

1. Trace actual HS-52 primary/secondary terminal dots and the Fairchild schematic wiring.
2. Refactor each tube/cathode/plate-supply branch to expose a same-sample affine or Newton-linearized port.
3. Solve both nonlinear 6386 branches and the shared transformer simultaneously; commit all reactive states once only after convergence.
4. Validate gain, response, phase and CMRR against Triad data at the specified 20 kΩ source and 600 Ω load, then validate the Fairchild operating point and gain-reduction curves.
5. Keep the existing production path unchanged until the coupled stage passes these tests.
