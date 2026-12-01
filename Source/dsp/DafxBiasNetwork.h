#pragma once
#include <algorithm>
#include <cmath>

namespace f670 {

// Front-panel BALANCE and ZERO calibration network.
// Nominal voltages/resistances are cross-referenced to DAFx-12 and the
// schematic-derived bench model; pot taper/range remains a secondary-source
// interpretation and must be checked against the original schematic artwork.
struct DafxBiasNetwork
{
    static constexpr double zeroRailVolts = -18.8;
    static constexpr double nominalGridBiasVolts = -7.2;
    static constexpr double nominalZeroPosition =
        -nominalGridBiasVolts / -zeroRailVolts; // 7.2 / 18.8 = 0.383
    static constexpr double balancePotOhms = 100.0;
    static constexpr double nominalBalancePosition = 0.5;
    static constexpr double nominalR11Ohms = 705.0;
    static constexpr double nominalR21Ohms = 705.0;
    static constexpr double nominalVbalVolts = -3.1;

    static double gridBiasVolts(double zeroPosition)
    {
        const double p = std::clamp(std::isfinite(zeroPosition) ? zeroPosition
                                                               : nominalZeroPosition, 0.0, 1.0);
        return zeroRailVolts * p;
    }

    // Equivalent control-voltage shift for the legacy static gain-law path.
    // Positive means a more-negative grid bias than the nominal -7.2 V.
    // The full WDF signal stage must use gridBiasVolts() directly instead.
    static double effectiveControlVoltageOffset(double zeroPosition)
    {
        return nominalGridBiasVolts - gridBiasVolts(zeroPosition);
    }

    static double balanceOffsetOhms(double balancePosition)
    {
        const double p = std::clamp(std::isfinite(balancePosition) ? balancePosition
                                                                   : nominalBalancePosition, 0.0, 1.0);
        return (p - nominalBalancePosition) * balancePotOhms;
    }

    static double r11Ohms(double balancePosition)
    {
        return nominalR11Ohms + balanceOffsetOhms(balancePosition);
    }

    static double r21Ohms(double balancePosition)
    {
        return nominalR21Ohms - balanceOffsetOhms(balancePosition);
    }
};

} // namespace f670
