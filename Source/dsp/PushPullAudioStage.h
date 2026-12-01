#pragma once
#include "Tube6386Published.h"
#include <algorithm>
#include <cmath>

namespace f670 {

// Experimental instantaneous differential 6386 bank core.
// One bank is four parallel 6386 sections. The two banks are driven in
// opposite phase; BALANCE moves their cathode return resistances in opposite
// directions. This solves the nonlinear DC/instantaneous tube current for
// each bank, unlike the older static small-signal gain law.
//
// Deliberately NOT yet a complete Fairchild signal amplifier: the T101/T102
// transformer networks, inter-bank cathode bypass capacitor, plate-to-plate
// load-line coupling and measured input/output voltage calibration are not
// included here. The output is differential plate current in amperes, not
// calibrated audio volts. Keep this core isolated until those blocks are
// connected and validated.
class PushPullAudioStage {
public:
    double bPlus = 240.0;
    double plateShunt = 30.0;
    double cathodeR = 680.0;
    double gridBias = -7.2;
    int sectionsPerBank = 4;

    double processGridVolts(double signalVolts,
                            double controlVolts,
                            double balanceOhms = 0.0) const noexcept {
        if (!std::isfinite(signalVolts)) signalVolts = 0.0;
        if (!std::isfinite(controlVolts)) controlVolts = 0.0;
        const double trim = std::clamp(std::isfinite(balanceOhms) ? balanceOhms : 0.0,
                                       -50.0, 50.0);
        const double commonGrid = gridBias - std::max(0.0, controlVolts);
        const double currentA = solveBank(commonGrid + signalVolts, cathodeR + trim);
        const double currentB = solveBank(commonGrid - signalVolts, cathodeR - trim);
        return currentB - currentA;
    }

    double bankCurrent(double gridSignalVolts,
                       double controlVolts,
                       double sideBalanceOhms) const noexcept {
        if (!std::isfinite(gridSignalVolts)) gridSignalVolts = 0.0;
        if (!std::isfinite(controlVolts)) controlVolts = 0.0;
        const double trim = std::clamp(std::isfinite(sideBalanceOhms) ? sideBalanceOhms : 0.0,
                                       -50.0, 50.0);
        return solveBank(gridBias - std::max(0.0, controlVolts) + gridSignalVolts,
                         cathodeR + trim);
    }

private:
    double solveBank(double gridVoltage, double rk) const noexcept {
        const double safeB = std::clamp(std::isfinite(bPlus) ? bPlus : 240.0, 1.0, 600.0);
        const double safeRs = std::clamp(std::isfinite(plateShunt) ? plateShunt : 30.0, 0.0, 10000.0);
        const double safeRk = std::clamp(std::isfinite(rk) ? rk : 680.0, 10.0, 10000.0);
        const int count = std::clamp(sectionsPerBank, 1, 16);

        double lo = 0.0;
        double hi = 0.25; // safely above the published per-section current range
        for (int n = 0; n < 40; ++n) {
            const double current = 0.5 * (lo + hi);
            const double vak = safeB - (safeRs + safeRk) * current;
            const double vgk = gridVoltage - safeRk * current;
            const double tubeCurrent = count * Tube6386Published::ip(vak, vgk);
            if (current > tubeCurrent) hi = current;
            else lo = current;
        }
        return 0.5 * (lo + hi);
    }
};

}
