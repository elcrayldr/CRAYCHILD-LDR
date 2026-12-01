#pragma once
#include "PushPullStage.h"
#include "TimingNetwork.h"
#include "Calibration.h"
#include "TubeLimiterPath.h"
#include "../Fairchild670Data.h"
#include <vector>
#include <cmath>
#include <algorithm>

// One limiter channel. Default mode retains the calibrated static gain-law path.
// Optional calibration.cfg tubePathEnabled=1 selects the instantaneous 6386
// differential path and output-feedback timing network (experimental).
// Neither path yet models measured transformer dynamics or the complete sidechain
// amplifier. The tube path uses provisional output scaling and a 20 kΩ T102 load hypothesis.
namespace f670 {
class LimiterChannel {
public:
    void prepare(double sampleRate, const Calibration& c = Calibration{}) {
        fs = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 48000.0;
        cal = c; dt = 1.0 / fs;
        controlSmooth = 1.0 - std::exp(-1.0 / (fs * 0.005));
        k = targetK = 0.0;
        balanceOhms = targetBalanceOhms = 0.0;
        netGainLin = targetNetGainLin = 1.0;
        controlsInitialized = false;
        vmax = 160.0; dv = vmax / 1280.0;
        vOut27 = std::sqrt(2.0 * 1e-3 * std::pow(10.0, cal.dbfsToDbm / 10.0) * 600.0);
        gainLin = 1.0;
        const bool useTubePath = std::isfinite(cal.tubePathEnabled)
                               && cal.tubePathEnabled >= 0.5 && cal.tubePathEnabled <= 1.0;
        if (!useTubePath) {
            PushPullStage s; s.zpp = cal.zpp; s.B = cal.bPlus; s.rk = cal.rk;
            const int n = 1281;
            gainTabA.resize(n); gainTabCenter.resize(n); gainTabB.resize(n);
            for (int i = 0; i < n; ++i) {
                gainTabA[i] = std::pow(10.0, -std::min(s.grDb(i * dv, -50.0), 80.0) / 20.0);
                gainTabCenter[i] = std::pow(10.0, -std::min(s.grDb(i * dv, 0.0), 80.0) / 20.0);
                gainTabB[i] = std::pow(10.0, -std::min(s.grDb(i * dv,  50.0), 80.0) / 20.0);
            }
            net.rSrc = cal.rSrc;
            net.setPosition(pos);
            net.reset(0.0);
        } else {
            gainTabA.clear(); gainTabCenter.clear(); gainTabB.clear();
        }
        tubePath.prepare(fs, cal);
    }

    void setControls(int inputStep, double acThr0to10, int timePos1to6, double balanceTrimOhms = 0.0) {
        inputStep = std::clamp(inputStep, 0, kStepMax);
        const double att = double(kStepMax - inputStep) * kInputGainStepDb; // direction INFERRED (clone: CW = 0 dB attenuation)
        targetNetGainLin = std::pow(10.0, (cal.stageGainDb - att) / 20.0);
        const double ac = std::isfinite(acThr0to10) ? std::clamp(acThr0to10, 0.0, 10.0) : 0.0;
        targetK = cal.k * ac / 10.0; // linear taper INFERRED (R115A/B lin)
        targetBalanceOhms = std::isfinite(balanceTrimOhms) ? std::clamp(balanceTrimOhms, -50.0, 50.0) : 0.0;
        if (!controlsInitialized)
        {
            netGainLin = targetNetGainLin;
            k = targetK;
            balanceOhms = targetBalanceOhms;
            controlsInitialized = true;
        }
        const int safePos = std::clamp(timePos1to6, 1, 6);
        if (safePos != pos) { pos = safePos; net.setPosition(pos); }
        tubePath.setControls(inputStep, ac, safePos, targetBalanceOhms);
    }

    double process(double x) {
        if (!std::isfinite(x)) x = 0.0;
        if (tubePath.isEnabled()) {
            const double output = tubePath.process(x);
            lastVc = tubePath.controlVoltage();
            return std::isfinite(output) ? output : 0.0;
        }
        // 5 ms one-pole smoothing for continuous gain and AC-threshold controls.
        netGainLin += controlSmooth * (targetNetGainLin - netGainLin);
        k += controlSmooth * (targetK - k);
        balanceOhms += controlSmooth * (targetBalanceOhms - balanceOhms);
        const double y = x * netGainLin * gainLin;
        const double vs = std::clamp(std::max(0.0, k * std::fabs(y) * vOut27 - cal.vdc), 0.0, vmax);
        const double vc = net.step(vs, dt);
        const double safeVc = std::isfinite(vc) ? std::clamp(vc, 0.0, vmax) : 0.0;
        const double idx = std::min(safeVc, vmax - 1e-9) / dv;
        const size_t i = static_cast<size_t>(idx);
        const double f = idx - static_cast<double>(i);
        const double gainA = gainTabA[i] * (1.0 - f) + gainTabA[i + 1] * f;
        const double gainC = gainTabCenter[i] * (1.0 - f) + gainTabCenter[i + 1] * f;
        const double gainB = gainTabB[i] * (1.0 - f) + gainTabB[i + 1] * f;
        if (balanceOhms < 0.0) {
            const double blend = (balanceOhms + 50.0) / 50.0;
            gainLin = gainA + (gainC - gainA) * blend;
        } else {
            const double blend = balanceOhms / 50.0;
            gainLin = gainC + (gainB - gainC) * blend;
        } // exact centre table preserves the factory compression calibration
        lastVc = safeVc;
        return std::isfinite(y) ? y : 0.0;
    }

    double controlVoltage() const { return tubePath.isEnabled() ? tubePath.controlVoltage() : lastVc; }
    double grDbNow() const { return tubePath.isEnabled() ? tubePath.grDbNow() : -20.0 * std::log10(std::max(gainLin, 1e-9)); }
    static constexpr int kStepMax = kInputGainSteps - 1;

private:
    double fs = 48000.0, dt = 1.0 / 48000.0, vmax = 160.0, dv = 0.125;
    double k = 0.0, targetK = 0.0, controlSmooth = 0.0;
    double balanceOhms = 0.0, targetBalanceOhms = 0.0;
    double vOut27 = 24.5, gainLin = 1.0, netGainLin = 1.0, targetNetGainLin = 1.0, lastVc = 0.0;
    bool controlsInitialized = false;
    Calibration cal; int pos = 3; TimingNetwork net; TubeLimiterPath tubePath;
    std::vector<double> gainTabA, gainTabCenter, gainTabB;
};
}
