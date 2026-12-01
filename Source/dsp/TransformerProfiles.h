#pragma once
#include "TransformerModel.h"
#include <cmath>

namespace f670 {

// Explicit parameter transcription of the research model in:
// P. Raffensperger, DAFx-12 (2012), Section 4, Table 2 and Section 5.
// These are the paper author's circuit-model assumptions, NOT Fairchild
// factory transformer specifications. External source/load impedances must
// be supplied by the caller because they depend on the surrounding circuit.
struct TransformerProfiles {
    // UTC 1949 catalogue identifies A-26 as a 30 kΩ plate-to-plate
    // winding to multiple 50..600 Ω line taps. In the Fairchild T101 role it
    // is reported used backwards, so the 600 Ω line tap drives the 30 kΩ CT
    // winding: nominal voltage step-up sqrt(30000/600) = 7.071.
    // DCR, Lm, leakage and capacitance are not published in the located sheet
    // and must be supplied by the caller.
    static TransformerModel::Parameters utcA26ReverseInput(
        double sourceOhms, double loadOhms,
        double primaryResistance, double secondaryResistance,
        double primaryLeakageH, double secondaryLeakageH,
        double interwindingCapF, double coreLossOhms,
        double magnetisingH) {
        TransformerModel::Parameters p;
        p.turnsRatioNsOverNp = std::sqrt(30000.0 / 600.0);
        p.sourceOhms = sourceOhms;
        p.loadOhms = loadOhms;
        p.primaryResistance = primaryResistance;
        p.primaryLeakageH = primaryLeakageH;
        p.secondaryResistance = secondaryResistance;
        p.secondaryLeakageH = secondaryLeakageH;
        p.interwindingCapF = interwindingCapF;
        p.coreLossOhms = coreLossOhms;
        p.magnetisingH = magnetisingH;
        return p;
    }

    // UTC Y-6431 control-amplifier input transformer.
    // Original-unit owner reports ~1:9.7 at 1 kHz (600 Ω to 55.3 kΩ)
    // and approximately 10 H. DCR and high-frequency parasitics are unknown.
    static TransformerModel::Parameters utcY6431ControlInput(
        double sourceOhms, double loadOhms,
        double primaryResistance, double secondaryResistance,
        double primaryLeakageH, double secondaryLeakageH,
        double interwindingCapF, double coreLossOhms) {
        TransformerModel::Parameters p;
        p.turnsRatioNsOverNp = 9.7;
        p.sourceOhms = sourceOhms;
        p.loadOhms = loadOhms;
        p.primaryResistance = primaryResistance;
        p.primaryLeakageH = primaryLeakageH;
        p.secondaryResistance = secondaryResistance;
        p.secondaryLeakageH = secondaryLeakageH;
        p.interwindingCapF = interwindingCapF;
        p.coreLossOhms = coreLossOhms;
        p.magnetisingH = 10.0;
        return p;
    }

    // Chicago Transformer PSO-150 control-amplifier output.
    // Chicago 1958 catalogue: 10 kΩ CT primary to 600 Ω line tap,
    // 15 W, 200 mA DC, 50 Hz–10 kHz. Stancor catalogue no. 207 lists
    // the PSO-150 turns ratio as 3.94:1. Magnetising/leakage and DCR values
    // are not supplied by those catalogues and must be caller inputs.
    static TransformerModel::Parameters chicagoPSO150ControlOutput(
        double sourceOhms, double loadOhms,
        double primaryResistance, double secondaryResistance,
        double primaryLeakageH, double secondaryLeakageH,
        double interwindingCapF, double coreLossOhms,
        double magnetisingH) {
        TransformerModel::Parameters p;
        p.turnsRatioNsOverNp = 1.0 / 3.94;
        p.sourceOhms = sourceOhms;
        p.loadOhms = loadOhms;
        p.primaryResistance = primaryResistance;
        p.primaryLeakageH = primaryLeakageH;
        p.secondaryResistance = secondaryResistance;
        p.secondaryLeakageH = secondaryLeakageH;
        p.interwindingCapF = interwindingCapF;
        p.coreLossOhms = coreLossOhms;
        p.magnetisingH = magnetisingH;
        return p;
    }

    // Triad's current HS-52 datasheet (29 Feb 2024) publishes a 20 kΩ CT
    // primary / 600 Ω secondary option, 5.6:1 overall ratio and 360 H
    // minimum magnetising inductance at 1 V/60 Hz.
    // The DCR pin sections are published but their exact Fairchild tap wiring
    // is not yet traced, so DCR and all unreported parasitics remain caller inputs.
    // This profile is a current manufacturer-data reference, not a guarantee
    // of the exact 1959 production revision fitted to every Fairchild 670.
    static TransformerModel::Parameters triadHS52CurrentDatasheet(
        double sourceOhms, double loadOhms,
        double primaryResistance, double secondaryResistance,
        double primaryLeakageH, double secondaryLeakageH,
        double interwindingCapF, double coreLossOhms) {
        TransformerModel::Parameters p;
        p.turnsRatioNsOverNp = 1.0 / 5.6;
        p.sourceOhms = sourceOhms;
        p.loadOhms = loadOhms;
        p.primaryResistance = primaryResistance;
        p.primaryLeakageH = primaryLeakageH;
        p.secondaryResistance = secondaryResistance;
        p.secondaryLeakageH = secondaryLeakageH;
        p.interwindingCapF = interwindingCapF;
        p.coreLossOhms = coreLossOhms;
        p.magnetisingH = 360.0;
        return p;
    }

    static TransformerModel::Parameters dafx12SignalInput(double sourceOhms,
                                                            double loadOhms) {
        TransformerModel::Parameters p;
        p.turnsRatioNsOverNp = 1.0 / 9.0; // paper states Np/Ns = 9
        p.sourceOhms = sourceOhms;
        p.loadOhms = loadOhms;
        p.primaryResistance = 10.0;
        p.primaryLeakageH = 4.0e-3;
        p.secondaryResistance = 50.0;
        p.secondaryLeakageH = 1.0e-3;
        p.interwindingCapF = 210.0e-12;
        p.coreLossOhms = 10000.0;
        p.magnetisingH = 35.7;
        return p;
    }

    static TransformerModel::Parameters dafx12SignalOutput(double sourceOhms,
                                                             double loadOhms) {
        TransformerModel::Parameters p;
        p.turnsRatioNsOverNp = 9.0; // paper states Np/Ns = 1/9; retain its port convention
        p.sourceOhms = sourceOhms;
        p.loadOhms = loadOhms;
        p.primaryResistance = 5.0;
        p.primaryLeakageH = 100.0e-6;
        p.secondaryResistance = 1.0;
        p.secondaryLeakageH = 400.0e-6;
        p.interwindingCapF = 1.0e-12;
        p.coreLossOhms = 10000.0;
        p.magnetisingH = 35.7;
        return p;
    }

    static TransformerModel::Parameters dafx12SidechainInput(double sourceOhms,
                                                               double loadOhms) {
        TransformerModel::Parameters p;
        p.turnsRatioNsOverNp = 17.0; // paper states Np/Ns = 1/17
        p.sourceOhms = sourceOhms;
        p.loadOhms = loadOhms;
        p.primaryResistance = 10.0;
        p.primaryLeakageH = 2.0e-3;
        p.secondaryResistance = 50.0;
        p.secondaryLeakageH = 1.0e-3;
        p.interwindingCapF = 10.0e-12;
        p.coreLossOhms = 50000.0;
        p.magnetisingH = 5.7;
        return p;
    }
};

}
