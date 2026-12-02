# 06 TRANSFORMER INVENTORY

The December 1959 Fairchild manual establishes the transformer reference designators, positions and some pin connections, but does not publish winding ratios, magnetising inductance, leakage inductance, winding DCR or core data. Secondary reports from original-unit owners provide partial original iron identifications and winding information; modern replacement catalogue data provides interface references only. Full evidence grading is in docs/18_TRANSFORMER_RESEARCH.md.

| Ref | Schematic role | Reported original type | Evidence available | Status |
|---|---|---|---|---|
| T101 / T201 | signal input; feeds 6386 grids | UTC A-26 used backwards with A-33 shield | Partial turns/core report; terminal connection still needs schematic trace | Secondary evidence, not fully modelled |
| T102 / T202 | signal/gain-stage output; meter network and feedback tap | Triad HS-52 | Triad catalog: 5.6:1 P.P. CT; 2024 datasheet additionally publishes section DCR, 360 H minimum inductance and response/THD targets. Reported original winding sections agree on ratio. | Secondary + manufacturer evidence; modern datasheet values are not proof of 1959 original-unit parameters; not fully modelled |
| T103 / T203 | control-amplifier input; feeds 12AX7 | UTC Y-6431 | Detailed reported winding/core data; exact connection still needs pin-level trace | Secondary evidence, not fully modelled |
| T104 / T204 | control-voltage power output to rectifier | Chicago Transformer PSO-150 | Type identification reported; original winding details not established | Secondary evidence, electrical model unknown |
| T302 | mains transformer | Chicago PC-200 reported | Manual supply connections; original winding schedule not fully traced | Partial |
| T303 | heater supply | Unknown | Pins 1–6, C301 per schematic note 3 | Inferred |
 
## Replacement references (not original specifications)

Sowter catalogue replacement designs:
- T101/201: 8346E, 600 ohm / 50 kohm, ratio 1+1:9+9.
- T102/202: 8344E, 60 kohm CT / 600 ohm, ratio 9+9:1+1.
- T103/203: 8345E, 600 ohm / 170 kohm, ratio 17+17:1+1.
- T104/204: 9643S, 10 kohm CT / 600 ohm, 4:1 plus 9.5:1 feedback winding.

These replacement designs do not prove the original transformer specifications. In particular, `zpp=10 kohm` remains an unknown model placeholder and must not be changed to 60 kohm solely because the Sowter T102 replacement is rated 60 kohm CT.

### Per-arm ratio convention in the current WDF one-port

The one-port transformer in each push/pull half-stage is referenced from one primary half to the **full secondary**. DAFx-12's 9:1 full CT ratio remains 4.5:1 per arm in the paper profile. For the reported original Triad HS-52, Triad's 1979–80 catalog specifies 5.6:1 overall with a 20 kΩ CT primary and 600 Ω line secondary; the current manufacturer datasheet repeats 5.6:1. This maps to 2.8:1 per primary half against the full secondary. The reported winding sections (1425 + 1425 turns primary, 255 + 255 turns secondary) are consistent with that ratio. The exact original pin assignment, winding dots and shared-secondary coupling are still not traced. The Sowter 8344E replacement remains a separate profile.

## Published DAFx-12 WDF model values (secondary model reference)

Raffensperger (DAFx-12, 2012) publishes WDF transformer parameter sets:
- Signal input: Rp=10 ohm, Lp=4 mH, Rs=50 ohm, Ls=1 mH, Cw=210 pF, stated Np/Ns=9.
- Signal output: Rp=5 ohm, Lp=100 uH, Rs=1 ohm, Ls=400 uH, Cw=1 pF, stated Np/Ns=1/9.
- Sidechain input: Rp=10 ohm, Lp=2 mH, Rs=50 ohm, Ls=1 mH, Cw=10 pF, stated Np/Ns=1/17.

These are values in a published circuit model, not original factory winding measurements. DAFx states overall signal-output Np/Ns=1/9 (effective 1/4.5 for each push/pull half) and a four-coil sidechain output transformer with secondary ratio 4 and tertiary feedback ratio 9.5. The signal-output ratio notation conflicts with modern replacement catalogue interpretations and with some reported original-transformer winding data. Preserve it as a separate model hypothesis; do not silently promote it to original hardware truth.

## Polarity evidence to resolve before coding

A 2014 GroupDIY report says the HS-52 is wired out of phase in the 670 and that the Fairchild schematic reverses primary terminal numbering to compensate for the inverting 6386 stage. Treat this as a polarity hypothesis pending a pin-by-pin trace of drawing 1A-96039 and the Triad terminal diagram; do not infer winding dots from turns ratio alone.

## Open points

- Trace each transformer's exact winding pins, polarity, series/parallel configuration and feedback tap from the schematic.
- Reconcile the different T104/T204 tap labels (misprint or actual difference).
- Obtain original DCR, Lm, leakage inductance, interwinding capacitance and core data, or measure an original unit.
- Do not add generic saturation or frequency-response curves to the default DSP without evidence.
