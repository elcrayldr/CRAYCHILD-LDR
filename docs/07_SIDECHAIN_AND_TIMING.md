# 07 SIDECHAIN AND TIMING (Phase 1 findings)
## Chain (left channel; right mirrors with 200-series designators)
T102 secondary -> pad R145-R148 (150 ohm 5%) / R149-R150 (680 ohm 5%) -> T103 -> V105A/B 12AX7 -> V106A/B 12BH7A -> V107/V108 6973 (push-pull) -> T104 -> CR101-CR104 (1N538 bridge) with R136 3900 ohm load -> S102 timing network -> control bias line, with R142 (2500 ohm ZERO) and R115A/B AC threshold, R117 DC threshold. DOC parts; roles INF.
## Timing network (S102, 2 decks, 6 positions) DOC values
Common bus after bridge: R137 220K // C109 2uF. Deck A: pos1 R141 68K; pos3-4-5 tied to C113 2uF; pos6 R140 100K + C112 20uF. Deck B: pos2 R138 470K; pos4 C111 4uF; pos5-6 tied to R139 100K + C110 8uF.
Right channel S202: R241 68K, C213 2uF, R240 100K, C212 20uF, R238 470K, C211 4uF, C238(printed; likely R239) 100K, C210 8uF, R237 220 (likely 220K), C209 2uF.
## Spec targets (DOC, manual p.4, from 10 dB limiting)
Attack 0.2 ms pos 1,2,6; 0.4 ms pos 3,4,5. Release 0.3, 0.8, 2, 5 s; pos5 auto 2 s / 10 s; pos6 auto 0.3 s / 10 s / 25 s.
## Not yet done
Per-position equivalent circuit, interaction with the rectifier source impedance, and the 6386 grid load. Without them the six positions cannot be reproduced; do not substitute fixed or generic adaptive release.

## Logical derivation of the S102 networks (INFERRED, checked numerically)
Reading the schematic as a load on the control node: R137 220K // C109 2uF always; deck A pos1 R141 68K, pos3-4-5 C113 2uF, pos6 R140 100K + C112 20uF; deck B pos2 R138 470K, pos4 C111 4uF, pos5-6 R139 100K + C110 8uF.
Per position, branches on the control node: pos1 R137//R141; pos2 R137//R138; pos3 C=4uF; pos4 C=8uF; pos5 C=4uF + (100K+8uF); pos6 C=2uF + (100K+20uF) + (100K+8uF).
Prototype (Source/dsp/TimingNetwork.h, ideal one-way charge, 96 kHz): time to fall 10 dB after steady charge:
pos1 0.120 s, pos2 0.345 s, pos3 1.013 s, pos4 2.026 s, pos5 3.016 s, pos6 7.593 s.
Manual (p.4): 0.3, 0.8, 2, 5 s for fixed positions. Model/manual = 0.40, 0.43, 0.51, 0.41: a nearly constant factor, so the relative structure matches. The remaining factor most likely comes from the mapping between control voltage and gain reduction (recovery is measured to a gain level, not to a fixed fraction of Vc); that needs the 6386 stage model, NOT yet built.
Automatic behaviour appears without any adaptive algorithm. Pos 6, 10 dB fall time vs charge duration: 20 ms -> 0.10 s; 2 s -> 4.9 s; 40 s -> 7.6 s (manual: 0.3 / 10 / 25 s, same ordering, factor 0.3-0.5). Pos 5: 0.42 / 2.8 / 3.0 s (manual 2 / 10 s).
## Open issues
- Attack: manual gives 0.2 ms (pos 1,2,6) and 0.4 ms (pos 3,4,5). Total capacitance does not scale with that (pos3 4uF vs pos4 8uF both 0.4 ms), so attack is not a simple RC charge of the whole network: the source (rectifier, T104, 6973 current limits) must be modeled. rSrc is UNKNOWN.
- Right channel values differ in places (R237, C238 labels): left values used until resolved.
