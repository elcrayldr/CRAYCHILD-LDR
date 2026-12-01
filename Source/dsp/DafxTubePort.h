#pragma once
#include <algorithm>
#include <cmath>
#include "Tube6386GE.h"

namespace f670 {

// WDF nonlinear triode port from DAFx-12 Eqs. 7–8.
// currentMultiplicity scales the single-section GE 6386 current in Eq. 7.
// DAFx-12 uses a factor of two; the original schematic-derived bank interpretation
// may require four. Keep it explicit until the tube pin-level trace is closed.
// R0 is the WDF port resistance calculated from the surrounding circuit; it must
// be supplied by the caller and is not guessed here.
struct DafxTubePort
{
    struct Result
    {
        double vak = 0.0;
        double ia = 0.0;
        double reflectedWave = 0.0;
        double residual = 0.0;
        int iterations = 0;
        bool converged = false;
    };

    static Result solve(double incidentWave, double vgk, double r0, double currentMultiplicity = 2.0)
    {
        Result out;
        if (!std::isfinite(incidentWave) || !std::isfinite(vgk)
            || !std::isfinite(r0) || r0 <= 0.0
            || !std::isfinite(currentMultiplicity) || currentMultiplicity <= 0.0)
            return out;

        const double a = incidentWave;
        if (a < 0.0)
            return out;
        const double vg = std::clamp(vgk, Tube6386GE::minGridVoltage, Tube6386GE::maxGridVoltage);
        double lo = 0.0;
        double hi = Tube6386GE::maxPlateVoltage;
        const double fHi = hi + 2.0 * r0 * currentMultiplicity * Tube6386GE::ip(hi, vg) - a;
        if (fHi < 0.0)
            return out; // No root inside the published GE plate-voltage domain.
        double vak = std::clamp(a, lo, hi);

        for (int n = 0; n < 24; ++n)
        {
            const double singleCurrent = Tube6386GE::ip(vak, vg);
            const double ia = currentMultiplicity * singleCurrent;
            const double f = vak + 2.0 * r0 * ia - a;
            out.iterations = n + 1;
            out.residual = f;

            if (std::fabs(f) < 1.0e-8)
            {
                out.vak = vak;
                out.ia = ia;
                out.reflectedWave = vak - 2.0 * r0 * ia;
                out.converged = true;
                return out;
            }

            if (f > 0.0) hi = vak; else lo = vak;
            const double derivative = 1.0 + 2.0 * r0 * currentMultiplicity * Tube6386GE::gp(vak, vg);
            double candidate = (derivative > 0.0 && std::isfinite(derivative))
                             ? vak - f / derivative
                             : 0.5 * (lo + hi);
            if (!std::isfinite(candidate) || candidate <= lo || candidate >= hi)
                candidate = 0.5 * (lo + hi);
            vak = candidate;
        }

        // Return the bounded final iterate for diagnostics, but do not claim convergence.
        out.vak = vak;
        out.ia = currentMultiplicity * Tube6386GE::ip(vak, vg);
        out.reflectedWave = vak - 2.0 * r0 * out.ia;
        out.residual = vak + 2.0 * r0 * out.ia - a;
        out.converged = std::fabs(out.residual) < 1.0e-5;
        return out;
    }
};

} // namespace f670
