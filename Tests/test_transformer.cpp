#include "../Source/dsp/TransformerModel.h"
#include "../Source/dsp/TransformerProfiles.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace f670;
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s\n", msg); ++fails; } else std::printf("ok:   %s\n", msg); } while (0)

static double sineGainDb(TransformerModel& t, double fs, double frequency) {
    t.reset();
    constexpr int seconds = 1;
    const int count = static_cast<int>(fs * seconds);
    double sum = 0.0;
    int measured = 0;
    for (int n = 0; n < count; ++n) {
        const double x = std::sin(2.0 * 3.14159265358979323846 * frequency * n / fs);
        const double y = t.process(x);
        if (!std::isfinite(y)) return -999.0;
        if (n >= count / 2) { sum += y * y; ++measured; }
    }
    const double rmsOut = std::sqrt(sum / std::max(1, measured));
    const double rmsIn = 1.0 / std::sqrt(2.0);
    return 20.0 * std::log10(std::max(rmsOut, 1e-30) / rmsIn);
}

int main() {
    // Synthetic 9:1 step-up fixture for the generic equivalent circuit.
    // This is not a Fairchild factory transformer profile or a DAFx-12 ratio claim.
    TransformerModel::Parameters p;
    p.turnsRatioNsOverNp = 9.0;
    p.sourceOhms = 600.0;
    p.loadOhms = 100000.0;
    p.primaryResistance = 10.0;
    p.primaryLeakageH = 4.0e-3;
    p.secondaryResistance = 50.0;
    p.secondaryLeakageH = 1.0e-3;
    p.interwindingCapF = 210.0e-12;
    p.coreLossOhms = 10000.0;
    p.magnetisingH = 35.7;

    TransformerModel t;
    CHECK(t.prepare(48000.0, p) && t.isPrepared(),
          "transformer equivalent: valid parameter set prepares");
    const double gain20 = sineGainDb(t, 48000.0, 20.0);
    const double gain1k = sineGainDb(t, 48000.0, 1000.0);
    const double gain10k = sineGainDb(t, 48000.0, 10000.0);
    std::printf("linear transformer test case: 20 Hz %.2f dB, 1 kHz %.2f dB, 10 kHz %.2f dB\n", gain20, gain1k, gain10k);
    CHECK(std::isfinite(gain1k) && gain1k > 10.0 && gain1k < 20.0,
          "transformer equivalent: expected step-up gain with 9:1 voltage ratio");
    CHECK(std::isfinite(gain20) && std::fabs(gain20 - gain1k) < 1.0,
          "transformer equivalent: magnetising branch preserves low-frequency passband");
    CHECK(std::isfinite(gain10k) && std::fabs(gain10k - gain1k) < 1.0,
          "transformer equivalent: passband remains stable through 10 kHz");

    t.reset();
    double dcOutput = 0.0;
    for (int n = 0; n < 48000; ++n) dcOutput = t.process(1.0);
    CHECK(std::fabs(dcOutput) < 1.0e-3,
          "transformer equivalent: steady DC is blocked by the magnetising branch");

    t.reset();
    bool finite = true;
    for (int n = 0; n < 100000; ++n) {
        const double x = (n & 1) ? 1.0 : -1.0;
        if (!std::isfinite(t.process(x))) finite = false;
    }
    CHECK(finite, "transformer equivalent: finite output under alternating full-scale input");

    // UTC A-26 reverse-input ratio from its 30 kΩ CT / 600 Ω line catalog specification.
    const auto a26 = TransformerProfiles::utcA26ReverseInput(
        600.0, 30000.0, 10.0, 1.0, 1.0e-3, 100.0e-6, 100.0e-12, 100000.0, 10.0);
    CHECK(std::fabs(a26.turnsRatioNsOverNp - std::sqrt(50.0)) < 1e-12,
          "UTC A-26 reverse-input profile derives 7.071:1 from 30 kΩ/600 Ω");
    TransformerModel a26Model;
    CHECK(a26Model.prepare(96000.0, a26),
          "UTC A-26 profile prepares with explicitly supplied unknown parasitics");

    // UTC Y-6431 measured control-input ratio and reported ~10 H.
    const auto y6431 = TransformerProfiles::utcY6431ControlInput(
        600.0, 55300.0, 10.0, 100.0, 1.0e-3, 100.0e-6, 100.0e-12, 100000.0);
    CHECK(std::fabs(y6431.turnsRatioNsOverNp - 9.7) < 1e-12
          && std::fabs(y6431.magnetisingH - 10.0) < 1e-12,
          "UTC Y-6431 profile preserves the reported 1:9.7 ratio and ~10 H");
    TransformerModel y6431Model;
    CHECK(y6431Model.prepare(96000.0, y6431),
          "UTC Y-6431 profile prepares with explicitly supplied unknown parasitics");

    // Chicago PSO-150 catalogue ratio; magnetising inductance and DCR remain caller-supplied.
    const auto pso150 = TransformerProfiles::chicagoPSO150ControlOutput(
        2000.0, 600.0, 100.0, 3.0, 1.0e-3, 100.0e-6, 100.0e-12, 100000.0, 10.0);
    CHECK(std::fabs(pso150.turnsRatioNsOverNp - 1.0 / 3.94) < 1e-12,
          "Chicago PSO-150 profile derives the published 3.94:1 step-down ratio");
    TransformerModel pso150Model;
    CHECK(pso150Model.prepare(96000.0, pso150),
          "Chicago PSO-150 profile prepares with explicitly supplied unknown parasitics");

    // The DAFx-12 profiles are kept separate from original Fairchild factory data.
    const auto dafxIn = TransformerProfiles::dafx12SignalInput(600.0, 100000.0);
    const auto dafxOut = TransformerProfiles::dafx12SignalOutput(10000.0, 600.0);
    const auto dafxSc = TransformerProfiles::dafx12SidechainInput(600.0, 152000.0);
    CHECK(std::fabs(dafxIn.turnsRatioNsOverNp - 1.0 / 9.0) < 1e-12
          && std::fabs(dafxOut.turnsRatioNsOverNp - 9.0) < 1e-12
          && std::fabs(dafxSc.turnsRatioNsOverNp - 17.0) < 1e-12,
          "DAFx-12 transformer profiles preserve the paper's stated ratio convention");
    TransformerModel ti, to, ts;
    CHECK(ti.prepare(96000.0, dafxIn) && to.prepare(96000.0, dafxOut)
          && ts.prepare(96000.0, dafxSc),
          "DAFx-12 signal input/output and sidechain profiles prepare independently");

    // HS-52 known manufacturer data plus explicitly synthetic parasitic test values.
    const auto hs52 = TransformerProfiles::triadHS52CurrentDatasheet(
        20000.0, 600.0, 1025.0, 3.23, 1.0e-3, 100.0e-6, 100.0e-12, 100000.0);
    CHECK(std::fabs(hs52.turnsRatioNsOverNp - 1.0 / 5.6) < 1e-12
          && std::fabs(hs52.magnetisingH - 360.0) < 1e-12,
          "Triad HS-52 profile preserves the published 5.6:1 ratio and 360 H minimum");
    TransformerModel hs52Model;
    CHECK(hs52Model.prepare(96000.0, hs52),
          "Triad HS-52 profile prepares with explicitly supplied parasitic placeholders");

    auto bad = p;
    bad.magnetisingH = 0.0;
    CHECK(!t.prepare(48000.0, bad) && !t.isPrepared(),
          "transformer equivalent: invalid physical parameters are rejected");

    std::printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails);
    return fails;
}
