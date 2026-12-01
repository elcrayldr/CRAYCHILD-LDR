#include "../Source/dsp/StereoMatrix.h"
#include "../Source/dsp/TimingNetwork.h"
#include "../Source/dsp/DafxSidechain.h"
#include "../Source/dsp/Calibration.h"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <limits>
using namespace f670;
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s\n", msg); ++fails; } else std::printf("ok:   %s\n", msg); } while (0)

int main() {
    // --- Matrix: exact reconstruction, vertical-only isolates
    StereoMatrix m; double maxErr = 0;
    for (double l : { -1.0, -0.3, 0.0, 0.7, 1.0 }) for (double r : { -1.0, 0.2, 0.9 }) {
        double lat, vert, ol, orr; m.encode(l, r, lat, vert); m.decode(lat, vert, ol, orr);
        maxErr = std::max(maxErr, std::max(std::fabs(ol - l), std::fabs(orr - r)));
    }
    CHECK(maxErr < 1e-12, "matrix: encode->decode is identity (unity gain unlimited)");
    double lat, vert; m.encode(0.5, -0.5, lat, vert);
    CHECK(std::fabs(lat) < 1e-12 && std::fabs(vert) > 0.1, "matrix: out-of-phase input is purely vertical");
    m.encode(0.5, 0.5, lat, vert);
    CHECK(std::fabs(vert) < 1e-12 && std::fabs(lat) > 0.1, "matrix: in-phase input is purely lateral");

    // DAFx-12 hybrid sidechain candidate: AC/DC controls and current-source rectifier.
    {
        bool stableAllRates = true;
        for (double fs : {44100.0, 48000.0, 88200.0, 96000.0, 192000.0}) {
            const double dt = 1.0 / fs;
            DafxSidechain lowThreshold, highThreshold, noAc;
            TimingNetwork lowNet, highNet, noAcNet;
            lowNet.setPosition(1); highNet.setPosition(1); noAcNet.setPosition(1);
            lowNet.reset(); highNet.reset(); noAcNet.reset();
            double lowV = 0.0, highV = 0.0, noAcV = 0.0;
            for (int n = 0; n < 1000; ++n) {
                lowV = lowThreshold.process(10.0, 1.0, 0.1, lowNet, dt);
                highV = highThreshold.process(10.0, 1.0, 0.9, highNet, dt);
                noAcV = noAc.process(10.0, 0.0, 0.1, noAcNet, dt);
            }
            stableAllRates = stableAllRates && std::isfinite(lowV)
                && std::isfinite(highV) && std::isfinite(noAcV)
                && lowV > highV && highV >= noAcV
                && lowThreshold.lastCurrent() > highThreshold.lastCurrent()
                && lowThreshold.lastStage3() <= 100.0;
        }
        CHECK(stableAllRates,
              "DAFx sidechain: AC/DC threshold response remains finite and ordered from 44.1 to 192 kHz");
        DafxSidechain clipTest;
        TimingNetwork clipNet;
        clipNet.setPosition(1); clipNet.reset();
        clipTest.process(1000.0, 1.0, 0.1, clipNet, 1.0 / 96000.0);
        CHECK(std::fabs(clipTest.lastStage3() - 100.0) < 1.0e-9,
              "DAFx sidechain: stage-three output clamps at the published 100 V limit");
    }

    // Published channel separation: -60 dB L/R and -40 dB V/L.
    {
        double l = 1.0, r = 0.0;
        m.applySeparation(l, r, false);
        const double lrDb = 20.0 * std::log10(std::fabs(r / l));
        l = 1.0; r = 0.0;
        m.applySeparation(l, r, true);
        const double vlDb = 20.0 * std::log10(std::fabs(r / l));
        CHECK(std::fabs(lrDb + 60.0) < 0.02 && std::fabs(vlDb + 40.0) < 0.02,
              "matrix: effective L/R and V/L separation matches manual specifications");
    }

    // --- Timing network: release behavior, 10 dB recovery times
    const double fs = 96000.0, dt = 1.0 / fs;
    std::printf("\npos | tau_est(s) | t(-10dB) s | spec release s (p.4)\n");
    double t10[7]; const char* spec[7] = {"", "0.3", "0.8", "2", "5", "2/10 auto", "0.3/10/25 auto"};
    for (int pos = 1; pos <= 6; ++pos) {
        TimingNetwork n; n.setPosition(pos); n.reset(0.0);
        for (int i = 0; i < (int)(40 * fs); ++i) n.step(1.0, dt);     // charge to steady state
        double v0 = n.voltage(); double target = v0 * std::pow(10.0, -10.0 / 20.0);
        long k = 0; while (n.voltage() > target && k < (long)(300 * fs)) { n.step(0.0, dt); ++k; }
        t10[pos] = k * dt;
        double tau = (pos == 1) ? 2e-6 / (1 / 220e3 + 1 / 68e3) : (pos == 2) ? 2e-6 / (1 / 220e3 + 1 / 470e3) : 0;
        std::printf(" %d  |  %8.3f  | %9.3f  | %s\n", pos, tau > 0 ? tau : -1.0, t10[pos], spec[pos]);
    }
    CHECK(t10[1] < t10[2] && t10[2] < t10[3] && t10[3] < t10[4], "timing: fixed positions 1<2<3<4 as in manual");
    CHECK(t10[5] > t10[4] * 0.5 && t10[6] > t10[3], "timing: positions 5,6 are slower multi-RC networks");
    // ratio of the model's 10 dB time to the manual's number for fixed positions
    double man[5] = {0, 0.3, 0.8, 2.0, 5.0};
    for (int i = 1; i <= 4; ++i) std::printf("pos %d: model/manual = %.2f\n", i, t10[i] / man[i]);

    // --- Automatic recovery (pos 5,6): release depends on how long the network was charged
    std::printf("\nAuto behaviour: time to fall 10 dB after charging for T seconds\n");
    double res[7][3]; double durs[3] = {0.02, 2.0, 40.0};
    for (int pos = 5; pos <= 6; ++pos) for (int d = 0; d < 3; ++d) {
        TimingNetwork n; n.setPosition(pos); n.reset(0.0);
        for (int i = 0; i < (int)(durs[d] * fs); ++i) n.step(1.0, dt);
        double v0 = n.voltage(), target = v0 * std::pow(10.0, -10.0 / 20.0); long k = 0;
        while (n.voltage() > target && k < (long)(300 * fs)) { n.step(0.0, dt); ++k; }
        res[pos][d] = k * dt;
        std::printf("pos %d  charge %5.2fs -> t(-10dB) = %.3f s\n", pos, durs[d], res[pos][d]);
    }
    CHECK(res[6][0] < res[6][1] && res[6][1] < res[6][2], "pos6: recovery lengthens with sustained level (automatic behaviour)");
    CHECK(res[5][0] < res[5][2], "pos5: recovery lengthens with sustained level (automatic behaviour)");
    // Calibration text round trip and override
    { Calibration a; a.k = 33.25; a.vdc = 12.5; a.zpp = 22000; Calibration b; int n = b.fromText("# comment\n" + a.toText() + "bogus=1\n");
      CHECK(n == 9 && std::fabs(b.k - 33.25) < 1e-9 && std::fabs(b.zpp - 22000) < 1e-6, "calibration: text round trip, unknown keys ignored"); }
    // External calibration file must not admit NaN, infinity, malformed or unsafe values.
    { Calibration safe; const double originalK = safe.k;
      const int applied = safe.fromText("k=nan\nvdc=9999\nrSrc=-1\nmatrixScale=0\nk=52\n");
      CHECK(applied == 1 && std::fabs(safe.k - 52.0) < 1e-12 && originalK == 51.5,
            "calibration: reject non-finite/out-of-range values and accept valid override"); }

    // Invalid timing inputs and positions must not poison the state.
    { TimingNetwork safe; safe.setPosition(99); safe.reset(std::numeric_limits<double>::quiet_NaN());
      safe.step(std::numeric_limits<double>::quiet_NaN(), dt);
      safe.step(1.0, -dt);
      CHECK(std::isfinite(safe.voltage()) && std::fabs(safe.totalDirectC() - 2e-6) < 1e-12,
            "timing: clamp invalid position and reject non-finite/invalid inputs"); }

    // NaN safety
    TimingNetwork z; z.setPosition(6); z.reset(0); for (int i = 0; i < 100000; ++i) z.step(i % 2 ? 1e3 : 0, dt);
    CHECK(std::isfinite(z.voltage()), "timing: finite after hard switching");
    std::printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails);
    return fails;
}
