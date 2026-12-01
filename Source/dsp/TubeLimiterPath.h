#pragma once
#include "PushPullAudioStage.h"
#include "TimingNetwork.h"
#include "Calibration.h"
#include "../Fairchild670Data.h"
#include <algorithm>
#include <cmath>

namespace f670 {

// Experimental closed-loop signal path:
// digital input -> 6386 differential banks -> calibrated output scale ->
// output-feedback detector -> timing network -> common grid control voltage.
// This path is opt-in through calibration.cfg (tubePathEnabled=1).
// It uses a provisional 10 kΩ T102 load placeholder and a fitted output scale
// that absorbs unknown transformer ratio/loss. It is not a hardware-accurate
// transformer model and remains disabled by default.
class TubeLimiterPath {
public:
    void prepare(double sampleRate, const Calibration& calibration = Calibration{}) {
        fs = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 48000.0;
        dt = 1.0 / fs;
        cal = calibration;
        enabled = cal.tubePathEnabled >= 0.5;
        controlSmooth = 1.0 - std::exp(-1.0 / (fs * 0.005));
        targetNetGain = netGain = 1.0;
        targetK = k = 0.0;
        targetBalance = balance = 0.0;
        controlsInitialized = false;
        lastVc = 0.0;
        dcBlockR = std::exp(-2.0 * 3.14159265358979323846 * 5.0 / fs);
        dcBlockX1 = dcBlockY1 = 0.0;
        pos = 3;

        if (enabled) {
            stage.prepare(); // build/warm the 6386 lookup outside the audio thread
            stage.bPlus = cal.bPlus;
            stage.plateShunt = 30.0;
            stage.cathodeR = cal.rk;
            stage.plateToPlateLoadOhms = cal.zpp;
        }
        vOut27 = std::sqrt(2.0e-3 * std::pow(10.0, cal.dbfsToDbm / 10.0) * 600.0);
        net.rSrc = cal.rSrc;
        net.setPosition(pos);
        net.reset(0.0);
    }

    void setControls(int inputStep, double acThreshold0to10,
                     int timePosition1to6, double balanceOhms) {
        inputStep = std::clamp(inputStep, 0, LimiterChannelStepMax);
        const double attenuation = double(LimiterChannelStepMax - inputStep) * kInputGainStepDb;
        targetNetGain = std::pow(10.0, (cal.stageGainDb - attenuation) / 20.0);
        const double ac = std::isfinite(acThreshold0to10)
                        ? std::clamp(acThreshold0to10, 0.0, 10.0) : 0.0;
        targetK = cal.tubeK * ac / 10.0;
        targetBalance = std::isfinite(balanceOhms)
                      ? std::clamp(balanceOhms, -50.0, 50.0) : 0.0;

        if (!controlsInitialized) {
            netGain = targetNetGain;
            k = targetK;
            balance = targetBalance;
            controlsInitialized = true;
        }

        const int safePosition = std::clamp(timePosition1to6, 1, 6);
        if (safePosition != pos) {
            pos = safePosition;
            net.setPosition(pos);
        }
    }

    double process(double input) noexcept {
        if (!enabled) return std::isfinite(input) ? input : 0.0;
        if (!std::isfinite(input)) input = 0.0;

        netGain += controlSmooth * (targetNetGain - netGain);
        k += controlSmooth * (targetK - k);
        balance += controlSmooth * (targetBalance - balance);

        const double gridSignal = input * netGain * cal.tubeGridDrive;
        // The differential core returns B-A current; invert once to retain
        // the non-inverting signal polarity of the legacy channel path.
        const double rawOutput = -stage.processGridVolts(gridSignal, lastVc, balance)
                                 * cal.tubeOutputScale;
        // Output transformer blocks DC. Until its measured LF response is
        // modelled, use a 5 Hz safety DC blocker only; this is not a T102 model.
        const double output = rawOutput - dcBlockX1 + dcBlockR * dcBlockY1;
        dcBlockX1 = rawOutput;
        dcBlockY1 = output;
        const double detectorOpenCircuit = std::clamp(
            std::max(0.0, k * std::fabs(output) * vOut27 - cal.tubeVdc), 0.0, 160.0);
        const double vc = net.step(detectorOpenCircuit, dt);
        lastVc = std::isfinite(vc) ? std::clamp(vc, 0.0, 160.0) : 0.0;
        return std::isfinite(output) ? output : 0.0;
    }

    double controlVoltage() const noexcept { return lastVc; }

    double grDbNow() const noexcept {
        if (!enabled) return 0.0;
        constexpr double probe = 0.01;
        const double idleBase = stage.processGridVolts(0.0, 0.0, balance);
        const double idleProbe = stage.processGridVolts(probe, 0.0, balance) - idleBase;
        const double limitedBase = stage.processGridVolts(0.0, lastVc, balance);
        const double limitedProbe = stage.processGridVolts(probe, lastVc, balance) - limitedBase;
        const double ratio = std::fabs(limitedProbe) / std::max(std::fabs(idleProbe), 1.0e-12);
        return std::max(0.0, -20.0 * std::log10(std::max(ratio, 1.0e-9)));
    }

    bool isEnabled() const noexcept { return enabled; }

private:
    static constexpr int LimiterChannelStepMax = kInputGainSteps - 1;
    double fs = 48000.0, dt = 1.0 / 48000.0;
    double controlSmooth = 0.0, vOut27 = 24.5;
    double netGain = 1.0, targetNetGain = 1.0;
    double k = 0.0, targetK = 0.0;
    double balance = 0.0, targetBalance = 0.0;
    double lastVc = 0.0;
    double dcBlockR = 0.0, dcBlockX1 = 0.0, dcBlockY1 = 0.0;
    int pos = 3;
    bool enabled = false, controlsInitialized = false;
    Calibration cal;
    PushPullAudioStage stage;
    TimingNetwork net;
};

}
