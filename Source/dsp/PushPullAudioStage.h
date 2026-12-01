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
// transformer networks, inter-bank cathode bypass capacitor and measured
// input/output voltage calibration are not included here. An optional static
// plate-to-plate load-line term can be supplied. The generic core defaults to
// no load; TubeLimiterPath supplies a provisional 20 kΩ value from the Triad
// HS-52 datasheet, pending confirmation of the original Fairchild tap wiring.
// The output is differential plate current in amperes, not calibrated audio volts.
class PushPullAudioStage {
public:
    double bPlus = 240.0;
    double plateShunt = 30.0;
    double cathodeR = 730.0; // 680 ohm fixed resistor + 50 ohm centre share of R105.
    double gridBias = -7.2; // DAFx-12 fixed bias hypothesis, not a measured unit value.
    double plateToPlateLoadOhms = 0.0; // UNKNOWN by default; 0 disables the optional load-line term.
    int sectionsPerBank = 4;

    void prepare() const { Tube6386Published::prepareLookup(); }

    double processGridVolts(double signalVolts,
                            double controlVolts,
                            double balanceOhms = 0.0) const noexcept {
        if (!std::isfinite(signalVolts)) signalVolts = 0.0;
        if (!std::isfinite(controlVolts)) controlVolts = 0.0;
        const double trim = std::clamp(std::isfinite(balanceOhms) ? balanceOhms : 0.0,
                                       -50.0, 50.0);
        const double commonGrid = gridBias - std::max(0.0, controlVolts);
        const double rkA = cathodeR + trim;
        const double rkB = cathodeR - trim;
        const double load = std::isfinite(plateToPlateLoadOhms)
                          ? std::clamp(plateToPlateLoadOhms, 0.0, 1000000.0) : 0.0;
        if (load <= 0.0) {
            const double currentA = solveBank(commonGrid + signalVolts, rkA);
            const double currentB = solveBank(commonGrid - signalVolts, rkB);
            return currentB - currentA;
        }
        if (std::fabs(trim) < 1.0e-12) {
            const double idle = solveBank(commonGrid, cathodeR);
            const double currentA = solveBankLoaded(commonGrid + signalVolts, cathodeR, idle, load * 0.25);
            const double currentB = solveBankLoaded(commonGrid - signalVolts, cathodeR, idle, load * 0.25);
            return currentB - currentA;
        }
        const double idleA = solveBank(commonGrid, rkA);
        const double idleB = solveBank(commonGrid, rkB);
        const double currentA = solveBankLoaded(commonGrid + signalVolts, rkA, idleA, load * 0.25);
        const double currentB = solveBankLoaded(commonGrid - signalVolts, rkB, idleB, load * 0.25);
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
        return solveBankLoaded(gridVoltage, rk, 0.0, 0.0);
    }

    double solveBankLoaded(double gridVoltage, double rk, double idleCurrent,
                           double loadHalf) const noexcept {
        const double safeB = std::clamp(std::isfinite(bPlus) ? bPlus : 240.0, 1.0, 600.0);
        const double safeRs = std::clamp(std::isfinite(plateShunt) ? plateShunt : 30.0, 0.0, 10000.0);
        const double safeRk = std::clamp(std::isfinite(rk) ? rk : 680.0, 10.0, 10000.0);
        const int count = std::clamp(sectionsPerBank, 1, 16);

        double current = (loadHalf > 0.0 && idleCurrent > 0.0) ? idleCurrent : 0.02;
        for (int n = 0; n < 5; ++n) {
            const double vak = safeB - (safeRs + safeRk) * current
                             - loadHalf * (current - idleCurrent);
            const double vgk = gridVoltage - safeRk * current;
            double tubeCurrent = 0.0, gm = 0.0, gp = 0.0;
            Tube6386Published::ipGmGpFast(vak, vgk, tubeCurrent, gm, gp);
            const double error = current - count * tubeCurrent;
            if (std::fabs(error) < 1.0e-11) break;
            const double slope = 1.0 + count * (gp * (safeRs + safeRk + loadHalf)
                                                  + gm * safeRk);
            if (!std::isfinite(slope) || slope <= 1.0e-12) break;
            const double next = current - error / slope;
            if (!std::isfinite(next)) break;
            current = std::clamp(next, 0.0, 0.25);
        }
        return current;
    }
};

}
