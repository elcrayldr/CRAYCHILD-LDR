#pragma once
#include <array>
#include <cmath>

namespace f670 {

// Lossless three-winding ideal transformer for a centre-tapped push-pull
// primary and one shared secondary. Port order: push half, pull half, secondary.
//
// Signed turns vector [Np/Ns, -Np/Ns, 1] encodes the opposing primary
// winding polarities. All port currents are positive INTO the dotted terminals.
// This is the exact multiport ideal-transformer scattering law; it is not a
// substitute for the HS-52's measured leakage, copper loss, magnetizing branch,
// inter-winding capacitance or core hysteresis.
class WDFSharedPushPullTransformer
{
public:
    using Waves = std::array<double, 3>;

    explicit WDFSharedPushPullTransformer(double primaryHalfToSecondaryRatio = 2.8)
        : turnsRatio(primaryHalfToSecondaryRatio) {}

    bool setTurnsRatio(double ratio)
    {
        if (!std::isfinite(ratio) || ratio <= 0.0) return false;
        turnsRatio = ratio;
        return true;
    }

    bool scatter(const Waves& incident, const Waves& referenceResistance,
                 Waves& reflected) const
    {
        if (!std::isfinite(turnsRatio) || turnsRatio <= 0.0)
        {
            reflected = {};
            return false;
        }

        const Waves signedTurns { turnsRatio, -turnsRatio, 1.0 };
        double numerator = 0.0;
        double denominator = 0.0;
        for (std::size_t i = 0; i < 3; ++i)
        {
            const double a = incident[i];
            const double r = referenceResistance[i];
            if (!std::isfinite(a) || !std::isfinite(r) || r <= 0.0)
            {
                reflected = {};
                return false;
            }
            numerator += signedTurns[i] * a / r;
            denominator += signedTurns[i] * signedTurns[i] / r;
        }

        if (!std::isfinite(numerator) || !std::isfinite(denominator)
            || denominator <= 0.0)
        {
            reflected = {};
            return false;
        }

        const double commonFluxWave = numerator / denominator;
        for (std::size_t i = 0; i < 3; ++i)
        {
            reflected[i] = 2.0 * signedTurns[i] * commonFluxWave - incident[i];
            if (!std::isfinite(reflected[i]))
            {
                reflected = {};
                return false;
            }
        }
        return true;
    }

    double ratio() const { return turnsRatio; }

private:
    double turnsRatio = 2.8;
};

} // namespace f670
