#include "../Source/dsp/LimiterChannel.h"
#include <cstdio>
#include <complex>
#include <vector>
#include <utility>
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
    // Attack: measure time to 90% of final GR for every selector position.
    const double attackManualMs[7] = {0.0, 0.2, 0.2, 0.4, 0.4, 0.4, 0.2};
    for (int pos = 1; pos <= 6; ++pos) {
        LimiterChannel d; d.prepare(fs); d.setControls(13, 10.0, pos);
        const double a = dbm2dig(15.0);
        const long N = (long)(0.2 * fs);
        std::vector<double> gr(static_cast<std::size_t>(N));
        for (long n = 0; n < N; ++n) {
            d.process(a * std::sin(2 * kPi * 1000.0 * n / fs));
            gr[static_cast<std::size_t>(n)] = d.grDbNow();
        }
        const double fin = gr.back();
        double t90 = -1.0;
        for (long n = 0; n < N; ++n)
            if (gr[static_cast<std::size_t>(n)] >= 0.9 * fin) { t90 = n / fs * 1000.0; break; }
        std::printf("pos %d: final GR %.1f dB, time to 90%% = %.2f ms (manual attack %.1f ms)\\n",
                    pos, fin, t90, attackManualMs[pos]);
    }
    // Manual p.4 specifies release time "from 10 dB of limiting".
    // Use +15 dBm input (approximately 10 dB GR on curve 3), then time recovery to 1 dB GR.
    const double man[5] = {0, 0.3, 0.8, 2.0, 5.0};
    for (int pos = 1; pos <= 4; ++pos) {
        LimiterChannel d; d.prepare(fs); d.setControls(13, 10.0, pos);
        const double a = dbm2dig(15.0);
        const long N = (long)(20 * fs);
        for (long n = 0; n < N; ++n)
            d.process(a * std::sin(2 * kPi * 1000.0 * n / fs));
        const double gr0 = d.grDbNow();
        const long M = (long)(15 * fs);
        double t = -1.0;
        for (long n = 0; n < M; ++n) {
            d.process(0.0);
            if (d.grDbNow() <= 1.0) { t = n / fs; break; }
        }
        std::printf("pos %d: GR before release %.1f dB, time to 1 dB GR %.2f s (manual %.1f s from 10 dB)\\n",
                    pos, gr0, t, man[pos]);
        CHECK(gr0 >= 8.0 && gr0 <= 12.0 && t >= man[pos] * 0.5 && t <= man[pos] * 1.6,
              "release test: start near 10 dB GR and recover to 1 dB within +/- a broad 60% tolerance");
    }
    // Runtime AC-threshold changes are smoothed over 5 ms, not stepped in one sample.
    {
        LimiterChannel d; d.prepare(fs); d.setControls(13, 0.0, 3);
        const double a = dbm2dig(20.0);
        for (int n = 0; n < (int)(0.1 * fs); ++n)
            d.process(a * std::sin(2 * kPi * 1000.0 * n / fs));
        d.setControls(13, 10.0, 3);
        double early = 0.0, late = 0.0;
        for (int n = 0; n < (int)(0.1 * fs); ++n) {
            d.process(a * std::sin(2 * kPi * 1000.0 * n / fs));
            if (n == (int)(0.001 * fs)) early = d.grDbNow();
            if (n == (int)(0.099 * fs)) late = d.grDbNow();
        }
        CHECK(late > early && late > 1.0, "AC threshold parameter changes ramp smoothly into compression");
    }

    // BALANCE trim is routed through LimiterChannel into the differential 6386 gain law.
    {
        LimiterChannel bankA, bankB;
        bankA.prepare(fs); bankB.prepare(fs);
        bankA.setControls(13, 10.0, 3, -50.0);
        bankB.setControls(13, 10.0, 3,  50.0);
        const double a = dbm2dig(20.0);
        double peakA = 0.0, peakB = 0.0;
        for (int n = 0; n < (int)(6.0 * fs); ++n) {
            const double x = a * std::sin(2 * kPi * 1000.0 * n / fs);
            const double ya = bankA.process(x), yb = bankB.process(x);
            if (n > (int)(5.95 * fs)) {
                peakA = std::max(peakA, std::fabs(ya));
                peakB = std::max(peakB, std::fabs(yb));
            }
        }
        LimiterChannel centre; centre.prepare(fs); centre.setControls(13, 10.0, 3, 0.0);
        double peakCentre = 0.0;
        for (int n = 0; n < (int)(6.0 * fs); ++n) {
            const double x = a * std::sin(2 * kPi * 1000.0 * n / fs);
            const double y = centre.process(x);
            if (n > (int)(5.95 * fs)) peakCentre = std::max(peakCentre, std::fabs(y));
        }
        CHECK(std::isfinite(peakA) && std::isfinite(peakB) && std::isfinite(peakCentre)
              && std::fabs(peakA - peakCentre) > 1e-8
              && std::fabs(peakB - peakCentre) > 1e-8
              && std::fabs(peakA - peakB) < 1e-7,
              "BALANCE trim magnitude changes limiter gain; opposite trim directions are symmetric in this static model");
    }

    // Opt-in instantaneous 6386 path is integrated into LimiterChannel via calibration.cfg.
    {
        Calibration tubeCal;
        tubeCal.tubePathEnabled = 1.0;
        tubeCal.zpp = 20000.0; // HS-52 20 kΩ CT primary hypothesis
        LimiterChannel tube; tube.prepare(fs, tubeCal); tube.setControls(13, 10.0, 3, 0.0);
        const double a = dbm2dig(20.0);
        double peak = 0.0;
        bool tubeFinite = true;
        for (int n = 0; n < (int)(0.25 * fs); ++n) {
            const double x = a * std::sin(2.0 * kPi * 1000.0 * n / fs);
            const double y = tube.process(x);
            peak = std::max(peak, std::fabs(y));
            if (!std::isfinite(y) || !std::isfinite(tube.controlVoltage()))
                tubeFinite = false;
        }
        tubeFinite = tubeFinite && std::isfinite(tube.grDbNow());
        CHECK(tubeFinite && peak > 1e-5 && tube.controlVoltage() > 0.1,
              "opt-in tube path: finite nonlinear output and active output-feedback control voltage");
    }

    // Verify BALANCE-generated H2 through the integrated limiter path, including its DC blocker.
    {
        constexpr int fftN = 8192;
        constexpr double tone = 750.0, peakIn = 0.1;
        const int warmSamples = static_cast<int>(fs * 1.0);
        const auto measureHarmonics = [&](double trim) {
            Calibration tubeCal; tubeCal.tubePathEnabled = 1.0;
            LimiterChannel tube; tube.prepare(fs, tubeCal); tube.setControls(13, 0.0, 3, trim);
            for (int n = 0; n < warmSamples; ++n)
                tube.process(peakIn * std::sin(2.0 * kPi * tone * n / fs));
            std::vector<double> samples(fftN);
            for (int n = 0; n < fftN; ++n)
                samples[static_cast<std::size_t>(n)] =
                    tube.process(peakIn * std::sin(2.0 * kPi * tone * (warmSamples + n) / fs));
            const auto amplitude = [&](int harmonic) {
                std::complex<double> sum(0.0, 0.0);
                for (int n = 0; n < fftN; ++n) {
                    const double phase = -2.0 * kPi * tone * harmonic * n / fs;
                    sum += samples[static_cast<std::size_t>(n)]
                         * std::complex<double>(std::cos(phase), std::sin(phase));
                }
                return 2.0 * std::abs(sum) / fftN;
            };
            return std::pair<double, double>{ amplitude(1), amplitude(2) };
        };
        const auto balanced = measureHarmonics(0.0);
        const auto unbalanced = measureHarmonics(50.0);
        CHECK(balanced.first > 1e-5 && balanced.second < balanced.first * 1e-6
              && unbalanced.second > unbalanced.first * 1e-4,
              "integrated tube path: balanced H2 cancels and BALANCE trim generates measurable H2");
    }

    // BALANCE automation must not create a sample discontinuity in the tube path.
    {
        Calibration tubeCal; tubeCal.tubePathEnabled = 1.0;
        LimiterChannel tube; tube.prepare(fs, tubeCal); tube.setControls(13, 0.0, 3, 0.0);
        const double peakIn = 0.1;
        double previous = 0.0, stableMaxStep = 0.0, transitionMaxStep = 0.0;
        const int stableSamples = static_cast<int>(0.1 * fs);
        for (int n = 0; n < stableSamples; ++n) {
            const double y = tube.process(peakIn * std::sin(2.0 * kPi * 750.0 * n / fs));
            if (n > 1000) stableMaxStep = std::max(stableMaxStep, std::fabs(y - previous));
            previous = y;
        }
        tube.setControls(13, 0.0, 3, 50.0);
        for (int n = 0; n < stableSamples; ++n) {
            const double phaseSample = stableSamples + n;
            const double y = tube.process(peakIn * std::sin(2.0 * kPi * 750.0 * phaseSample / fs));
            transitionMaxStep = std::max(transitionMaxStep, std::fabs(y - previous));
            previous = y;
        }
        CHECK(stableMaxStep > 1e-5 && transitionMaxStep < stableMaxStep * 2.0,
              "BALANCE automation: 5 ms smoothing avoids a large sample discontinuity");
    }

    // The output transformer blocks DC; the experimental path has a 5 Hz safety blocker.
    {
        Calibration tubeCal; tubeCal.tubePathEnabled = 1.0;
        LimiterChannel tube; tube.prepare(fs, tubeCal); tube.setControls(13, 0.0, 3, 50.0);
        double first = 0.0, last = 0.0;
        for (int n = 0; n < (int)(0.5 * fs); ++n) {
            const double y = tube.process(0.0);
            if (n == 0) first = y;
            last = y;
        }
        CHECK(std::fabs(first) > 1e-5 && std::fabs(last) < 1e-4,
              "opt-in tube path: BALANCE idle-current offset is rejected as DC at the output");
    }

    LimiterChannel z; z.prepare(fs); z.setControls(20, 10.0, 6); bool fin = true; for (int n = 0; n < 200000; ++n) { double y = z.process((n / 500) % 2 ? 0.9 : -0.9); if (!std::isfinite(y)) fin = false; }
    CHECK(fin, "finite output under hard square-wave input at maximum drive");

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
    std::printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails); return fails;
}
