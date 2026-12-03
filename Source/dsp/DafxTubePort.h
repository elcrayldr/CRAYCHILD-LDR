#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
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
        return solveConnected(vgk, r0, currentMultiplicity, 0.0, incidentWave);
    }

    // Solve the nonlinear tube connected to a linear WDF network whose
    // same-sample port relation is bNetwork = gamma*aNetwork + cNetwork.
    // The tube and network are connected with aTube=bNetwork and
    // aNetwork=bTube; this removes the stale-wave approximation for ideal
    // internal voltage sources.
    static Result solveConnected(double vgk, double r0, double currentMultiplicity,
                                 double networkGamma, double networkSourceWave)
    {
        Result out;
        if (!std::isfinite(vgk) || !std::isfinite(r0) || r0 <= 0.0
            || !std::isfinite(currentMultiplicity) || currentMultiplicity <= 0.0
            || !std::isfinite(networkGamma) || networkGamma <= -0.999999
            || networkGamma >= 1.0 || !std::isfinite(networkSourceWave))
            return out;

        const auto incidentForPlateVoltage = [&](double vak) {
            return (2.0 * networkGamma * vak + networkSourceWave) / (1.0 + networkGamma);
        };
        const double vg = std::clamp(vgk, Tube6386GE::minGridVoltage, Tube6386GE::maxGridVoltage);
        double lo = 0.0;
        double hi = Tube6386GE::maxPlateVoltage;
        const double fHi = hi + r0 * currentMultiplicity * Tube6386GE::ip(hi, vg)
                         - incidentForPlateVoltage(hi);
        const double fLo = -incidentForPlateVoltage(0.0);
        if (fLo > 0.0 || fHi < 0.0)
            return out; // No root inside the published GE plate-voltage domain.
        double vak = std::clamp(incidentForPlateVoltage(0.0), lo, hi);

        for (int n = 0; n < 24; ++n)
        {
            const auto tube = Tube6386GE::ipAndDerivatives(vak, vg);
            const double ia = currentMultiplicity * tube.current;
            const double incidentWave = incidentForPlateVoltage(vak);
            // DAFx Eq. (7) writes 2*R0*Isection because its tube law is
            // single-section current. ia already includes currentMultiplicity
            // (two sections in the paper, four in this original-iron profile),
            // so the equivalent bank equation is Vak + R0*Ibank = a.
            const double f = vak + r0 * ia - incidentWave;
            out.iterations = n + 1;
            out.residual = f;

            if (std::fabs(f) < 1.0e-8)
            {
                out.vak = vak;
                out.ia = ia;
                out.reflectedWave = 2.0 * vak - incidentWave;
                out.converged = true;
                return out;
            }

            if (f > 0.0) hi = vak; else lo = vak;
            const double derivative = 1.0 + r0 * currentMultiplicity * tube.gp
                                    - 2.0 * networkGamma / (1.0 + networkGamma);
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
        const double incidentWave = incidentForPlateVoltage(vak);
        out.reflectedWave = 2.0 * vak - incidentWave;
        out.residual = vak + r0 * out.ia - incidentWave;
        out.converged = std::fabs(out.residual) < 1.0e-5;
        return out;
    }
};

// One-port WDF adapter for a GE 6386 bank. The plate supply network is
// deliberately external: this adapter models the tube's nonlinear plate
// conduction law only and must be paired with the correct B+ source/load tree.
// The reflected-wave function is pure so it can be evaluated repeatedly by a
// same-sample Newton interconnection without advancing any device state.
class DafxTubeWdfPort
{
public:
    DafxTubeWdfPort(double referenceOhms, double gridToCathodeVolts,
                    double sections = 4.0)
        : r0(referenceOhms), vgk(gridToCathodeVolts), multiplicity(sections)
    {}

    double resistance() const { return r0; }
    void setGridVoltage(double value) { vgk = value; }
    double gridVoltage() const { return vgk; }
    const DafxTubePort::Result& lastResult() const { return last; }

    double reflected(double incidentWave) const
    {
        const auto result = DafxTubePort::solve(incidentWave, vgk, r0, multiplicity);
        return result.converged ? result.reflectedWave
                                : std::numeric_limits<double>::quiet_NaN();
    }

    // From a = Vak + R0*I(Vak), b = 2*Vak - a:
    // db/da = (1 - R0*g_p)/(1 + R0*g_p).
    double reflectionDerivative(double incidentWave) const
    {
        const auto result = DafxTubePort::solve(incidentWave, vgk, r0, multiplicity);
        if (!result.converged)
            return std::numeric_limits<double>::quiet_NaN();
        const double gp = multiplicity * Tube6386GE::gp(result.vak, vgk);
        const double rg = r0 * gp;
        return (1.0 - rg) / (1.0 + rg);
    }

    bool incident(double wave)
    {
        last = DafxTubePort::solve(wave, vgk, r0, multiplicity);
        return last.converged && std::isfinite(last.reflectedWave);
    }

private:
    double r0 = 1200.0;
    double vgk = -10.0;
    double multiplicity = 4.0;
    DafxTubePort::Result last {};
};

} // namespace f670
