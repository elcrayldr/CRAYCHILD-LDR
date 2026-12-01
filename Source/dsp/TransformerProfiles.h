#pragma once
#include "TransformerModel.h"

namespace f670 {

// Explicit parameter transcription of the research model in:
// P. Raffensperger, DAFx-12 (2012), Section 4, Table 2 and Section 5.
// These are the paper author's circuit-model assumptions, NOT Fairchild
// factory transformer specifications. External source/load impedances must
// be supplied by the caller because they depend on the surrounding circuit.
struct TransformerProfiles {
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
