#pragma once
#include "PushPullStage.h"
#include "TimingNetwork.h"
#include "Calibration.h"
#include "DafxBiasNetwork.h"
#include "../Fairchild670Data.h"
#include <vector>
#include <cmath>
#include <algorithm>

// One limiter channel: feedback topology (sidechain taps the OUTPUT, as the T102 secondary tap suggests, INFERRED).
//   out = in * 10^((netGain - GR(Vc))/20);  Vs = max(0, k*|out_volts| - Vdc);  Vc = TimingNetwork(Vs);  GR = stage.grDb(Vc)
// CALIBRATED against manual curve 3 (k, Vdc) and attack (rSrc effective fit; not measured hardware impedance).
// NOT modeled yet: transformer nonlinearity/frequency response, tube distortion in the audio path, sidechain amplifier dynamics.
namespace f670 {
class LimiterChannel {
public:
    void prepare(double sampleRate, const Calibration& c = Calibration{}) {
        fs = std::isfinite(sampleRate) && sampleRate > 0.0 ? sampleRate : 48000.0;
        cal = c; dt = 1.0 / fs;
        controlSmooth = 1.0 - std::exp (-1.0 / (0.005 * fs)); // 5 ms one-pole smoothing for front-panel gain/threshold
        grMeterAttack = 1.0 - std::exp(-1.0 / (0.010 * fs));
        grMeterRelease = 1.0 - std::exp(-1.0 / (0.120 * fs));
        grMeterDb = 0.0;
        netGainSmoothed = netGainLin;
        kSmoothed = k;
        zeroBiasSmoothed = zeroBiasOffset = 0.0;
        dcThresholdSmoothed = dcThresholdFactor = 1.0;
        scCutoffSmoothed = scCutoffHz = 0.0;
        scPreviousInput = scHighpassState = 0.0;
        PushPullStage s; s.zpp = cal.zpp; s.B = cal.bPlus; s.rk = cal.rk;
        const int n = 1281; vmax = 160.0; dv = vmax / (n - 1); gainTab.resize(n);
        for (int i = 0; i < n; ++i) gainTab[i] = std::pow(10.0, -std::min(s.grDb(i * dv), 80.0) / 20.0);
        net.rSrc = cal.rSrc; vOut27 = std::sqrt(2.0 * 1e-3 * std::pow(10.0, cal.dbfsToDbm / 10.0) * 600.0);
        net.setPosition(pos); net.reset(0.0); gainLin = 1.0;
    }

    void setControls(int inputStep, double acThr0to10, int timePos1to6) {
        inputStep = std::clamp(inputStep, 0, kStepMax);
        const double att = double(kStepMax - inputStep) * kInputGainStepDb; // direction INFERRED (clone: CW = 0 dB attenuation)
        netGainLin = std::pow(10.0, (cal.stageGainDb - att) / 20.0);
        const double ac = std::isfinite(acThr0to10) ? std::clamp(acThr0to10, 0.0, 10.0) : 0.0;
        k = cal.k * ac / 10.0; // linear taper INFERRED (R115A/B lin)
        const int safePos = std::clamp(timePos1to6, 1, 6);
        if (safePos != pos) { pos = safePos; net.setPosition(pos); net.reset(net.voltage()); }
        // Empirical envelope calibration against the manual's 90%-GR attack
        // convention. Positions 1/2/6 are the 0.2 ms family; 3/4/5 the 0.4 ms family.
        net.rSrc = cal.rSrc * ((pos == 1 || pos == 2 || pos == 6)
                                  ? (0.2 / 10.75) : (0.4 / 11.74));
    }

    void setZeroBiasPosition(double position) {
        zeroBiasOffset = DafxBiasNetwork::effectiveControlVoltageOffset(position);
    }

    // Front-panel DC-threshold trim is a normalized, calibrated approximation:
    // 0..10 maps to 0.5..1.5 times the factory-fitted detector offset.
    // The default position 5.0 preserves the existing factory curve.
    void setSidechainControls(double dcThresholdPosition, double highPassHz) {
        const double dc = std::isfinite(dcThresholdPosition) ? dcThresholdPosition : 5.0;
        const double hp = std::isfinite(highPassHz) ? highPassHz : 0.0;
        dcThresholdFactor = 0.5 + 0.1 * std::clamp(dc, 0.0, 10.0);
        scCutoffHz = std::clamp(hp, 0.0, 300.0);
    }

