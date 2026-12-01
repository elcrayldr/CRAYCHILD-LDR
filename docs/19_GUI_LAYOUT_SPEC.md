# 19 — GUI reconstruction specification

## Primary reference

Use the original Fairchild manual front photograph and recall-sheet layout as the primary control-position reference:
- Fairchild 670 manual: https://fairchildusa.com/wp-content/uploads/2023/12/Fairchild-Model-670-Manual.pdf
- Front/back photograph appears in the manual's "OUTSTANDING FEATURES" section.
- The recall sheet later in the same manual gives the exact scale markings and selector legends.

Secondary geometry reports:
- Standard 19-inch rack, 14-inch panel space (8U), 11-inch depth behind panel, approximately 65 lb (manual).
- Owner/build reports describe the main control plate as approximately 16 x 8.375 inches and a lower access plate. Other forum measurements give approximate plate dimensions 17 x 9 inches and 17 x 4.75 inches. These are secondary estimates, not factory drawings.

## Control inventory — do not add non-original front-panel controls

Main panel:
1. ON/OFF power switch.
2. Two vertically stacked analog meters at left.
3. LEFT-LAT METERING: BAL / ZERO / BAL.
4. LEFT CHANNEL INPUT GAIN: 0–20, 1 dB per step, with printed scale marks every 2 dB.
5. LEFT-LAT THRESHOLD: 0–10, continuously variable, with scale marks every 1 unit.
6. LEFT-LAT TIME CONSTANT: positions 1–6.
7. RIGHT-VERT METERING: BAL / ZERO / BAL.
8. RIGHT CHANNEL INPUT GAIN: 0–20, 1 dB per step, with printed scale marks every 2 dB.
9. RIGHT-VERT THRESHOLD: 0–10, continuously variable, with scale marks every 1 unit.
10. RIGHT-VERT TIME CONSTANT: positions 1–6.
11. AGC MODE SELECTOR: LEFT RIGHT / LAT VERT.
12. Small ZERO screwdriver trimmer to the left beneath each metering selector.
13. Small BALANCE screwdriver trimmer to the right beneath each metering selector.

Beneath-panel/service controls:
- DC THRESHOLD screwdriver adjustment per channel.
- B+ adjustment is service-only and must not be exposed as an ordinary user parameter.

The BALANCE and ZERO screwdriver trims are on the front panel and must be represented as small trim controls, not full-size user knobs.

## Functional requirements

- Every visible control must attach to its real APVTS parameter and change its intended DSP behavior.
- Meter selector positions must update the meter source: bank A plate current, differential ZERO, bank B plate current.
- Meter readings must come from the two modeled 6386 plate-current banks. Do not label the scale as calibrated VU or dB gain reduction until the shunt/movement transfer has been measured.
- The front-panel BALANCE and ZERO trims must change their calibration functions; they are small screwdriver controls, not full-size rotary knobs. BALANCE is a 0–1 position mapped to the 100 ohm trimmer pair. ZERO is a 0–1 position mapped to the 2.5 kohm pot between -18.8 V and ground, with nominal position 7.2/18.8 (-7.2 V). The current ZERO implementation shifts the legacy gain law and meter null; the full WDF stage must apply the actual grid bias. BALANCE still affects the meter-bank model only until push/pull imbalance is modeled.
- Time constant switch positions must retain the documented six-position semantics, including automatic recovery for 5 and 6.
- POWER-off now crossfades to dry bypass over 10 ms; this is implemented in source but still requires audio validation for clicks and state transitions.
- LEFT-RIGHT and LAT-VERT mode switching must preserve stereo identity and level.

## Layout and visual treatment

- Main plugin panel target aspect ratio approximately 1.90:1, matching the reported 16 x 8.375 inch control plate.
- Two large analog meters stacked vertically on the left.
- Two horizontal control rows: LEFT-LAT above, RIGHT-VERT below.
- Mode selector at the right side, power switch at the left.
- Reproduce the original dark control panel, restrained metal chassis, original rotary-control hierarchy and all-caps legends. Replace only the FAIRCHILD wordmark at the lower centre of the panel with the CRAY LDR wordmark; retain the MODEL 670 identification and control legends.
- Do not use a generic modern compressor layout, spectrum display, extra EQ, mix, sidechain or oversampling controls.
- Build the GUI with vector-drawn controls and hardware-style shading; use no low-resolution third-party panel image as a background.
- Make the editor resizable while preserving panel proportions; all controls must remain legible at the minimum size.

## Current implementation status

- APVTS contains the main control parameters.
- BAL/ZERO/BAL selector logic is now implemented in the DSP meter model.
- The GenericAudioProcessorEditor placeholder has been replaced with a custom vector-drawn hardware panel: two cream-face analog meter displays in dark housings, black Bakelite-style rotary controls with engraved numeric scales for input gain / threshold / time constant, three-position BAL / ZERO / BAL rotary metering selectors, small ZERO-left / BAL-right screwdriver trims, a two-position AGC lever, and a mechanical ON toggle with pilot lamp and a 5 A fuse holder.
- The control layout follows the original panel hierarchy: meters at left, metering selectors and their small trims, then input gain / threshold / time constant, with the mode selector at right.
- Resizing now preserves the 1200:640 design aspect ratio and letterboxes rather than stretching the panel.
- The meter face deliberately has no invented dB/VU numerals; the absolute movement and scale are not calibrated. The ZERO screwdriver trim is on the left and BALANCE is on the right, matching the front-panel photograph.
- Digital readouts were removed: the panel is analog-only, with control values shown by the engraved scales and physical pointers. The source-level layout has been compared with the manual recall sheet, but an actual JUCE render/screenshot review and Windows build are still pending. The CRAY LDR wordmark has been moved to the original lower-panel branding position.
- The meter movement and VU scale are not yet calibrated.
