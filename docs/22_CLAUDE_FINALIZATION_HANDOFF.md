> ARCHIVED ENGINEERING HANDOFF. This document was written for a previous workflow and is retained as historical context. The current GUI-only handoff for Antigravity is `docs/24_ANTIGRAVITY_GUI_HANDOFF.md`; the approved approximate DSP scope is `docs/25_RELEASE_APPROXIMATION_PROFILE.md`.

# Archived Claude engineering handoff — finish CRAYCHILD LDR Fairchild 670

## Objective
Finish the plugin as a release-quality, faithful Fairchild 670 limiter for Windows VST3, JUCE 8.0.6, C++17, FL Studio 26 and Cubase 13. Do not treat this branch as release-ready. Work on this branch only and preserve all unrelated working features.

## Current branch and state
- Repository: https://github.com/elcrayldr/CRAYCHILD-LDR
- Branch: `dev/precompile-finalization-dsp`
- The latest ZIP is a snapshot of this branch.
- Candidate WDF signal-stage files and documentation exist, but the WDF stage is not validated and must not be integrated blindly.
- Existing legacy audio path still uses a simplified limiter/gain-law model; it is not a complete tube/transformer signal path.
- No build or DAW validation has been performed after the latest WDF candidate changes.

## Blocking engineering issue — fix first
The original candidate used `WDFVoltageSource.R` as though it were the physical plate/cathode resistor (33 Ω / 705 Ω). A source-level correction now adds explicit `WDFResistor` elements for those values and a regression checks their presence (latest relevant commit: `028ca5d`). This is only a partial correction, not a validated topology. The cathode node is reconstructed from the physical resistor voltage plus the ideal bias-source voltage, but polarity/current orientation has not yet been verified. In addition, `WDFVoltageSource.reflected()` returns a cached wave while `reflected(incident)` performs the instantaneous ideal-source relation; generic tree adaptors call the cached form. Audit this source-scattering convention and startup/DC operating point before trusting the stage. Rebuild/verify the circuit topology from the schematic and documented WDF conventions:
1. Represent every physical resistor as a resistor element in the circuit tree.
2. Keep WDF port reference resistance separate from physical component values.
3. Derive and verify plate and cathode node voltages/currents from the actual branches.
4. Verify transformer orientation, polarity, and push/pull phase.
5. Verify the unit-delay coupling and power conservation; document any approximation.
6. Establish the DC operating point before feeding audio; do not allow arbitrary startup transients to masquerade as audio.
7. Add small analytical test circuits for each WDF element/tree before full circuit tests.

## Model profiles
- `DafxSignalStageConfig::dafxReference()`: retain multiplier 2 for reproducing the DAFx-12 published model.
- `originalIronHypothesis()`: currently uses multiplier 4 per push/pull half based on schematic tube designations. Verify the exact pin-level topology against the original schematic before claiming definitive original-unit topology.
- Transformer parasitics in `DafxNonIdealTransformer.h` are DAFx simulation values, not measured original Fairchild transformer specs. Keep them clearly labeled as reference/estimated. Do not claim original iron fidelity or invent winding data.
- Keep the original transformer hypotheses documented in `docs/18_TRANSFORMER_RESEARCH.md`.

## Required implementation order
1. Inspect the entire branch, git history, CMake, CI workflows, processor, GUI, APVTS/state, presets, tests and docs. Make a concise baseline inventory.
2. Correct WDF component/tree topology and port orientation. Add unit tests for series/parallel adaptors, sources, resistors, capacitors, inductors, transformer ratio/polarity, and energy/power conservation.
3. Validate tube equation and analytic derivatives against finite differences throughout the valid GE 6386 operating region; test boundaries and nonfinite inputs.
4. Build a physically consistent DC bias and push/pull signal stage; test no-signal operating point, output polarity, frequency response, gain, THD/H2 and stability.
5. Implement BALANCE as actual bank-current/bias asymmetry and ZERO as actual null/bias trim. Confirm both affect audio and meter in the correct direction/range, with smoothing and no zippering.
6. Integrate the nonlinear signal amplifier and sidechain with the existing compressor architecture. Avoid double compression: detector gain reduction must control the tube/grid path appropriately, not also multiply an unrelated gain envelope unless circuit evidence supports it.
7. Implement all six attack/release positions and threshold/sidechain behavior against the manual and DAFx references. Keep documented measurement conventions.
8. Add suitable oversampling (DAFx uses 8x as a reference); measure aliasing and CPU before fixing the final factor. Ensure no allocations/locks in audio callback.
9. Preserve stereo/link modes, parameter automation, preset/state restore, meters, UI controls and host compatibility.
10. Add comprehensive regression tests and register all tests in CMake/CTest and CI.
11. Review thread safety, denormals, clipping, finite guards, reset/prepare behavior, sample-rate changes, channel layouts and parameter smoothing.
12. Update documentation with evidence and explicit uncertainty. Do not check off any gate based on intent alone.
13. Only when all source and tests are ready, run Windows x64 build, CTest, VST3 validation and artifact packaging. Report exact run IDs/results. Do not claim FL Studio/Cubase validation unless actually tested in those hosts.

## Required acceptance tests
- CMake configure/build Windows x64 succeeds without warnings treated as errors or unresolved symbols.
- CTest all pass.
- VST3 loads, editor opens, resize works; no generic editor regression.
- FL Studio 26 and Cubase 13: plugin scan/load, audio pass-through, stereo, automation, preset/state restore, sample-rate change, no crashes.
- Audio: stable silence/no DC runaway; nonzero clean signal; correct polarity; no NaN/Inf; measured frequency response, gain, noise, THD, H2 and aliasing documented.
- BALANCE and ZERO demonstrably change correct circuit quantities and audible behavior; center/null is repeatable.
- Six timing positions measured using documented criteria; manual curves and attack/release data compared.
- No audio-thread allocation, mutex or file I/O.
- GUI controls all connected to actual parameters and meters; no decorative/inert controls.

## Rules
- Do not overwrite or force-push `main`.
- Do not delete the legacy path until the new path passes full regression.
- Do not label inferred values as factory/original measurements.
- Do not say “done”, “error-free” or “validated” without evidence.
- Keep changes incremental and explain the technical reason in commit messages.
- If a physical parameter cannot be recovered, state the uncertainty and expose it as an explicit model assumption rather than pretending certainty.
- User wants the complete implementation finished before they perform the DAW test; do not ask them to compile midway.

## Useful files
- `Source/dsp/DafxSignalStage.h` — candidate signal stage, currently blocked by topology issue.
- `Source/dsp/DafxNonIdealTransformer.h` — DAFx nonideal transformer network.
- `Source/dsp/DafxTubePort.h`, `Source/dsp/Tube6386GE.h` — nonlinear tube solver/law.
- `Source/dsp/DafxSidechain.h` — sidechain candidate.
- `Source/dsp/DafxBiasNetwork.h` — ZERO/BALANCE mapping.
- `Tests/test_dafx_signal.cpp` — candidate tests, not yet compiled.
- `docs/20_PRECOMPILE_COMPLETION_GATE.md` — precompile gate.
- `docs/21_DAFX_MODEL_MAPPING.md` — model mapping and current caveats.
- `docs/18_TRANSFORMER_RESEARCH.md` — transformer research/confidence.
