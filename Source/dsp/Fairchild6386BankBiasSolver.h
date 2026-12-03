#pragma once
#include <algorithm>
#include <cmath>
#include "Tube6386GE.h"

namespace f670 {

// DC operating-point solver for one parallel GE 6386 bank.
// The external network is parameterised so schematic-derived values and
// later bench measurements can be substituted without changing the solver.
// This is a static bias solve, not an audio-rate amplifier model.
class Fairchild6386BankBiasSolver
{
public:
    struct Parameters
    {
        double plateSupplyVolts = 240.0;
        double plateSeriesOhms = 30.0;       // R107/R108 plate-current shunt path
        double cathodeResistanceOhms = 730.0; // 680-ohm leg + 50-ohm centred BALANCE equivalent
        double gridReturnVolts = -5.0;       // provisional external grid reference; must be calibrated
        double parallelSections = 4.0;       // four triode sections per push/pull half
        double maximumBankCurrentAmps = 0.2;
    };

    struct Result
    {
        double plateVolts = 0.0;
        double cathodeVolts = 0.0;
        double gridVolts = 0.0;
        double gridCathodeVolts = 0.0;
        double bankCurrentAmps = 0.0;
        double sectionCurrentAmps = 0.0;
        double sectionPlateDissipationWatts = 0.0;
        double residualAmps = 0.0;
        int iterations = 0;
        bool converged = false;
        bool insidePublishedRatings = false;
    };

    static Result solve(const Parameters& p)
    {
        Result out;
        if (!valid(p))
            return out;

        double lo = 0.0;
        double hi = p.maximumBankCurrentAmps;
        const auto evaluate = [&](double bankCurrent)
        {
            const double vp = p.plateSupplyVolts - p.plateSeriesOhms * bankCurrent;
            const double vk = p.cathodeResistanceOhms * bankCurrent;
            const double vgk = p.gridReturnVolts - vk;
            const double tubeCurrent = p.parallelSections * Tube6386GE::ip(vp, vgk);
            return bankCurrent - tubeCurrent;
        };

        const double fLo = evaluate(lo);
        const double fHi = evaluate(hi);
        if (!std::isfinite(fLo) || !std::isfinite(fHi) || fLo > 0.0 || fHi < 0.0)
            return out;

        double current = 0.5 * (lo + hi);
        for (int n = 0; n < 96; ++n)
        {
            const double f = evaluate(current);
            out.iterations = n + 1;
            out.residualAmps = f;
            if (!std::isfinite(f))
                return Result {};
            if (std::fabs(f) <= 1.0e-11)
            {
                out.converged = true;
                break;
            }
            if (f > 0.0) hi = current;
            else lo = current;
            current = 0.5 * (lo + hi);
        }

        if (!out.converged)
        {
            out.residualAmps = evaluate(current);
            out.converged = std::isfinite(out.residualAmps)
                         && std::fabs(out.residualAmps) <= 1.0e-8;
        }

        out.bankCurrentAmps = current;
        out.sectionCurrentAmps = current / p.parallelSections;
        out.plateVolts = p.plateSupplyVolts - p.plateSeriesOhms * current;
        out.cathodeVolts = p.cathodeResistanceOhms * current;
        out.gridVolts = p.gridReturnVolts;
        out.gridCathodeVolts = out.gridVolts - out.cathodeVolts;
        out.sectionPlateDissipationWatts = out.plateVolts * out.sectionCurrentAmps;
        out.insidePublishedRatings = out.converged
            && out.plateVolts >= 0.0
            && out.plateVolts <= Tube6386GE::maxPlateVoltage
            && out.sectionCurrentAmps <= 0.018
            && out.sectionPlateDissipationWatts <= 1.5;
        return out;
    }

private:
    static bool valid(const Parameters& p)
    {
        return std::isfinite(p.plateSupplyVolts) && p.plateSupplyVolts > 0.0
            && std::isfinite(p.plateSeriesOhms) && p.plateSeriesOhms >= 0.0
            && std::isfinite(p.cathodeResistanceOhms) && p.cathodeResistanceOhms > 0.0
            && std::isfinite(p.gridReturnVolts)
            && p.gridReturnVolts >= Tube6386GE::minGridVoltage
            && p.gridReturnVolts <= Tube6386GE::maxGridVoltage
            && std::isfinite(p.parallelSections) && p.parallelSections > 0.0
            && std::isfinite(p.maximumBankCurrentAmps) && p.maximumBankCurrentAmps > 0.0;
    }
};

} // namespace f670
