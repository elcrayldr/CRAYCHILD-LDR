#pragma once
#include "PushPullStage.h"
#include "TimingNetwork.h"
#include "Calibration.h"
#include <vector>
#include <cmath>
// One limiter channel: feedback topology (sidechain taps the OUTPUT, as the T102 secondary tap suggests, INFERRED).
//   out = in * 10^((netGain - GR(Vc))/20);  Vs = max(0, k*|out_volts| - Vdc);  Vc = TimingNetwork(Vs);  GR = stage.grDb(Vc)
// CALIBRATED against manual curve 3 (k, Vdc) and attack (rSrc ~ 100 ohm); both are 'fitted to documented curves', not measured parts.
// NOT modeled yet: transformer nonlinearity/frequency response, tube distortion in the audio path, sidechain amplifier dynamics.
namespace f670 {
class LimiterChannel {
public:
    void prepare(double sampleRate, const Calibration& c = Calibration{}) {
        cal = c; fs = sampleRate; dt = 1.0 / fs;
        PushPullStage s; s.zpp = cal.zpp; s.B = cal.bPlus; s.rk = cal.rk;
        const int n = 1281; vmax = 160.0; dv = vmax / (n - 1); gainTab.resize(n);
        for (int i = 0; i < n; ++i) gainTab[i] = std::pow(10.0, -std::min(s.grDb(i * dv), 80.0) / 20.0);
        net.rSrc = cal.rSrc; vOut27 = std::sqrt(2.0 * 1e-3 * std::pow(10.0, cal.dbfsToDbm / 10.0) * 600.0);
        net.setPosition(pos); net.reset(0.0); gainLin = 1.0;
    }
    void setControls(int inputStep, double acThr0to10, int timePos1to6) {
        const double att = double(kStepMax - inputStep) * 1.0;           // direction INFERRED (clone: CW = 0 dB attenuation)
        netGainLin = std::pow(10.0, (cal.stageGainDb - att) / 20.0);                  // 7 dB stage gain (documented) minus attenuator
        k = cal.k * std::min(std::max(acThr0to10, 0.0), 10.0) / 10.0; // linear taper INFERRED (R115A/B lin)
        if (timePos1to6 != pos) { pos = timePos1to6; net.setPosition(pos); }
    }
    double process(double x) {                                           // x in [-1,1] digital, returns digital
        const double y = x * netGainLin * gainLin;
        const double vs = std::max(0.0, k * std::fabs(y) * vOut27 - cal.vdc);
        const double vc = net.step(vs, dt);
        const double idx = std::min(vc, vmax - 1e-9) / dv; const size_t i = (size_t)idx; const double f = idx - i;
        gainLin = gainTab[i] * (1 - f) + gainTab[i + 1] * f;              // applied next sample (loop delay of one sample)
        lastVc = vc; return y;
    }
    double controlVoltage() const { return lastVc; }
    double grDbNow() const { return -20.0 * std::log10(std::max(gainLin, 1e-9)); }
    static constexpr int kStepMax = 20;
private:
    double fs = 48000, dt = 1 / 48000.0, vmax = 160, dv = 0.125, k = 0, vOut27 = 24.5, gainLin = 1, netGainLin = 1, lastVc = 0;
    Calibration cal; int pos = 3; TimingNetwork net; std::vector<double> gainTab;
};
}
