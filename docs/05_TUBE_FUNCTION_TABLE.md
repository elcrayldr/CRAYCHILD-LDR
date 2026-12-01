# 05 TUBE FUNCTION TABLE (preliminary)
Pin numbers are as printed on the schematic. Electrode names are given only where the standard datasheet pinout is unambiguous (12AX7, 12BH7A). 6386, 6973, 6084, 5651, EL34 electrode mapping: UNK until datasheets are added (do not assume 12AX7 curves for the 6386).

| Ref | Type | Channel | Schematic pins seen | Role | Status |
|---|---|---|---|---|---|
| V101-V104 | 6386 (dual triode x4) | L | symbols: 4,3,2 / 6,7,8 / 8,7,5,6 / 2,3,4,5 | variable-mu gain stage; A/B halves paralleled in pairs | INF |
| V201-V204 | 6386 (x4) | R | mirror of left | same | INF |
| V105A/B | 12AX7 | L | A: 2,3,1  B: 7,8,6 | sidechain first stage | INF |
| V205A/B | 12AX7 | R | mirror | same | INF |
| V106A/B | 12BH7A | L | A: 2,3,1  B: 7,8,6 | sidechain second stage | INF |
| V206A/B | 12BH7A (printed 12BH7M / 12BM7A) | R | mirror | same | INF, label typo |
| V107, V108 | 6973 | L | 9,3,7,1 / 6,7,9,1 | sidechain output push-pull into T104 | INF |
| V207, V208 | 6973 | R | mirror | same | INF |
| V301 | GZ34 (printed 6234) | shared | 4,8,2,6 | HV rectifier | DOC type per manual |
| V302 | EL34 | shared | 1,3,4,5,8 | series pass, B+ 240 V at pin 8 | DOC pin 8 voltage |
| V303 | 6084 | shared | 6,8,2,1,9,3 | regulator error amp | INF |
| V304 | 5651 | shared | 2,7 | voltage reference | INF |

Count check vs manual: 8 + 1 + 1 + 2 + 2 + 1 + 4 + 1 = 20. Schematic: 6386 x8, 12AX7 x2, 12BH7 x2, 6973 x4, 6084, 5651, EL34, rectifier = 20. DOC

## Datasheet cross-check (added)
6386 (Tung-Sol reissue datasheet, EHX): pin 1 heater, 2 cathode S2, 3 grid S2, 4 plate S2, 5 shield (ground), 6 plate S1, 7 grid S1, 8 cathode S1, 9 heater.
Schematic symbols for V101-V104 use pins 4/3/2 (S2), 6/7/8 (S1) and show pin 5: MATCHES. Electrode roles of the 6386 are now DOCUMENTED.
Typical point (reissue, per section): Vp 100 V, Rk 200 ohm, mu 17, rp ~4250 ohm, gm 4000 uS, Ip 9.6 mA, Vg about -16 V at gm 100 uS. Max Vp 300 V, 1.5 W, 18 mA. Heater 6.3 V 0.35 A.
CAVEAT: reissue values are design averages, not the original GE 6386 curves, and do not describe the 670 operating point (that needs the circuit). Koren/fitted model must be fitted to real curves, still UNK.

6973 pinout (r-type, RCA): 1 g2, 2 nc, 3 g1, 4 h, 5 h, 6 g1, 7 k+beam plates, 8 g2, 9 plate. Schematic V107 pins 9,3,7,1 and V108 pins 6,7,9,1: consistent.
Typical max (RCA): Va 250 V, Vs 250 V, Vg -15 V, Ia 46 mA, gm 4.8 mS (6973 as audio beam tetrode).
Remaining without datasheet: EL34, 6084, 5651, GZ34 pin roles.

## 6084 (added)
6084 = E80F long-life audio pentode, B9A. Pinout (r-type, from datasheet): 1 g2, 2 shield, 3 cathode, 4-5 heater, 6 plate, 7 shield, 8 g3, 9 g1.
Schematic V303 uses pins 6, 8, 2, 1, 9, 3: consistent (plate, g3, shield, g2, g1, cathode). So V303 is a pentode-connected regulator error amplifier. DOC pinout, role INF.
Typical (Philips/RCA-era): Va 250 V, mu_g2 related gm about 1.8-1.85 mS, 3 mA. Not needed for audio path.
Still UNK: EL34 pin roles beyond pin 8 voltage, 5651, GZ34 (need datasheets).
