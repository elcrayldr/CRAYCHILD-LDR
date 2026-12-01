#pragma once
#include <cmath>

namespace f670 {

// Lossless two-port ideal transformer scattering relation using voltage waves:
// a = v + R*i, b = v - R*i. The surrounding WDF tree supplies each port
// resistance; turnsRatio is Np/Ns. Winding loss/leakage/core loss are separate
// WDF elements and are not represented by this ideal two-port.
struct WDFIdealTransformer
{
    static bool scatter(double aPrimary, double aSecondary,
                        double rPrimary, double rSecondary, double turnsRatio,
                        double& bPrimary, double& bSecondary)
    {
        if (!std::isfinite(aPrimary) || !std::isfinite(aSecondary)
            || !std::isfinite(rPrimary) || !std::isfinite(rSecondary)
            || !std::isfinite(turnsRatio)
            || rPrimary <= 0.0 || rSecondary <= 0.0 || turnsRatio <= 0.0)
        {
            bPrimary = bSecondary = 0.0;
            return false;
        }

        const double n2Rs = turnsRatio * turnsRatio * rSecondary;
        const double denominator = rPrimary + n2Rs;
        const double reflectionPrimary = (n2Rs - rPrimary) / denominator;
        const double reflectionSecondary = (rPrimary - n2Rs) / denominator;
        const double transmissionPS = 2.0 * turnsRatio * rPrimary / denominator;
        const double transmissionSP = 2.0 * turnsRatio * rSecondary / denominator;

        bPrimary = reflectionPrimary * aPrimary + transmissionPS * aSecondary;
        bSecondary = transmissionSP * aPrimary + reflectionSecondary * aSecondary;
        return std::isfinite(bPrimary) && std::isfinite(bSecondary);
    }
};

} // namespace f670
