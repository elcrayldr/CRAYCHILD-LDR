# 13 UNRESOLVED QUESTIONS
1. Remote meter terminals: 240 V (p.7) vs 250 V (p.8 figure).
2. "Predetermined level +2 dBm" (p.4) vs plateau of curve 3 on p.10 graph: measure the graph.
3. Input gain: step count and direction of AT101/AT102 not in schematic. Dial photo shows 0..20.
4. AT102 vs AT201 designator for right input attenuator.
5. C114 trimmer (left) vs "WIRING CAPAC." (right).
6. V301 printed 6234; manual says GZ34 (5V4).
7. Duplicate/typo designators: C107 x2, R120 x2, V144, A136, R3C6, V1068, R220K, A243, R238/C238 at timing deck.
8. Left/right sidechain value differences: R134 860 vs R234 560; C105 20 nF vs C205 10 MMF; R137 220K vs R237 220; R230 150M vs R130 150K. Misprints or real: undecided.
9. S301 deck-by-deck wiring (A-K) not yet traced.
10. NOTE 3 / C301 not yet read. T101/T201 are strongly identified as UTC A-26 used backwards; the 1949 catalogue gives 30kΩ CT to 50–600Ω line taps, implying a provisional 7.071:1 step-up on the 600Ω tap. T102/T202 are strongly identified as Triad HS-52; the current manufacturer datasheet gives 5.6:1, 20k/5k primary options, 600/250/150/62.5 secondary taps and 360 H minimum. Exact 1959 pin/tap connections, production revisions, leakage/capacitance/core-loss parameters remain unresolved. T103/T203 UTC Y-6431 has a reported 1:9.7 ratio and ~10 H; T104/T204 Chicago PSO-150 has a contemporaneous 1958 Chicago catalogue 10 kΩ CT / 600 Ω interface; a separate Stancor catalogue lists 3.94:1. Separate UTC A-26, Triad HS-52, UTC Y-6431, Chicago PSO-150 and DAFx-12 profiles exist in code, but none is active in the signal path.
11. IM graph legend (p.6) partly illegible.
12. Tap labelling differs between T104 and T204.
13. 6386 symbols: confirm that "V101A V102A" means two A halves in parallel by reading the heater/cathode wiring; electrode names need the 6386 datasheet.
14. Right channel input side of S301 decks not cross-checked against left.
15. PARTIALLY RESOLVED (primary source located): General Electric 6386 datasheet ET-T1113, dated August 21, 1953, contains original-manufacturer average plate characteristics for each section and cascode plate curves on page 5, plus transfer curves on page 4. The curves are now available for pixel digitisation; the current Tube6386 fit has NOT yet been recalibrated against them. Source: https://frank.pocnet.net/sheets/142/6/6386.pdf
16. RESOLVED: Raffensperger DAFx-12 full paper reviewed. It gives a published GE-curve-fitted 6386 equation, a WDF signal-amplifier model, transformer equivalent-circuit parameter hypotheses, and a simplified sidechain. Its values remain a research model, not factory transformer specifications; see docs/18 and docs/20.
17. GPL v2 status of Wavechild670: affects any reuse of its code or tube model. Legal review.
18. RESOLVED (secondary source): V301 "6234" is a misprint of GZ34; Radiomuseum notes the same.
19. Radiomuseum lists 19 tubes; manual (p.5) lists 20 (8+1+1+2+2+1+4+1) and the schematic matches 20. Treat Radiomuseum as an error.
20. Input gain direction: clone-maker description says fully clockwise = zero attenuation (20-to-0 scale). That is a clone, not the original; original attenuator direction and step count remain UNK.
2-RESOLVED. Curve 3 departs from unity at about +2 dBm output: this is the "predetermined +2 dBm" level. Plateau ~+6 dBm.
21. Gain: spec "7 dB no limiting" vs manual p.9 "unity gain approx 10 dB attenuation". Implemented net unity at 7 dB attenuation (step 13). Needs transformer/amplifier data.
22. PARTIALLY RESOLVED: Raffensperger DAFx-12 Table 3 independently confirms the current six-position RC equivalents: position 1 CT=2 µF, RT=51.9 kΩ (220 kΩ || 68 kΩ); position 2 CT=2 µF, RT=149.9 kΩ (220 kΩ || 470 kΩ); positions 3-6 match the 4/8/4/2 µF CT and 100 kΩ CU/CV branches already represented. Attack anomaly remains: current CI fitter gives effective rSrc=200 ohm and RMS attack error 0.052 ms for positions 1,2,3,5,6 at +20 dBm using the 90%-of-final-GR criterion. Position 4 remains 0.818 ms versus 0.4 ms manual and is excluded from the fit. The RC topology is now cross-checked; source impedance and exact measurement criterion remain unresolved.
23. 6386 plate-voltage dependence beyond 100 V is extrapolated; GR vs CV above ~45 V hits tube cutoff in the model (artifact). Original curves needed.
24. Zpp (T102 reflected load) provisionally set to 20 kΩ from the Triad HS-52 current datasheet's 20 kΩ CT primary and original-unit HS-52 identification. Exact 1959 tap/pin connection and production revision still need confirmation. Sowter's 60 kΩ CT is a modern replacement, not original evidence; audio-path distortion remains sensitive to the final verified load.
