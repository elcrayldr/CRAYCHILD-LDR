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
10. NOTE 3 / C301 not yet read. Transformer ratios UNKNOWN.
11. IM graph legend (p.6) partly illegible.
12. Tap labelling differs between T104 and T204.
13. 6386 symbols: confirm that "V101A V102A" means two A halves in parallel by reading the heater/cathode wiring; electrode names need the 6386 datasheet.
14. Right channel input side of S301 decks not cross-checked against left.
15. 6386 curves: only reissue typical data found; need original GE/RCA characteristic curves (plate family and remote-cutoff grid curves).
16. Raffensperger full paper not yet read (only abstract); read before critiquing its simplifications.
17. GPL v2 status of Wavechild670: affects any reuse of its code or tube model. Legal review.
18. RESOLVED (secondary source): V301 "6234" is a misprint of GZ34; Radiomuseum notes the same.
19. Radiomuseum lists 19 tubes; manual (p.5) lists 20 (8+1+1+2+2+1+4+1) and the schematic matches 20. Treat Radiomuseum as an error.
20. Input gain direction: clone-maker description says fully clockwise = zero attenuation (20-to-0 scale). That is a clone, not the original; original attenuator direction and step count remain UNK.
2-RESOLVED. Curve 3 departs from unity at about +2 dBm output: this is the "predetermined +2 dBm" level. Plateau ~+6 dBm.
21. Gain: spec "7 dB no limiting" vs manual p.9 "unity gain approx 10 dB attenuation". Implemented net unity at 7 dB attenuation (step 13). Needs transformer/amplifier data.
22. Attack anomaly: with rSrc ~100 ohm attack matches positions 1,2,3,5,6 (0.2/0.2/0.4/0.4/0.2 ms) but pos 4 would be 0.8 ms (C=8 uF) vs manual 0.4 ms. Re-read deck wiring of S102 pos 4.
23. 6386 plate-voltage dependence beyond 100 V is extrapolated; GR vs CV above ~45 V hits tube cutoff in the model (artifact). Original curves needed.
24. Zpp (T102 reflected load) unknown: curve 3 fit RMS 0.12-0.23 dB for Zpp 5k-40k, so calibration absorbs it; audio-path distortion depends on it.
