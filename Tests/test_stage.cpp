#include "../Source/dsp/PushPullStage.h"
#include "../Source/dsp/Tube6386Published.h"
#include "../Source/dsp/PushPullAudioStage.h"
#include <cstdio>
#include <limits>
#include <complex>
#include <vector>
using namespace f670;
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s\n", msg); ++fails; } else std::printf("ok:   %s\n", msg); } while (0)
static double amp(double dbm) { return std::sqrt(2.0 * 1e-3 * std::pow(10.0, dbm / 10.0) * 600.0); }

struct Table { std::vector<double> g; double dv; };
static Table makeTable(const PushPullStage& s, double vmax, int n) {
    Table t; t.dv = vmax / (n - 1); for (int i = 0; i < n; ++i) t.g.push_back(std::min(s.grDb(i * t.dv), 80.0)); return t;
}
static double lookup(const Table& t, double v) {
    double x = v / t.dv; if (x <= 0) return t.g[0]; size_t i = (size_t)x; if (i + 1 >= t.g.size()) return t.g.back();
    double f = x - i; return t.g[i] * (1 - f) + t.g[i + 1] * f;
}
// static feedback law: CV = max(0, k*A(out) - Vdc); out = in - GR(CV)
static double outDbm(const Table& t, double in, double k, double vdc) {
    double lo = in - 80, hi = in + 1;
    for (int it = 0; it < 80; ++it) { double o = 0.5 * (lo + hi); double f = o - (in - lookup(t, std::max(0.0, k * amp(o) - vdc))); (f > 0 ? hi : lo) = o; }
    return 0.5 * (lo + hi);
}
int main() {
    // 1. Tube fit vs reissue datasheet points
    double vg0 = -9.6e-3 * 200.0;
    double ip = Tube6386::ip(100, vg0), gm = Tube6386::gm(100, vg0), rp = 1.0 / Tube6386::gp(100, vg0), gm16 = Tube6386::gm(100, -16);
    std::printf("tube @100V: Ip %.2f mA gm %.0f uS rp %.0f ohm mu %.1f gm(-16V) %.0f uS\n", ip * 1e3, gm * 1e6, rp, gm * rp, gm16 * 1e6);
    CHECK(std::fabs(ip - 9.6e-3) / 9.6e-3 < 0.15, "tube: Ip within 15% of reissue typical");
    CHECK(std::fabs(gm - 4000e-6) / 4000e-6 < 0.05, "tube: gm within 5%");
    CHECK(std::fabs(rp - 4250) / 4250 < 0.10, "tube: rp within 10%");
    CHECK(std::fabs(gm16 - 100e-6) / 100e-6 < 0.10, "tube: gm at -16 V within 10% (remote cutoff)");
    // 1b. Independent published 6386 model (Raffensperger DAFx-12 Eq. 1 / Table 1).
    const double geIp = Tube6386Published::ip(100.0, -1.92);
    const double geGmCutoff = Tube6386Published::gm(100.0, -16.0);
    bool geMonotonic = true;
    double gePrev = 1.0e9;
    for (int i = 0; i <= 700; ++i) {
        const double vg = -0.1 * i;
        const double current = Tube6386Published::ip(100.0, vg);
        if (!std::isfinite(current) || current > gePrev + 1e-12) geMonotonic = false;
        gePrev = current;
    }
    CHECK(std::fabs(geIp - 9.6e-3) / 9.6e-3 < 0.15,
          "published GE-curve fit: 100 V / -1.92 V current within 15% of GE typical point");
    CHECK(std::fabs(geGmCutoff - 100e-6) / 100e-6 < 0.20,
          "published GE-curve fit: remote-cutoff gm at -16 V within 20% of GE typical point");
    CHECK(geMonotonic && Tube6386Published::ip(100.0, -70.0) < Tube6386Published::ip(100.0, -40.0),
          "published GE-curve fit: current decreases smoothly toward remote cutoff");
    CHECK(Tube6386Published::ip(0.0, -5.0) == 0.0
          && Tube6386Published::ip(100.0, std::numeric_limits<double>::quiet_NaN()) == 0.0
          && std::isfinite(Tube6386Published::ip(400.0, -70.0)),
          "published GE-curve fit: invalid inputs and extreme operating points remain finite");

    // 1c. Warm and validate the interpolated tube-current table before the audio-core tests.
    Tube6386Published::prepareLookup();
    double maxLookupRelError = 0.0, maxGmRelError = 0.0, maxGpRelError = 0.0;
    for (int vi = 0; vi <= 40; ++vi) {
        const double vp = 100.0 + 5.0 * vi;
        for (int gi = 0; gi <= 65; ++gi) {
            const double vg = -65.0 + gi;
            const double exact = Tube6386Published::ip(vp + 0.37, vg + 0.13);
            const double fast = Tube6386Published::ipFast(vp + 0.37, vg + 0.13);
            maxLookupRelError = std::max(maxLookupRelError,
                std::fabs(fast - exact) / std::max(exact, 1.0e-12));
            double currentFast = 0.0, gmFast = 0.0, gpFast = 0.0;
            Tube6386Published::ipGmGpFast(vp + 0.37, vg + 0.13, currentFast, gmFast, gpFast);
            const double gmExact = Tube6386Published::gm(vp + 0.37, vg + 0.13);
            const double gpExact = Tube6386Published::gp(vp + 0.37, vg + 0.13);
            maxGmRelError = std::max(maxGmRelError,
                std::fabs(gmFast - gmExact) / std::max(std::fabs(gmExact), 1.0e-12));
            maxGpRelError = std::max(maxGpRelError,
                std::fabs(gpFast - gpExact) / std::max(std::fabs(gpExact), 1.0e-12));
        }
    }
    std::printf("6386 lookup maximum relative error %.4f%%\\n", maxLookupRelError * 100.0);
    CHECK(maxLookupRelError < 0.002,
          "published 6386 lookup: current interpolation error stays below 0.2%");
    CHECK(maxGmRelError < 0.005 && maxGpRelError < 0.01,
          "published 6386 lookup: gm/gp derivatives stay within 0.5%/1%");

    // 1d. Instantaneous differential tube-bank core: balanced symmetry and BALANCE-generated H2.
    {
        PushPullAudioStage audioStage;
        audioStage.prepare();
        // Synthetic 10 kΩ plate-to-plate load-line fixture; not a claimed T102 value.
        audioStage.plateToPlateLoadOhms = 10000.0;
        CHECK(std::fabs(audioStage.processGridVolts(0.0, 0.0, 0.0)) < 1e-10,
              "push-pull audio core: balanced banks null at zero signal");
        CHECK(std::fabs(audioStage.processGridVolts(0.0, 0.0, 50.0)) > 1e-7,
              "push-pull audio core: BALANCE creates a real idle-current differential");

        constexpr int N = 4096;
        constexpr double fs = 48000.0, f0 = 750.0, inputPeak = 2.0;
        const auto harmonic = [&](double trim, int h, double drivePeak) {
            std::complex<double> sum(0.0, 0.0);
            for (int n = 0; n < N; ++n) {
                const double x = drivePeak * std::sin(2.0 * 3.14159265358979323846 * f0 * n / fs);
                const double y = audioStage.processGridVolts(x, 0.0, trim);
                const double phase = -2.0 * 3.14159265358979323846 * h * f0 * n / fs;
                sum += y * std::complex<double>(std::cos(phase), std::sin(phase));
            }
            return 2.0 * std::abs(sum) / N;
        };
        const double h1Balanced = harmonic(0.0, 1, inputPeak);
        const double h2Balanced = harmonic(0.0, 2, inputPeak);
        const double h1Unbalanced = harmonic(50.0, 1, inputPeak);
        const double h2Unbalanced = harmonic(50.0, 2, inputPeak);
        const double h3At2V = harmonic(0.0, 3, 2.0);
        const double h3At10V = harmonic(0.0, 3, 10.0);
        std::printf("tube-bank core H2/H1: balanced %.2f dBc, BALANCE +50 %.2f dBc\n",
                    20.0 * std::log10(std::max(h2Balanced / std::max(h1Balanced, 1e-30), 1e-30)),
                    20.0 * std::log10(std::max(h2Unbalanced / std::max(h1Unbalanced, 1e-30), 1e-30)));
        CHECK(h1Balanced > 1e-8 && h2Balanced < h1Balanced * 1e-6,
              "push-pull audio core: balanced differential pair cancels even harmonics");
        CHECK(h1Unbalanced > 1e-8 && h2Unbalanced > h1Unbalanced * 1e-4,
              "push-pull audio core: BALANCE imbalance generates measurable second harmonic");
        CHECK(h3At10V > h3At2V * 5.0,
              "push-pull audio core: odd-order distortion increases with tube drive");
    }

    // 1e. Closed-loop static curve-3 calibration using the instantaneous tube-bank core.
    // The 20 kΩ plate load is inferred from the Triad HS-52 20 kΩ CT primary; outputScale absorbs
    // unmodelled transformer ratio/loss and is not a factory transformer specification.
    {
        PushPullAudioStage tubePath;
        tubePath.prepare();
        tubePath.plateToPlateLoadOhms = 20000.0;
        constexpr double gridDrive = 38.7298;   // 24.524 * sqrt(30k/600) * 10^(-7/20) / 2
        constexpr double outputScale = 30.3778; // calibrated digital peak per differential ampere
        constexpr double sidechainK = 61.7957;   // fitted to manual curve 3
        constexpr double sidechainVdc = 79.5012; // fitted to manual curve 3
        const double tubeRef[][2] = { {-5,-5.0},{0,-0.1},{2,1.6},{3,2.3},{5,3.1},{7.5,3.9},{10,4.5},{12.5,5.0},{15,5.4},{17.5,5.7},{20,5.9},{24,6.0} };
        const double vOut27 = std::sqrt(2.0e-3 * std::pow(10.0, 27.0 / 10.0) * 600.0);
        double seTube = 0.0;
        for (const auto& point : tubeRef) {
            const double inputPeak = std::pow(10.0, (point[0] - 27.0) / 20.0);
            const double gridPeak = inputPeak * gridDrive;
            double lo = 0.0, hi = 160.0;
            for (int it = 0; it < 40; ++it) {
                const double vc = 0.5 * (lo + hi);
                const double outputPeak = std::fabs(tubePath.processGridVolts(gridPeak, vc, 0.0)) * outputScale;
                const double targetVc = std::max(0.0, sidechainK * outputPeak * vOut27 - sidechainVdc);
                if (vc > targetVc) hi = vc; else lo = vc;
            }
            const double vc = 0.5 * (lo + hi);
            const double outputPeak = std::fabs(tubePath.processGridVolts(gridPeak, vc, 0.0)) * outputScale;
            const double outputDbm = 20.0 * std::log10(std::max(outputPeak, 1.0e-20)) + 27.0;
            const double error = outputDbm - point[1];
            seTube += error * error;
        }
        const double tubeCurveRms = std::sqrt(seTube / 12.0);
        std::printf("instantaneous 6386 loop curve-3 RMS %.3f dB\\n", tubeCurveRms);
        CHECK(tubeCurveRms < 0.25,
              "instantaneous 6386 differential path: static feedback curve 3 within 0.25 dB RMS");
    }

    // 2. Operating point sanity
    PushPullStage s; auto o = s.operatingPoint(0);
    std::printf("op: Ip_side %.1f mA Vp %.0f V Vg %.1f V, plate dissipation/section %.2f W\n", o.ipSide * 1e3, o.vp, o.vg, o.vp * o.ipSide / 4);
    CHECK(o.vp * o.ipSide / 4 < 1.6, "stage: section dissipation at idle is below ~1.5 W");
    // 3. GR monotonic and finite
    bool mono = true; double prev = -1; for (int i = 0; i <= 400; ++i) { double g = s.grDb(i * 0.25); if (!std::isfinite(g) || g < prev - 1e-9) mono = false; prev = g; }
    CHECK(mono, "stage: gain reduction increases monotonically with control voltage");
    std::printf("GR at Vcv 10,20,30,40 V: %.1f %.1f %.1f %.1f dB\n", s.grDb(10), s.grDb(20), s.grDb(30), s.grDb(40));
    // 4. Closed loop vs manual curve 3 (digitized by eye, +-0.3 dB), k and Vdc fitted offline
    Table t = makeTable(s, 160, 641);
    const double k = 51.5, vdc = 68.5;
    const double ref[][2] = { {-5,-5.0},{0,-0.1},{2,1.6},{3,2.3},{5,3.1},{7.5,3.9},{10,4.5},{12.5,5.0},{15,5.4},{17.5,5.7},{20,5.9},{24,6.0} };
    double se = 0, mx = 0; for (auto& r : ref) { double y = outDbm(t, r[0], k, vdc); double e = y - r[1]; se += e * e; mx = std::max(mx, std::fabs(e)); std::printf("in %5.1f  model %6.2f  manual %6.2f\n", r[0], y, r[1]); }
    double rms = std::sqrt(se / 12);
    std::printf("curve3 RMS %.2f dB, max %.2f dB\n", rms, mx);
    CHECK(rms < 0.35, "loop: factory curve 3 reproduced within 0.35 dB RMS (CALIBRATED, 2 free parameters)");
    CHECK(std::fabs(outDbm(t, -10, k, vdc) + 10) < 0.05, "loop: below threshold the stage is unity (curve 1)");
    // 4b. The front-panel BALANCE trim must affect the modeled differential audio gain law.
    const double grBalanced = s.grDb(30.0, 0.0);
    const double grTrimA = s.grDb(30.0, -50.0);
    const double grTrimB = s.grDb(30.0, 50.0);
    CHECK(std::isfinite(grTrimA) && std::isfinite(grTrimB)
          && std::fabs(grTrimA - grBalanced) > 1e-6
          && std::fabs(grTrimB - grBalanced) > 1e-6
          && std::fabs(grTrimA - grTrimB) < 1e-9,
          "stage: BALANCE magnitude changes differential gain; polarity is symmetric in this static model");
    CHECK(std::fabs(s.grDb(0.0, -50.0)) < 1e-9
          && std::fabs(s.grDb(0.0, 50.0)) < 1e-9
          && std::isfinite(grBalanced),
          "stage: each BALANCE setting is independently normalised at zero limiting");

    // 5. Meter source falls with control voltage
    CHECK(s.meterCurrentSide(30) < s.meterCurrentSide(0), "meter: side plate current decreases as control voltage rises");
    PushPullStage meterModel;
    CHECK(std::fabs(meterModel.meterCurrentZero(0.0)) < 1e-12,
          "meter: ZERO position reads zero when the two plate-current banks are balanced");
    meterModel.balanceOhms = 25.0;
    const double bankA = meterModel.meterCurrentSide(0.0, 0);
    const double bankB = meterModel.meterCurrentSide(0.0, 1);
    CHECK(std::fabs(bankA - bankB) > 1e-6,
          "meter: internal BALANCE trim produces different readings in the two BAL positions");
    CHECK(std::fabs(meterModel.meterCurrentZero(0.0) - (bankA - bankB)) < 1e-12,
          "meter: ZERO position reads the differential between the two plate-current banks");
    CHECK(std::fabs(meterModel.meterReading(0.0, 0) - 1.0) < 1e-12
          && std::fabs(meterModel.meterReading(0.0, 1) - meterModel.meterCurrentZero(0.0) / meterModel.meterCurrentSide(0.0, 0)) < 1e-12
          && std::fabs(meterModel.meterReading(0.0, 2) - bankB / meterModel.meterCurrentSide(0.0, 0)) < 1e-12,
          "meter: BAL/ZERO/BAL selector returns the correct normalised bank readings");
    CHECK(std::fabs(meterModel.meterReading(0.0, 1, 0.1) - (meterModel.meterCurrentZero(0.0) / meterModel.meterCurrentSide(0.0, 0) - 0.1)) < 1e-12,
          "meter: internal ZERO trim nulls the differential reading");
    std::printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails); return fails;
}
