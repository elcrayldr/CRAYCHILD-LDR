# 02 SCHEMATIC ANALYSIS (Phase 1, partial)
Source: manual Dec 1959, p.14 schematic, raster 7110x6035 px, read by crops. Labels: DOC = documented, INF = inferred, UNK = unknown.

## Sections found
A/B Signal amps L and R: T101/T201 -> four 6386 symbols -> T102/T202. Mirror channels (series 100 / 200). DOC
C Gain-control stage: four 6386 symbols per channel; labels like "V101A V102A" mean the A halves of V101 and V102 are paralleled in one symbol. So 4 dual-triode envelopes = 8 sections = 4 symbols with 2 sections each. INF (from labels)
D Push-pull output: T102/T202 secondary to terminals 12-17 via S301 matrix decks. INF
E/F Input and output transformers: T101/T201, T102/T202. DOC existence, ratios UNK
G Sidechain amps: T103 -> V105 12AX7 -> V106 12BH7A -> V107/V108 6973 -> T104. DOC parts, roles INF
H Rectifier and CV: CR101-104 1N538 bridge + R136 3900 load, then S102 networks. DOC
I AC threshold: R115A/B (dual-gang, 100K and 180K lin). DOC
J DC threshold: R117 100K screwdriver pot. DOC (identity from manual wording + placement)
K Time constants: S102/S202, POS 1-6, R137-R141 and C109-C113. DOC
L Bias and balance: R103/R104 680, R105A/B 100 (BALANCE), C114 trimmer (left), "WIRING CAPAC." (right). DOC
M Metering: S101A/B + R106 4700, R107/R108 30, meter MI01, zero R142 2500. DOC
N Supply: V301, L301, V302/V303/V304 regulator, T302/T303. DOC
O Stereo matrix: S301 decks A-K in two banks, R111 33 ohm / R211 33 ohm. Wiring UNTRACED.

## Key observations
- Audio amp and CV generator are separate sections (matches manual p.2). DOC
- S102 positions 5 and 6 tie multiple capacitors together (deck A 3-5, deck B 5-6): the automatic recovery comes from multi-RC networks, not a program-detection algorithm. INF
- Left/right value differences listed in 13_UNRESOLVED_QUESTIONS.md.
