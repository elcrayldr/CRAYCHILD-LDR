#pragma once
#include <algorithm>
#include <cmath>
#include "TimingNetwork.h"

namespace f670 {

// Hybrid sidechain model based on Raffensperger, DAFx-12, Sec. 5, Eqs. 10-14.
// vRload is the voltage across the sidechain input load after the input
// transformer model. Transformer loading/ratio is intentionally supplied by
// the caller; this class does not invent an input-transformer transfer function.
class DafxSidechain
{
public:
    double outputGain = 8.4;       // DAFx-12 Sec. 5, simulation-derived
    double diodeDrop = 0.3;        // germanium bridge approximation
    double lambda = 10.0;          // soft diode transition
    double rectifierRout = 160.0;  // simulation-derived effective resistance
    double maxCurrent = 0.5;       // A, DAFx-12 Eq. 14
    double dcScale = 12.2;         // DAFx-12 Eq. 10
    double dcOffset = 0.1;         // DAFx-12 Eq. 10

    void reset() { stage1 = stage3 = current = 0.0; }

    double process(double vRload, double phiAC, double phiDC,
                   TimingNetwork& timing, double dt)
    {
        if (!std::isfinite(vRload)) vRload = 0.0;
        phiAC = std::clamp(std::isfinite(phiAC) ? phiAC : 0.0, 0.0, 1.0);
        phiDC = std::clamp(std::isfinite(phiDC) ? phiDC : 0.5, 0.0, 1.0);

        const double vPot = phiAC * vRload * 0.5;
        const double dcPrime = dcScale * (phiDC + dcOffset);
        stage1 = softplus(vPot - dcPrime) - softplus(-vPot - dcPrime);
        stage3 = std::clamp(outputGain * stage1, -100.0, 100.0);

        // The bridge sees the absolute difference from the previous sidechain
        // output sample; this unit delay is explicit in the published model.
        const double vDiff = std::fabs(stage3) - timing.voltage();
        const double denom = lambda * rectifierRout;
        const double nominal = (2.0 * diodeDrop / denom)
                             * softplus(lambda * vDiff / (2.0 * diodeDrop) - lambda);
        const double saturationArg = 10.0 * nominal / maxCurrent - 10.0;
        current = nominal - (maxCurrent / 10.0) * softplus(saturationArg);
        current = std::clamp(std::isfinite(current) ? current : 0.0, 0.0, maxCurrent);

        return timing.stepCurrent(current, dt);
    }

    double lastStage1() const { return stage1; }
    double lastStage3() const { return stage3; }
    double lastCurrent() const { return current; }

private:
    double stage1 = 0.0, stage3 = 0.0, current = 0.0;

    static double softplus(double x)
    {
        if (x > 40.0) return x;
        if (x < -40.0) return std::exp(x);
        return std::log1p(std::exp(x));
    }
};

} // namespace f670
