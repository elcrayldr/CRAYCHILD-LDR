# 20 — Audio-path fidelity status and implementation boundary

## Purpose

This document separates implemented DSP behavior from claims of hardware fidelity. A feature must not be described as accurate to the December 1959 Fairchild 670 merely because it compiles or produces an audible effect.

## 1. 6386 audio path

### Default path

- The default legacy LimiterChannel path retains the earlier static gain-reduction lookup built from Tube6386, a Koren-style fit to Tung-Sol reissue typical data at a stated plate voltage with a smoothness prior.
- This path is retained as the conservative compatibility mode. It does not generate tube-stage harmonic distortion.

### Opt-in experimental path

- tubePathEnabled=1 in the external calibration file selects TubeLimiterPath.
- This path uses Tube6386Published, based on Raffensperger DAFx-12 Eq. (1)/Table 1. That paper reports fitting GE ET-T1113 curves. The project has checked two typical points but has not yet independently digitised and cross-validated the full GE curves.
- PushPullAudioStage solves instantaneous plate current for two four-section 6386 banks with opposite-phase grid drive, cathode operating resistances, plate shunts and a provisional 20 kΩ plate-to-plate load. The current solver uses a precomputed 601×501 bilinear table (1 V plate / 0.25 V grid spacing), warmed outside the audio thread, and a five-iteration Newton solve.
- BALANCE changes the two bank operating resistances in opposite directions and therefore produces modeled instantaneous asymmetry and H2 in this experimental path. A 5 ms smoothing ramp avoids abrupt parameter steps; a 5 Hz DC blocker removes the resulting static output offset.
- The sidechain feedback detector and TimingNetwork are connected to the experimental output. This remains a simplified sidechain; the complete V105–V108 amplifier/rectifier circuit is not yet reproduced.
- The experimental path uses 8× JUCE FIR oversampling around the complete stereo processing path and reports integer latency to the host. The default legacy path remains at native sample rate with zero added latency.
- The current provisional calibration is:
  - Grid drive: 38.7298 V/FS per bank. This assumes T101 UTC A-26 reversed from 600 Ω to 30 kΩ CT, a 7 dB default input pad, and one half of the CT winding per bank.
  - Output scale: 30.3778 digital peak/A, fitted and absorbing unknown T102 ratio/loss.
  - Sidechain fit: k=61.7957, Vdc=79.5012 V.
  - Plate load: zpp=20 kΩ, provisional from the Triad HS-52 20 kΩ CT primary.
- The static-equilibrium fit to 12 curve-3 points is approximately 0.20 dB RMS after normalising output to unity at -5 dBm. This is a calibration fit to digitised-by-eye points, not independent validation or proof of original-unit accuracy.

### Remaining limitations

- No dynamically coupled T101/T102 transformer network is connected to the active tube path. The scalar output conversion absorbs unknown transformer gain/loss.
- The inter-bank cathode-bypass dynamics, detailed grid-current law, overload memory, and full control-amplifier/rectifier behavior are not yet modeled.
- The 20 kΩ T102 load and 7.071:1 T101 ratio remain provisional until the exact Fairchild pin/tap connections and production revisions are confirmed.
- The experimental nonlinear solver has not been profiled for real-time CPU headroom in FL Studio or Cubase.
- No original-unit THD, frequency-response, overload-recovery or level-matched A/B validation has been completed.

Decision: keep the legacy path as the default. Do not promote the experimental path to default until its tube curves, transformer loading, sidechain dynamics and measured distortion are validated.

## 2. Transformer path

The Fairchild manual identifies transformer locations but does not publish complete winding data. Secondary original-unit reports and manufacturer catalogues now constrain the four types:

- T101/T201: UTC A-26 used backwards; the 1949 catalogue gives a 30 kΩ CT winding and 50–600 Ω line taps. The provisional 600 Ω reverse-input ratio is 7.071:1.
- T102/T202: Triad HS-52; the current manufacturer datasheet gives a 20 kΩ CT / 600 Ω option, 5.6:1 overall ratio, 360 H minimum magnetising inductance and winding-section DCR.
- T103/T203: UTC Y-6431; an original-unit owner reports approximately 1:9.7 at 1 kHz and about 10 H.
- T104/T204: Chicago PSO-150; the 1958 Chicago catalogue gives a 10 kΩ CT / 600 Ω interface and 50 Hz–10 kHz response; a separate Stancor catalogue lists 3.94:1.

