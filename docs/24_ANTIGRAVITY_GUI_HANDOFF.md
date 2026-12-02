# Antigravity handoff — GUI-only redesign

## Objective

Redesign the CRAY LDR Fairchild 670 plugin interface using the visual reference image supplied by the user. This is a GUI task only. The DSP and audio behaviour are frozen for this pass.

Repository: https://github.com/elcrayldr/CRAYCHILD-LDR  
Branch: `dev/precompile-finalization-dsp`  
Framework: JUCE 8.0.6, C++17, Windows x64 VST3  
DAWs for later host verification: FL Studio 26.1.7 and Cubase 13.

## Non-negotiable boundary

Do not modify, refactor, rename or replace:
- `Source/PluginProcessor.cpp` or `Source/PluginProcessor.h`
- Any file under `Source/dsp/`
- `Source/Fairchild670Data.h`
- APVTS parameter IDs, parameter ranges, parameter defaults or choice ordering
- Audio processing, stereo matrix, gain law, timing network, metering calculations or state serialization
- DSP tests or their acceptance criteria

Allowed:
- `Source/PluginEditor.cpp`
- `Source/PluginEditor.h`
- New GUI-only files under `Source/gui/`
- GUI image/vector/font assets and the minimal CMake resource registration required for those assets

If a visual requirement appears to require a DSP or parameter change, do not implement it. Report the conflict and preserve the existing behaviour.

## Existing APVTS parameters — preserve exactly

| Parameter ID | Current purpose |
|---|---|
| `inGainL`, `inGainR` | Input gain controls, 21 integer positions |
| `acThrL`, `acThrR` | AC threshold controls, 0–10 |
| `timeCL`, `timeCR` | Six-position time-constant selectors |
| `meterL`, `meterR` | BAL A / ZERO / BAL B meter selectors |
| `balanceL`, `balanceR` | Internal balance trims, 0–1 |
| `zeroL`, `zeroR` | ZERO trims, 0–1 |
| `mode` | LEFT-RIGHT / LAT-VERT matrix mode |
| `power` | Processing power switch |

All existing attachments and timer-driven meter updates must remain connected. Do not create duplicate parameters to drive decorative controls.

## GUI requirements

1. Use the user's supplied reference image as the visual source of truth. Do not invent a different product layout.
2. Preserve every existing control and its parameter attachment.
3. Preserve the two-channel organisation and the meter/selector/trim relationships.
4. Maintain a deliberate aspect ratio and implement responsive resizing without stretching the artwork or overlapping controls.
5. Keep hit areas practical; decorative screws, labels and lamps must not intercept control interaction.
6. Maintain readable labels and contrast at 100%, 125%, 150% and 200% Windows scaling.
7. Do not add fake digital readouts, decorative controls that imply unsupported functionality, or new DSP features.
8. Keep the editor independent from the audio processor. GUI helper classes are acceptable; DSP helper classes are not.

## Build and validation

After the GUI changes:
- Configure: `cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release`
- Build: `cmake --build build --config Release --parallel`
- Test: `ctest --test-dir build -C Release --output-on-failure`
- Confirm the VST3 bundle is generated.
- Run the Steinberg VST3 Validator.
- Inspect screenshots at minimum, default and maximum editor sizes.
- Do not claim FL Studio or Cubase validation unless the plugin has actually been loaded in those hosts.

## Required delivery

Return the complete changed source tree, list every modified file, explain any CMake resource change, and provide the Windows x64 VST3 build artifact. Explicitly confirm that no DSP, processor, parameter-ID or audio-processing files were modified.
