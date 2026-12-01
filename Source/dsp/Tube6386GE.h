#pragma once
#include <algorithm>
#include <cmath>

namespace f670 {

// Published GE 6386 single-triode remote-cutoff model.
// Source: Raffensperger, "A Wave Digital Filter Model of the Fairchild 670 Limiter",
// DAFx-12 (2012), Eq. 1 / Table 1. The fitted data points are taken from the
// original GE 6386 datasheet ET-T1113 (8-54), transfer curves at 100–300 V.
//
// This is a candidate device model for the WDF signal-stage implementation.
// It is deliberately separate from Tube6386.h until the complete push/pull
// topology is integrated and validated; the existing limiter still uses the
// earlier Koren-weighted approximation.

struct Tube6386GE
{
    static constexpr double p1 = 3.981e-8;
    static constexpr double p2 = 2.383;
    static constexpr double p3 = 0.5;
    static constexpr double p4 = 0.1;
    static constexpr double p5 = 1.8;
    static constexpr double p6 = 0.5;
    static constexpr double p7 = -0.03922;
    static constexpr double p8 = 0.2;

    static constexpr double minPlateVoltage = 0.0;
    static constexpr double maxPlateVoltage = 300.0;
    static constexpr double minGridVoltage = -50.0;
    static constexpr double maxGridVoltage = 0.0;

    // Plate current in amperes for one triode section. Vgk is negative.
    static double ip(double vak, double vgk)
    {
        if (!std::isfinite(vak) || !std::isfinite(vgk) || vak <= 0.0)
            return 0.0;

        const double va = std::clamp(vak, minPlateVoltage, maxPlateVoltage);
        const double vg = std::clamp(vgk, minGridVoltage, maxGridVoltage);
        const double gridTerm = p3 - p4 * vg;
        if (gridTerm <= 0.0)
            return 0.0;

        const double exponent = std::clamp(p7 * va - p8 * vg, -80.0, 80.0);
        const double denominator = std::pow(gridTerm, p5) * (p6 + std::exp(exponent));
        if (!std::isfinite(denominator) || denominator <= 0.0)
            return 0.0;

        const double current = p1 * std::pow(va, p2) / denominator;
        return std::isfinite(current) ? std::max(0.0, current) : 0.0;
    }

    struct CurrentAndDerivatives
    {
        double current = 0.0;
        double gp = 0.0;
        double gm = 0.0;
    };

    // Analytic local slopes for the published GE characteristic. The solver
    // uses this combined evaluation to avoid finite-difference tube-law calls.
    static CurrentAndDerivatives ipAndDerivatives(double vak, double vgk)
    {
        if (!std::isfinite(vak) || !std::isfinite(vgk) || vak <= 0.0)
            return {};

        const double va = std::clamp(vak, minPlateVoltage, maxPlateVoltage);
        const double vg = std::clamp(vgk, minGridVoltage, maxGridVoltage);
        const double gridTerm = p3 - p4 * vg;
        if (gridTerm <= 0.0) return {};

        const double exponent = std::clamp(p7 * va - p8 * vg, -80.0, 80.0);
        const double expTerm = std::exp(exponent);
        const double expDen = p6 + expTerm;
        const double denominator = std::pow(gridTerm, p5) * expDen;
        if (!std::isfinite(denominator) || denominator <= 0.0) return {};

        const double current = p1 * std::pow(va, p2) / denominator;
        if (!std::isfinite(current) || current <= 0.0) return {};

        const double plateSlope = (vak >= maxPlateVoltage)
            ? 0.0
            : current * (p2 / va - p7 * expTerm / expDen);
        const double gridSlope = current * (p5 * p4 / gridTerm + p8 * expTerm / expDen);
        return { current, std::max(0.0, plateSlope), std::max(0.0, gridSlope) };
    }

    static double gm(double vak, double vgk)
    {
        return ipAndDerivatives(vak, vgk).gm;
    }

    static double gp(double vak, double vgk)
    {
        return ipAndDerivatives(vak, vgk).gp;
    }

    static double rp(double vak, double vgk)
    {
        const double conductance = gp(vak, vgk);
        return conductance > 1.0e-12 ? 1.0 / conductance : 1.0e12;
    }
};

} // namespace f670