TransformerModel is a separate linear two-winding state-space component with winding resistance, leakage inductance, magnetising inductance, core-loss resistance, inter-winding capacitance and reflected load. TransformerProfiles.h contains separate UTC A-26, Triad HS-52, UTC Y-6431, Chicago PSO-150 and DAFx-12 reference profiles. These profiles are not connected to the active signal path. Missing pin/tap topology, production-revision differences and unreported parasitics remain caller-supplied or unresolved.

A first numerical attempt to fit the current four-state model to the HS-52 datasheet's 20 Hz/1 kHz/20 kHz magnitude and phase points did not reproduce all points simultaneously. The assumed source/DCR pin mapping or simplified topology is insufficient; no fitted parasitics were promoted to code. The DAFx paper's 35.7 H generic signal-transformer model also differs by about 10:1 from Triad's 360 H minimum for HS-52; the winding convention or simplification behind that difference is unresolved.

Decision: no guessed transformer saturation, hysteresis, LF roll-off, HF resonance or phase shift is inserted into the active path. Keep transformer profiles non-default until the winding connections and missing parameters are reconciled.

## 3. BALANCE trim and differential stage

- The APVTS BALANCE trims are passed to both LEFT-RIGHT and LATERAL-VERTICAL limiter paths, clamped to ±50 ohm-equivalent and smoothed over 5 ms.
- The legacy path uses precomputed static gain tables at -50, 0 and +50 ohm-equivalent trim. Its two trim directions are mirror-symmetric in gain magnitude; it does not generate tube-stage H2.
- In the opt-in TubeLimiterPath, the two 6386 bank currents are solved independently for every sample with opposite grid drive and opposite cathode-resistance trim. The model cancels even-order content at centre and generates measurable H2 when deliberately unbalanced.
- The integrated DSP test checks balanced H2 cancellation, H2 generation at +50 ohm-equivalent trim and click-free 5 ms automation. These are model tests, not measurements of an original Fairchild unit.
- The absolute mapping between screwdriver travel and resistance remains inferred from the 100 Ω balance element and centre setting.

## 4. Validation status

A push-triggered Windows workflow run on commit 17544972 compiled the VST3 and all test targets. In that run:
- stage, limiter, transformer and oversampling passed.
- dsp failed only because a test still expected the obsolete default tubeGridDrive=2.72; the current default is 38.7298 and that assertion has since been corrected.
- The VST3 artifact was generated, but this was not a validation of the current HEAD. The current HEAD has not been rebuilt after the assertion correction and subsequent warning cleanup.

Further validation required:
- Digitise GE ET-T1113 pages 4–5 and compare both tube-model candidates against the full plate and transfer curves.
- Run the JUCE-free DSP CMake configuration and CTest.
- Rebuild current HEAD with Windows MSVC/JUCE 8.0.6 and obtain a clean full CTest pass.
- Profile the 8× tube path for CPU headroom and measure alias rejection/latency; the oversampling test passed in the earlier Windows run, but current-HEAD confirmation is pending.
- Trace the original Fairchild pin/tap connections for T101–T104 and reconcile manufacturer winding data with the schematic.
- Position-4 attack discrepancy is resolved: the original time-constant card specifies 0.8 ms, matching the model's 0.818 ms; the searchable PDF text was an OCR error. Re-run the all-six-position attack fit on current HEAD.
- Add transformer loading and cathode-bypass dynamics to the tube path, then validate release behavior against the manual and a trusted circuit reference.
- Measure THD, frequency response, intermodulation and overload recovery across input level, frequency and BALANCE settings.
- Load and audition the current build in FL Studio 26 and Cubase 13. No DAW validation is claimed.

GitHub Actions are temporarily manual-dispatch only during implementation to prevent every incremental commit from triggering another build.
