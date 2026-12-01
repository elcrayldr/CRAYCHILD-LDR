# 15 DECISION LOG
| # | Decision | Basis | Confidence |
|---|---|---|---|
| D1 | Gain stage = push-pull, 4 paralleled 6386 sections per side, CV on T101 secondary centre tap, cathodes 680+50 ohm, B+ via 30 ohm sense resistors at T102 centre taps | schematic crops f1/c1, symbol labels, manual (meter measures plate current) | medium (right channel not cross-checked) |
| D2 | Limiter is feedback type (sidechain from T102 output) | sidechain fed from T102 secondary via pads | medium |
| D3 | 6386 modeled as sum of 9 Koren sections, fitted to reissue datasheet + smoothness prior | only data available | LOW for Vp far from 100 V |
| D4 | Closed-loop law CV = max(0, k*Vout_peak - Vdc), k=51.5, Vdc=68.5 V calibrated to manual curve 3 | documented curve | calibrated, 2 free parameters |
| D5 | Factory knee = +2 dBm output (matches p.4 predetermined level) | curve 3 digitization | high; resolves contradiction 2 |
| D6 | Source impedance of control charge 200 ohm (was 100) | tools/calibrate attack: lowest attack RMS error 0.05 ms for positions 1,2,3,5,6; 90%-of-GR criterion assumed | low-medium; pos 4 anomaly; attack definition not in manual |
| D7 | 0 dBFS = +27 dBm (documented clip point); net unity at input step 13 | spec p.4 | low-medium, user-adjustable later |
| D8 | AC threshold linear taper, 0 = no limiting | R115A/B lin; manual p.9 item 11 | medium |
| D9 | V/L matrix = sum/difference exact inverse | period practice, p.2 and p.9 | low-medium |
| D10 | POWER off = bypass | inference | low |
| D11 | All unknown numbers centralised in Calibration.h with an optional cfg override and an offline fit tool | recalibration against a real unit or new data without code changes | high |
| D12 | Knob-to-(k,Vdc) mapping for curves 2,4,5 left unresolved; only factory curve (3) used as default | fits of 4 and 5 inconsistent with simple knob semantics | medium |
