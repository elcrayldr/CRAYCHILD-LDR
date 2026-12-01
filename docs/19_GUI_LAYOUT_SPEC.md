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
4. LEFT CHANNEL INPUT GAIN: 0–20, 1 dB per step.
5. LEFT-LAT THRESHOLD: 0–10, continuously variable.
6. LEFT-LAT TIME CONSTANT: positions 1–6.
7. RIGHT-VERT METERING: BAL / ZERO / BAL.
8. RIGHT CHANNEL INPUT GAIN: 0–20, 1 dB per step.
9. RIGHT-VERT THRESHOLD: 0–10, continuously variable.
10. RIGHT-VERT TIME CONSTANT: positions 1–6.
11. MODE SELECTOR: LEFT-RIGHT / LAT-VERT.
12. Small BALANCE screwdriver trimmer beneath each metering selector.
13. Small ZERO screwdriver trimmer beneath each metering selector.

Beneath-panel/service controls:
- DC THRESHOLD screwdriver adjustment per channel.
- B+ adjustment is service-only and must not be exposed as an ordinary user parameter.

The BALANCE and ZERO screwdriver trims are on the front panel and must be represented as small trim controls, not full-size user knobs.

## Functional requirements

- Every visible control must attach to its real APVTS parameter and change its intended DSP behavior.
- Meter selector positions must update the meter source: bank A plate current, differential ZERO, bank B plate current.
- Meter readings must come from the two modeled 6386 plate-current banks. Do not label the scale as calibrated VU or dB gain reduction until the shunt/movement transfer has been measured.
- The front-panel BALANCE and ZERO trims must change the modeled bank-current balance and meter null; they are small screwdriver controls, not full-size rotary knobs.
- Time constant switch positions must retain the documented six-position semantics, including automatic recovery for 5 and 6.
- Power-off bypass must be click-free in the final implementation; current immediate bypass is provisional.
- LEFT-RIGHT and LAT-VERT mode switching must preserve stereo identity and level.

## Layout and visual treatment

- Main plugin panel target aspect ratio approximately 1.90:1, matching the reported 16 x 8.375 inch control plate.
- Two large analog meters stacked vertically on the left.
- Two horizontal control rows: LEFT-LAT above, RIGHT-VERT below.
- Mode selector at the right side, power switch at the left.
- Reproduce the original dark control panel, restrained metal chassis, original rotary-control hierarchy and all-caps legends. Replace only the FAIRCHILD brand mark with CRAY LDR branding.
- Do not use a generic modern compressor layout, spectrum display, extra EQ, mix, sidechain or oversampling controls.
- Build the GUI with vector-drawn controls and hardware-style shading; use no low-resolution third-party panel image as a background.
- Make the editor resizable while preserving panel proportions; all controls must remain legible at the minimum size.

## Current implementation status

- APVTS contains the main control parameters.
- BAL/ZERO/BAL selector logic is now implemented in the DSP meter model.
- The GenericAudioProcessorEditor placeholder has been replaced with a custom vector-drawn hardware panel: two analog meter displays, two control rows, rotary dials, BAL/ZERO/BAL selectors, mode selector and power switch.
- Windows x64 VST3 build and all three standalone test targets passed in run 46638142530, including this GUI revision. The artifact from that run predates subsequent unbuilt source changes; see docs/12_TEST_RESULTS.md.
- The editor uses a fixed 1200x640 design coordinate system and uniform scale/centering on resize. It has not yet been visually inspected in FL Studio or compared pixel-for-pixel against the manual photograph.
- The meter movement and VU scale are not yet calibrated.
- Mode processing now has independent LR and LAT-VERT limiter histories and a 10 ms crossfade; this source change is newer than the successful build and remains unvalidated until the next build.
- The host tail declaration is 25 seconds, matching the longest documented automatic release mode; this source change is also newer than the successful build.
- Factory startup AC threshold is now set fully clockwise (10/10), following the manual's factory setup note. This source change is newer than the successful build.
