#include "../Source/dsp/DafxSignalStage.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <vector>

using namespace f670;
static constexpr double kPi = 3.14159265358979323846;
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s\n", msg); ++fails; } else std::printf("ok:   %s\n", msg); } while (0)

struct Harmonics
{
    double h1 = 0.0;
    double h2 = 0.0;
    double peak = 0.0;
    int converged = 0;
    int samples = 0;
};

static Harmonics measure(DafxSignalStageConfig config, double balancePosition,
                         double zeroPosition = DafxBiasNetwork::nominalZeroPosition)
{
    constexpr double fs = 96000.0;
    constexpr double tone = 750.0;
    constexpr double inputPeakVolts = 0.1;
    constexpr int warmSamples = 24576; // 256 ms, exactly 192 cycles at 750 Hz
    constexpr int fftN = 4096;         // exactly 32 cycles at 750 Hz

    DafxSignalStage stage(config);
    Harmonics result;
    if (!stage.prepare(fs)) return result;

    for (int n = 0; n < warmSamples; ++n)
    {
        const double x = inputPeakVolts * std::sin(2.0 * kPi * tone * n / fs);
        const auto y = stage.process(x, 0.0, zeroPosition, balancePosition);
        if (y.finite && y.pushConverged && y.pullConverged) ++result.converged;
        ++result.samples;
    }

    std::vector<double> samples(static_cast<std::size_t>(fftN));
    for (int n = 0; n < fftN; ++n)
    {
        const int phaseSample = warmSamples + n;
        const double x = inputPeakVolts * std::sin(2.0 * kPi * tone * phaseSample / fs);
        const auto y = stage.process(x, 0.0, zeroPosition, balancePosition);
        if (y.finite && y.pushConverged && y.pullConverged) ++result.converged;
        ++result.samples;
        samples[static_cast<std::size_t>(n)] = y.outputVolts;
        result.peak = std::max(result.peak, std::fabs(y.outputVolts));
    }

    const auto amplitude = [&](int harmonic)
    {
        std::complex<double> sum(0.0, 0.0);
        for (int n = 0; n < fftN; ++n)
        {
            const double phase = -2.0 * kPi * tone * harmonic * n / fs;
            sum += samples[static_cast<std::size_t>(n)]
                 * std::complex<double>(std::cos(phase), std::sin(phase));
        }
        return 2.0 * std::abs(sum) / fftN;
    };
    result.h1 = amplitude(1);
    result.h2 = amplitude(2);
    return result;
}

int main()
{
    const auto config = DafxSignalStageConfig::originalIronHypothesis();

    // WDF signal stage must prepare at all common DAW rates without allocation
    // or invalid port resistances during the audio callback.
    bool ratesPrepare = true;
    for (double fs : {44100.0, 48000.0, 88200.0, 96000.0, 192000.0})
    {
        DafxSignalStage stage(config);
        ratesPrepare = stage.prepare(fs) && ratesPrepare;
        if (ratesPrepare)
        {
            const auto y = stage.process(0.1, 0.0,
                                         DafxBiasNetwork::nominalZeroPosition,
                                         DafxBiasNetwork::nominalBalancePosition);
            ratesPrepare = y.finite && std::isfinite(y.outputVolts);
        }
    }
    CHECK(ratesPrepare, "DAFx push/pull WDF signal stage prepares and returns finite output at 44.1–192 kHz");

    // The balanced push/pull stage should cancel most even-order distortion;
    // a deliberate R11/R21 imbalance should create a measurable H2 component.
    const auto balanced = measure(config, DafxBiasNetwork::nominalBalancePosition);
    const auto unbalanced = measure(config, 1.0);
    const double balancedH2Ratio = balanced.h1 > 1e-12 ? balanced.h2 / balanced.h1 : 1.0;
    const double unbalancedH2Ratio = unbalanced.h1 > 1e-12 ? unbalanced.h2 / unbalanced.h1 : 0.0;
    const double convergenceRatio = balanced.samples > 0
        ? static_cast<double>(balanced.converged) / balanced.samples : 0.0;
    CHECK(balanced.peak > 1e-9 && unbalanced.peak > 1e-9,
          "DAFx signal stage produces a non-zero differential output");
    CHECK(convergenceRatio > 0.99,
          "both nonlinear 6386 WDF ports converge for more than 99% of balanced samples");
    CHECK(balancedH2Ratio < 0.1 && unbalancedH2Ratio > balancedH2Ratio * 2.0,
          "BALANCE changes the differential tube-stage H2 content");

    // ZERO is the actual grid-bias control in the WDF path, not a meter-only offset.
    const auto zeroLow = measure(config, DafxBiasNetwork::nominalBalancePosition, 0.25);
    const auto zeroHigh = measure(config, DafxBiasNetwork::nominalBalancePosition, 0.75);
    CHECK(zeroLow.peak > 1e-9 && zeroHigh.peak > 1e-9
          && std::fabs(zeroLow.h1 - zeroHigh.h1) > 1e-8,
          "ZERO trim changes the WDF grid-bias operating point and signal gain");

    // Original Fairchild schematic uses four 6386 triode sections per half.
    // The DAFx-12 two-section configuration remains available only as its paper reference.
    CHECK(config.parallelSectionsPerHalf == 4.0,
          "original-iron profile defaults to four triode sections per push/pull half");
    const auto paperConfig = DafxSignalStageConfig::dafxReference();
    CHECK(paperConfig.parallelSectionsPerHalf == 2.0,
          "DAFx-12 reference profile preserves the paper's two-section multiplier");
    DafxSignalStage originalStage(config);
    CHECK(originalStage.prepare(96000.0),
          "four-section-per-half original Fairchild WDF profile prepares at 96 kHz");

    // Regress the distinction between physical circuit resistors and WDF
    // voltage-source reference impedances. The resistor must exist as a
    // separate element in each branch, not be encoded only in source.R.
    DafxBidirectionalDelay testDelay;
    testDelay.prepare(1.0 / (2.0 * config.cathodeCapacitance * 96000.0),
                      1.0 / (2.0 * config.cathodeCapacitance * 96000.0));
    DafxTubeHalfStage physicalHalf(config.outputTurnsRatioNpNs, testDelay.push);
    CHECK(physicalHalf.prepare(96000.0, config.outputTransformer,
                              config.parallelSectionsPerHalf, config.cathodeCapacitance,
                              config.plateSupplyVolts, config.plateShuntOhms,
                              config.balanceSourceVolts, config.balanceSourceOhms),
          "physical-component WDF half-stage prepares");
    CHECK(std::fabs(physicalHalf.physicalPlateResistorOhms() - 33.0) < 1e-12
          && std::fabs(physicalHalf.physicalCathodeBalanceOhms() - 705.0) < 1e-12,
          "33-ohm plate and 705-ohm cathode/balance resistors are explicit physical elements");


    std::printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails);
    return fails;
}
