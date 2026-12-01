#include "../Source/dsp/StereoMatrix.h"
#include "../Source/dsp/TimingNetwork.h"
#include "../Source/dsp/PushPullStage.h"
#include "../Source/dsp/Calibration.h"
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

    // --- Timing network: release from 10 dB gain reduction to 1 dB.
    // The manual specifies release "from 10 dB of limiting"; 1 dB is the explicit
    // project endpoint convention. Convert CV to GR through the static tube-stage law.
    const double fs = 96000.0, dt = 1.0 / fs;
    PushPullStage timingStage; timingStage.zpp = 20000.0;
    const auto cvForGr = [&timingStage](double targetGr) {
        double lo = 0.0, hi = 160.0;
        for (int i = 0; i < 64; ++i) {
            const double mid = 0.5 * (lo + hi);
            if (timingStage.grDb(mid) > targetGr) hi = mid; else lo = mid;
        }
        return 0.5 * (lo + hi);
    };
    const double cv10 = cvForGr(10.0);
    const double man[5] = {0, 0.3, 0.8, 2.0, 5.0};
    double releaseTo1dB[5] = {};
    std::printf("\npos | GR start | time to 1 dB GR | manual release (s)\n");
    for (int pos = 1; pos <= 4; ++pos) {
        TimingNetwork n; n.setPosition(pos); n.reset(cv10);
        long k = 0;
        while (timingStage.grDb(n.voltage()) > 1.0 && k < (long)(30 * fs)) {
            n.step(0.0, dt);
            ++k;
        }
        releaseTo1dB[pos] = k * dt;
        std::printf(" %d  |  %7.2f  | %15.3f  | %8.2f\n",
                    pos, timingStage.grDb(cv10), releaseTo1dB[pos], man[pos]);
        CHECK(releaseTo1dB[pos] >= man[pos] * 0.5 && releaseTo1dB[pos] <= man[pos] * 1.6,
              "timing: 10 dB to 1 dB recovery is within broad manual-time tolerance");
    }
    CHECK(releaseTo1dB[1] < releaseTo1dB[2] && releaseTo1dB[2] < releaseTo1dB[3]
          && releaseTo1dB[3] < releaseTo1dB[4],
          "timing: fixed positions 1<2<3<4 as in manual");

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
    { Calibration a; a.k = 33.25; a.vdc = 12.5; a.zpp = 22000;
      a.tubePathEnabled = 1.0; a.tubeGridDrive = 2.8; a.tubeOutputScale = 350.0; a.tubeK = 60.0; a.tubeVdc = 79.0;
      Calibration b; int n = b.fromText("# comment\n" + a.toText() + "bogus=1\n");
      CHECK(n == 14 && std::fabs(b.k - 33.25) < 1e-9 && std::fabs(b.zpp - 22000) < 1e-6
            && b.tubePathEnabled == 1.0 && std::fabs(b.tubeGridDrive - 2.8) < 1e-9
            && std::fabs(b.tubeOutputScale - 350.0) < 1e-9 && std::fabs(b.tubeK - 60.0) < 1e-9
            && std::fabs(b.tubeVdc - 79.0) < 1e-9,
            "calibration: legacy and experimental tube-path values round-trip; unknown keys ignored"); }
    // External calibration file must not admit NaN, infinity, malformed or unsafe values.
    { Calibration safe; const double originalK = safe.k;
      const int applied = safe.fromText("k=nan\nvdc=9999\nrSrc=-1\nmatrixScale=0\ntubePathEnabled=2\ntubeGridDrive=-1\nk=52\n");
      CHECK(applied == 1 && std::fabs(safe.k - 52.0) < 1e-12 && originalK == 51.5
            && safe.tubePathEnabled == 0.0 && std::fabs(safe.tubeGridDrive - 38.7298) < 1e-9,
            "calibration: reject non-finite/out-of-range legacy and tube-path values"); }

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