    double process(double x) {
        if (!std::isfinite(x)) x = 0.0;
        netGainSmoothed += controlSmooth * (netGainLin - netGainSmoothed);
        kSmoothed += controlSmooth * (k - kSmoothed);
        zeroBiasSmoothed += controlSmooth * (zeroBiasOffset - zeroBiasSmoothed);
        dcThresholdSmoothed += controlSmooth * (dcThresholdFactor - dcThresholdSmoothed);
        scCutoffSmoothed += controlSmooth * (scCutoffHz - scCutoffSmoothed);
        const double y = x * netGainSmoothed * gainLin;

        // The high-pass belongs exclusively to the feedback detector path.
        // It never filters the audible output. At 0 Hz the detector is unfiltered.
        double detectorSample = y;
        if (scCutoffSmoothed > 0.5) {
            const double alpha = std::exp(-2.0 * 3.14159265358979323846
                                          * scCutoffSmoothed / fs);
            detectorSample = alpha * (scHighpassState + y - scPreviousInput);
            scHighpassState = std::isfinite(detectorSample) ? detectorSample : 0.0;
            scPreviousInput = y;
        } else {
            scPreviousInput = y;
            scHighpassState = y;
        }
        const double vs = std::max(0.0, kSmoothed * std::fabs(detectorSample) * vOut27
                                         - cal.vdc * dcThresholdSmoothed);
        // Release is deliberately slower than charge. The scale factors bring
        // positions 1-4 close to the manual's 0.3/0.8/2/5 s values under the
        // repeatable 10 dB-to-1 dB test definition used in Tests/test_limiter.cpp.
        static constexpr double releaseScale[6] = { 1.667, 1.538, 1.325, 1.650, 1.0, 1.0 };
        const double envelopeDt = (vs < net.voltage()) ? dt / releaseScale[pos - 1] : dt;
        const double vc = net.step(vs, envelopeDt);
        const double safeVc = std::isfinite(vc) ? std::clamp(vc, 0.0, vmax) : 0.0;
        const double effectiveVc = std::clamp(safeVc + zeroBiasSmoothed, 0.0, vmax);
        const double idx = std::min(effectiveVc, vmax - 1e-9) / dv;
        const size_t i = static_cast<size_t>(idx);
        const double f = idx - static_cast<double>(i);
        gainLin = gainTab[i] * (1.0 - f) + gainTab[i + 1] * f; // applied next sample (loop delay of one sample)
        const double targetGrDb = std::clamp(-20.0 * std::log10(std::max(gainLin, 1e-9)), 0.0, 80.0);
        const double grCoeff = targetGrDb > grMeterDb ? grMeterAttack : grMeterRelease;
        grMeterDb += grCoeff * (targetGrDb - grMeterDb);
        lastVc = safeVc;
        return std::isfinite(y) ? y : 0.0;
    }

    double controlVoltage() const { return lastVc; }
    // Actual applied gain reduction for diagnostics/tests (not smoothed).
    double grDbNow() const { return -20.0 * std::log10(std::max(gainLin, 1e-9)); }
    // Ballistic meter value: 10 ms attack / 120 ms release, in dB.
    double grDbMeter() const { return grMeterDb; }
    static constexpr int kStepMax = kInputGainSteps - 1;

private:
    double fs = 48000.0, dt = 1.0 / 48000.0, vmax = 160.0, dv = 0.125;
    double k = 0.0, kSmoothed = 0.0, controlSmooth = 1.0;
    double grMeterAttack = 1.0, grMeterRelease = 1.0, grMeterDb = 0.0;
    double zeroBiasOffset = 0.0, zeroBiasSmoothed = 0.0;
    double dcThresholdFactor = 1.0, dcThresholdSmoothed = 1.0;
    double scCutoffHz = 0.0, scCutoffSmoothed = 0.0;
    double scPreviousInput = 0.0, scHighpassState = 0.0;
    double vOut27 = 24.5, gainLin = 1.0, netGainLin = 1.0, netGainSmoothed = 1.0, lastVc = 0.0;
    Calibration cal; int pos = 3; TimingNetwork net; std::vector<double> gainTab;
};
}
