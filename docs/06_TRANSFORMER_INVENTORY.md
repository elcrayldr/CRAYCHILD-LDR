# 06 TRANSFORMER INVENTORY (preliminary)
No turns ratios, inductances or core data appear in the manual. All such values: UNK. Do not use generic values.

| Ref | Where | Seen on schematic | Role | Status |
|---|---|---|---|---|
| T101 / T201 | input | pri pins 1-4 with R101/R102 (180 ohm 1%) across halves; sec 5-8, 6/7 crossed | input, feeds 6386 grids | DOC existence |
| T102 / T202 | gain-stage output | pri 1-4, sec 5,7,8,10; meter network on S101/S201 | output and sidechain tap | INF |
| T103 / T203 | sidechain input | pri 1-4 via pads R145-R150, sec 5-8 | feeds 12AX7 | INF |
| T104 / T204 | CV power stage | taps BL, G-Y, G, R, BR (right: R-YEL, GR-YEL, GR, BK) | 6973 output to rectifier | DOC taps |
| T302 | power | primary and secondaries incl. 5 V and 3.6 A heater | mains | DOC |
| T303 | heater supply | pins 1-6, C301 per NOTE 3 | 6386 heaters | INF |
Mismatch: tap labels differ between T104 and T204 (misprint or real). Open question.
