#include "../Source/dsp/LimiterChannel.h"
#include <cmath>
#include <cstdio>
#include <limits>
using namespace f670;
static constexpr double kPi = 3.14159265358979323846;
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s\n", msg); ++fails; } else std::printf("ok:   %s\n", msg); } while (0)
static double dbm2dig(double dbm) { return std::pow(10.0, (dbm - 27.0) / 20.0); }   // peak digital for sine of given dBm at 600 ohm
static double steady(LimiterChannel& c, double inDbm, double secs, double fs, double f0 = 1000.0) {
    double a = dbm2dig(inDbm), peak = 0; long N = (long)(secs * fs);
    for (long n = 0; n < N; ++n) { double y = c.process(a * std::sin(2 * kPi * f0 * n / fs)); if (n > N - (long)(fs * 0.05)) peak = std::max(peak, std::fabs(y)); }
    return 20 * std::log10(peak) + 27.0;
}
int main() {
    const double fs = 96000;
    // unity: step 13 => 7 dB attenuation, net 0 dB; AC threshold 0 => no limiting (curve 1)
    LimiterChannel c; c.prepare(fs); c.setControls(13, 0.0, 3);
    double o = steady(c, 0.0, 0.5, fs); CHECK(std::fabs(o - 0.0) < 0.05, "AC threshold 0: unity straight amplifier (curve 1)");
    // factory curve 3 at AC fully CW (documented: factory = AC fully CW), time constant 3
    const double ref[][2] = { {-5,-5.0},{0,-0.1},{5,3.1},{10,4.5},{15,5.4},{20,5.9} };
    double se = 0;
    for (auto& r : ref) { LimiterChannel d; d.prepare(fs); d.setControls(13, 10.0, 3); double y = steady(d, r[0], 6.0, fs); double e = y - r[1]; se += e * e; std::printf("in %5.1f  model %6.2f  manual %6.2f\n", r[0], y, r[1]); }
    double rms = std::sqrt(se / 6); std::printf("curve3 sine RMS %.2f dB\n", rms);
    CHECK(rms < 0.8, "sample-domain loop reproduces curve 3 within 0.8 dB RMS");

    // AC threshold controls sidechain sensitivity: verify the applied gain reduction.
    {
        const double thresholds[] = { 0.0, 5.0, 10.0 };
        double reductions[3] = {};
        const double input = dbm2dig(15.0);
        for (int i = 0; i < 3; ++i) {
            LimiterChannel d;
            d.prepare(fs);
            d.setControls(13, thresholds[i], 3);
            const long count = (long) (6.0 * fs);
            for (long n = 0; n < count; ++n)
                d.process(input * std::sin(2.0 * kPi * 1000.0 * n / fs));
            reductions[i] = d.grDbNow();
        }
        CHECK(reductions[0] < 0.05 && reductions[1] > 1.0
              && reductions[2] > 8.0 && reductions[0] < reductions[1]
              && reductions[1] < reductions[2],
              "AC threshold changes measured gain reduction monotonically (0, 5, 10)");
        std::printf("threshold sweep GR: 0 -> %.2f dB, 5 -> %.2f dB, 10 -> %.2f dB\\n",
                    reductions[0], reductions[1], reductions[2]);
    }

    // attack: 20 dB step above threshold, measure time to reach 90% of final GR, position 1 vs 3
    for (int pos : {1, 3}) {
        LimiterChannel d; d.prepare(fs); d.setControls(13, 10.0, pos);
        double a = dbm2dig(15.0); long N = (long)(0.2 * fs); std::vector<double> gr(N);
        for (long n = 0; n < N; ++n) { d.process(a * std::sin(2 * kPi * 1000.0 * n / fs)); gr[n] = d.grDbNow(); }
        double fin = gr[N - 1], t90 = -1; for (long n = 0; n < N; ++n) if (gr[n] >= 0.9 * fin) { t90 = n / fs * 1000; break; }
        std::printf("pos %d: final GR %.1f dB, time to 90%% = %.2f ms (manual attack %.1f ms)\n", pos, fin, t90, pos == 1 ? 0.2 : 0.4);
    }
    // Release timing: drive near the manual's 10 dB limiting condition, then measure to 1 dB GR.
    // The manual specifies release "from 10 dB of limiting" but does not state the endpoint criterion;
    // 1 dB residual GR is recorded here as an explicit, repeatable test definition.
    const double man[5] = {0, 0.3, 0.8, 2.0, 5.0};
    for (int pos = 1; pos <= 4; ++pos) {
        LimiterChannel d; d.prepare(fs); d.setControls(13, 10.0, pos);
        const double a = dbm2dig(15.0); // curve 3 gives approximately 9.6 dB GR at +15 dBm input
        const long N = (long)(20 * fs);
        for (long n = 0; n < N; ++n)
            d.process(a * std::sin(2 * kPi * 1000.0 * n / fs));
        const double gr0 = d.grDbNow();
        const long M = (long)(60 * fs);
        double t = -1.0;
        for (long n = 0; n < M; ++n) {
            d.process(0.0);
            if (d.grDbNow() <= 1.0) { t = n / fs; break; }
        }
        std::printf("pos %d: start GR %.1f dB, time to 1 dB residual = %.2f s (manual %.1f s from 10 dB)\\n",
                    pos, gr0, t, man[pos]);
        CHECK(t >= 0.0 && std::fabs(t - man[pos]) < std::max(0.15, man[pos] * 0.10),
              "release time is calibrated to the selected 0.3/0.8/2/5 s family");
    }
    LimiterChannel z; z.prepare(fs); z.setControls(20, 10.0, 6); bool fin = true; for (int n = 0; n < 200000; ++n) { double y = z.process((n / 500) % 2 ? 0.9 : -0.9); if (!std::isfinite(y)) fin = false; }
    CHECK(fin, "finite output under hard square-wave input at maximum drive");

    // DC threshold trim: raising the detector's DC offset must reduce sensitivity.
    {
        LimiterChannel lowDc, highDc;
        lowDc.prepare(fs); highDc.prepare(fs);
        lowDc.setControls(13, 10.0, 3); highDc.setControls(13, 10.0, 3);
        lowDc.setSidechainControls(0.0, 0.0);
        highDc.setSidechainControls(10.0, 0.0);
        const double a = dbm2dig(15.0);
        for (int n = 0; n < (int)(3.0 * fs); ++n) {
            const double x = a * std::sin(2.0 * kPi * 1000.0 * n / fs);
            lowDc.process(x); highDc.process(x);
        }
        CHECK(lowDc.grDbNow() > highDc.grDbNow() + 0.25,
              "DC threshold trim changes detector bias and applied gain reduction");
    }

    // Sidechain high-pass must change detector response without filtering the audible path.
    {
        LimiterChannel unfiltered, filtered;
        unfiltered.prepare(fs); filtered.prepare(fs);
        unfiltered.setControls(13, 10.0, 3); filtered.setControls(13, 10.0, 3);
        unfiltered.setSidechainControls(5.0, 0.0);
        filtered.setSidechainControls(5.0, 220.0);
        const double a = dbm2dig(15.0);
        double outUnfiltered = 0.0, outFiltered = 0.0;
        for (int n = 0; n < (int)(3.0 * fs); ++n) {
            const double x = a * std::sin(2.0 * kPi * 60.0 * n / fs);
            outUnfiltered = unfiltered.process(x);
            outFiltered = filtered.process(x);
        }
        CHECK(filtered.grDbNow() < unfiltered.grDbNow() - 0.5,
              "SC high-pass attenuates low-frequency detector drive");
        CHECK(std::isfinite(outUnfiltered) && std::isfinite(outFiltered),
              "SC high-pass keeps audio output finite");
    }

    // Meter ballistics follow real applied GR, with fast attack and slower release.
    {
        LimiterChannel meter; meter.prepare(fs); meter.setControls(13, 10.0, 1);
        const double a = dbm2dig(15.0);
        for (int n = 0; n < (int)(0.5 * fs); ++n)
            meter.process(a * std::sin(2.0 * kPi * 1000.0 * n / fs));
        const double held = meter.grDbMeter();
        for (int n = 0; n < (int)(3.0 * fs); ++n) meter.process(0.0);
        const double released = meter.grDbMeter();
        CHECK(held > 3.0 && std::isfinite(held) && released < held && released < 0.5,
              "GR meter follows applied compression and returns smoothly to zero after signal stops");
    }

    // Invalid host samples must not poison limiter state or escape as NaN/Inf.
    {
        LimiterChannel invalid;
        invalid.prepare(fs);
        invalid.setControls(13, 0.0, 3);
        const double nanOut = invalid.process(std::numeric_limits<double>::quiet_NaN());
        const double infOut = invalid.process(std::numeric_limits<double>::infinity());
        const double recovery = invalid.process(0.1);
        CHECK(std::isfinite(nanOut) && std::isfinite(infOut) && std::isfinite(recovery),
              "NaN/Inf input samples are sanitized and limiter recovers");
    }

    // Front-panel gain changes are smoothed to avoid zipper steps when the input attenuator moves.
    {
        LimiterChannel ramp;
        ramp.prepare(fs);
        ramp.setControls(13, 0.0, 3); // unity net gain, no limiting
        for (int n = 0; n < 2000; ++n) ramp.process(0.1);
        ramp.setControls(20, 0.0, 3); // +7 dB target change
        double previous = ramp.process(0.1), maxStep = 0.0;
        for (int n = 0; n < 1000; ++n) {
            const double current = ramp.process(0.1);
            maxStep = std::max(maxStep, std::fabs(current - previous));
            previous = current;
        }
        CHECK(maxStep < 0.005 && previous > 0.20,
              "front-panel input gain: 5 ms smoothing avoids a hard sample discontinuity and reaches target");
    }

    // Sample-rate smoke test. This checks finite state/output, not sonic equivalence or aliasing.
    bool allRatesFinite = true;
    for (double rate : { 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 }) {
        LimiterChannel d; d.prepare(rate); d.setControls(13, 10.0, 3);
        const int count = static_cast<int>(0.1 * rate);
        for (int n = 0; n < count; ++n) {
            const double x = 0.95 * std::sin(2.0 * kPi * 997.0 * n / rate);
            if (!std::isfinite(d.process(x)) || !std::isfinite(d.controlVoltage()) || !std::isfinite(d.grDbNow()))
                allRatesFinite = false;
        }
    }
    CHECK(allRatesFinite, "finite limiter state/output at 44.1, 48, 88.2, 96 and 192 kHz");
    // Front-panel ZERO trim must alter the legacy gain law through its effective bias shift.
    {
        LimiterChannel nominal, moreNegative;
        nominal.prepare(48000.0);
        moreNegative.prepare(48000.0);
        nominal.setControls(13, 10.0, 3);
        moreNegative.setControls(13, 10.0, 3);
        nominal.setZeroBiasPosition(DafxBiasNetwork::nominalZeroPosition);
        moreNegative.setZeroBiasPosition(1.0);
        double sumNominal = 0.0, sumShifted = 0.0;
        const int total = 48000, measureFrom = 43200;
        for (int n = 0; n < total; ++n) {
            const double x = 0.1 * std::sin(2.0 * kPi * 997.0 * n / 48000.0);
            const double y0 = nominal.process(x);
            const double y1 = moreNegative.process(x);
            if (n >= measureFrom) { sumNominal += y0 * y0; sumShifted += y1 * y1; }
        }
        const double rmsNominal = std::sqrt(sumNominal / (total - measureFrom));
        const double rmsShifted = std::sqrt(sumShifted / (total - measureFrom));
        CHECK(std::isfinite(rmsNominal) && std::isfinite(rmsShifted) && rmsShifted < rmsNominal,
              "ZERO trim: more-negative grid-bias position reduces gain in legacy model");
    }

    std::printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails); return fails;
}
