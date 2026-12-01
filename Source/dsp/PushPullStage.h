#pragma once
#include "Tube6386.h"
#include <algorithm>
#include <cmath>

// Gain stage of one channel, reconstructed from the schematic (INFERRED, see docs/02 and 05):
//  - two push-pull sides, each = 4 paralleled 6386 sections
//  - grids driven by T101 secondary ends; the secondary centre carries the control-voltage bias
//  - cathodes: R103/R104 680 ohm + R105 balance (100 ohm, centred = 50 ohm per side) => Rk = 730 ohm per side
//  - plates to T102 primary ends; B+ enters through R107/R108 30 ohm metering shunts
// Meter selector: BAL reads side A current, ZERO reads the calibrated A-B null, BAL reads side B current.
// The exact meter movement transfer/scale remains uncalibrated.
namespace f670 {
struct PushPullStage {
    double B = 240.0, rs = 30.0, rk = 730.0;
    int ns = 4;
    double zpp = 10000.0;
    double balanceOhms = 0.0; // internal R105/R205 balance trim from centre, clamped to +/-50 ohm

    struct Op { double ipSide, vp, vg; };

    Op operatingPoint(double vcv, double rkSide) const {
        double lo = 0.0, hi = 0.2;
        for (int it = 0; it < 80; ++it) {
            const double i = 0.5 * (lo + hi);
            const double vp = B - (rs + rkSide) * i;
            const double vg = -vcv - rkSide * i;
            const double f = i - ns * Tube6386::ip(vp, vg);
            (f > 0 ? hi : lo) = i;
        }
        const double i = 0.5 * (lo + hi);
        return { i, B - (rs + rkSide) * i, -vcv - rkSide * i };
    }

    Op operatingPoint(double vcv) const { return operatingPoint(vcv, rk); }

    double gainLinear(double vcv) const {
        const Op o = operatingPoint(vcv);
        const double g = Tube6386::gm(o.vp, o.vg);
        const double r = 1.0 / std::max(Tube6386::gp(o.vp, o.vg), 1e-12);
        return g * r * zpp / (zpp + 2.0 * r / ns);
    }

    double grDb(double vcv) const {
        return -20.0 * std::log10(std::max(gainLinear(vcv), 1e-12) / gainLinear(0.0));
    }

    double meterCurrentSide(double vcv, int side) const {
        const double trim = std::clamp(balanceOhms, -50.0, 50.0);
        const double sideRk = rk + (side == 0 ? trim : -trim);
        return operatingPoint(vcv, sideRk).ipSide;
    }

    double meterCurrentSide(double vcv) const { return meterCurrentSide(vcv, 0); }

    double meterCurrentZero(double vcv) const {
        return meterCurrentSide(vcv, 0) - meterCurrentSide(vcv, 1);
    }

    // selector: 0 = BAL bank A, 1 = ZERO differential, 2 = BAL bank B.
    // Output is normalised to bank-A idle current; zeroOffset uses the same normalised scale.
    double meterReading(double vcv, int selector, double zeroOffset = 0.0) const {
        const double idle = std::max(meterCurrentSide(0.0, 0), 1e-12);
        if (selector == 1) return meterCurrentZero(vcv) / idle - zeroOffset;
        return meterCurrentSide(vcv, selector == 2 ? 1 : 0) / idle;
    }
};
}
