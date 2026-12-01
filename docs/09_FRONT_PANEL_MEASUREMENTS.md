# 09 FRONT PANEL REFERENCE AND MEASUREMENTS

## Corrected source finding

The December 1959 instruction-manual scan hosted at The History of Recording contains a front-panel photograph on PDF page 3 of the hosted scan (the printed-page label is not reliably associated with the flattened text extraction), together with an interior chassis photograph. The earlier note claiming that the manual contains no front-panel photograph was incorrect and is superseded by this document.

Reference:
- December 1959 Fairchild 670 instruction manual and schematic: https://thehistoryofrecording.com/Manuals/Fairchild/Fairchild_670_stereo_limiting_amplifier_instructions_Schematics.pdf
- The front-panel photo is on the page headed "OUTSTANDING FEATURES" and shows the original black faceplate, two vertically stacked meters, rotary controls and FAIRCHILD / MODEL 670 branding.

## Control layout visible in the manual photograph

- Power ON switch at the far left.
- Two analog meters, vertically stacked on the left.
- Upper channel controls: LATERAL METERING (BAL / ZERO / BAL), CHANNEL A INPUT GAIN, LATERAL THRESHOLD, LATERAL TIME CONSTANT.
- Lower channel controls: VERTICAL METERING (BAL / ZERO / BAL), CHANNEL B INPUT GAIN, VERTICAL THRESHOLD, VERTICAL TIME CONSTANT.
- Mode selector at the right: CHANNEL A-B / VERTICAL.
- FAIRCHILD and MODEL 670 branding along the lower faceplate.

The exact meter selector positions are also listed in the schematic notes: S101/S201 positions 1 BALANCE, 2 ZERO, 3 BALANCE. The manual says each three-position metering switch permits measurement of plate current of each set of control tubes (printed page 7). The BALANCE and ZERO adjustments are described on printed page 11; R105/R205 are BALANCE and R142/R242 are ZERO. The schematic symbol legend identifies screwdriver adjustments on the front panel separately from adjustments beneath the front panel; the front-panel photograph shows the small BAL and ZERO trimmers below each selector. DC THRESHOLD remains the screwdriver adjustment beneath the panel.

## Geometry and limitations

Documented mechanical geometry: standard 19-inch rack, 14-inch panel space (8 rack units), 11-inch depth behind panel, approximately 65 lb. A 2014 owner/build discussion reports the main front control plate at about 16 x 8.375 inches and a lower access plate; an earlier panel-measurement post gives approximate plates of 17 x 9 inches and 17 x 4.75 inches. Treat these forum dimensions as secondary/approximate, not factory drawings. The 14-inch rack height is consistent with 8U (8 x 1.75 inches).

The manual photograph is the primary visual reference, but it is a printed/raster image rather than a dimensioned front-panel drawing. No pixel-to-inch calibration or individual control-center measurements have yet been completed. Do not invent exact knob coordinates, diameters, fonts or panel cutout dimensions from this photograph alone. The lower access plate and internal screwdriver adjustments (DC threshold, balance and zero) must be represented separately from the six main audio controls if the complete two-plate hardware front is reproduced.

A modern reproduction photo (IMG_7713, front + rear) remains a secondary layout cross-check only. It must not replace the original manual photograph where they differ.

## GUI implementation requirements

- Reconstruct the original control grouping and hierarchy from the manual photograph.
- Preserve the original control names and the A/B versus Lateral/Vertical semantics.
- Metering switches must eventually implement BALANCE / ZERO / BALANCE behavior; they are not merely decorative three-position controls.
- Meter selector behavior is now modeled as BAL (bank A plate current), ZERO (A-B differential null) and BAL (bank B plate current), with per-channel internal balance and zero trims. The absolute meter movement transfer and VU scale remain uncalibrated.
- Keep unverified dimensions and typography adjustable in a calibration/layout file until measured against a high-resolution original panel image.
