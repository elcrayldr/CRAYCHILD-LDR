#pragma once
#include "Tube6386.h"
// Gain stage of one channel, reconstructed from the schematic (INFERRED, see docs/02 and 05):
//  - two push-pull sides, each = 4 paralleled 6386 sections (symbols V101A/V102A + V103B/V104B on top, V101B/V102B + V103A/V104A below)
//  - grids driven by T101 secondary ends (pins 5 and 8); the secondary centre (pins 6/7) carries the control voltage bias
//  - cathodes: R103/R104 680 ohm + R105 balance (100 ohm, centred = 50 ohm per side) => Rk = 730 ohm per side, AC bypassed by C101/C102
//  - plates to T102 primary ends; B+ enters T102 centre taps through R107/R108 30 ohm (plate-current metering)
// UNKNOWN: T102 ratio and DC resistance (Zpp is a parameter), exact B+ at the centre taps (240 V regulated used), T101 ratio.
namespace f670 {
struct PushPullStage {
    double B = 240.0, rs = 30.0, rk = 730.0; int ns = 4; double zpp = 10000.0;
    struct Op { double ipSide, vp, vg; };
    Op operatingPoint(double vcv) const {          // vcv >= 0: extra negative grid bias from control voltage
        double lo = 0.0, hi = 0.2;                   // bisection on side plate current
        for (int it = 0; it < 80; ++it) {
            const double i = 0.5 * (lo + hi);
            const double vp = B - (rs + rk) * i, vg = -vcv - rk * i;
            const double f = i - ns * Tube6386::ip(vp, vg);
            (f > 0 ? hi : lo) = i;
        }
        const double i = 0.5 * (lo + hi);
        return { i, B - (rs + rk) * i, -vcv - rk * i };
    }
    double gainLinear(double vcv) const {            // plate-to-plate small-signal voltage gain from grid to grid
        const Op o = operatingPoint(vcv);
        const double g = Tube6386::gm(o.vp, o.vg), r = 1.0 / std::max(Tube6386::gp(o.vp, o.vg), 1e-12);
        return g * r * zpp / (zpp + 2.0 * r / ns);
    }
    double grDb(double vcv) const { return -20.0 * std::log10(std::max(gainLinear(vcv), 1e-12) / gainLinear(0.0)); }
    double meterCurrentSide(double vcv) const { return operatingPoint(vcv).ipSide; }   // what the BAL/ZERO meter senses (R107/R108)
};
}
