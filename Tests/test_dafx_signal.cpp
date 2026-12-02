#include "../Source/dsp/DafxSignalStage.h"
#include "../Source/dsp/DafxFullChannel.h"
#include "../Source/dsp/TimingNetwork.h"
#include "../Source/dsp/Hs52TransformerReference.h"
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
    bool validityContract = true;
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
        result.validityContract = result.validityContract
            && (!y.finite || (y.pushConverged && y.pullConverged && std::isfinite(y.outputVolts)));
        ++result.samples;
    }

    std::vector<double> samples(static_cast<std::size_t>(fftN));
    for (int n = 0; n < fftN; ++n)
    {
        const int phaseSample = warmSamples + n;
        const double x = inputPeakVolts * std::sin(2.0 * kPi * tone * phaseSample / fs);
        const auto y = stage.process(x, 0.0, zeroPosition, balancePosition);
        if (y.finite && y.pushConverged && y.pullConverged) ++result.converged;
        result.validityContract = result.validityContract
            && (!y.finite || (y.pushConverged && y.pullConverged && std::isfinite(y.outputVolts)));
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

static double timingReleaseToHalf(int position, double pulseSeconds)
{
    constexpr double fs = 48000.0;
    constexpr double dt = 1.0 / fs;
    constexpr double chargeCurrent = 0.05;
    constexpr double maxReleaseSeconds = 30.0;
    TimingNetwork network;
    network.setPosition(position);
    network.reset(0.0);

    const int pulseSamples = static_cast<int>(std::llround(pulseSeconds * fs));
    double peak = 0.0;
    for (int n = 0; n < pulseSamples; ++n)
        peak = std::max(peak, network.stepCurrent(chargeCurrent, dt));
    if (!(peak > 0.0)) return -1.0;

    const double halfPeak = 0.5 * peak;
    const int maxSamples = static_cast<int>(maxReleaseSeconds * fs);
    for (int n = 0; n < maxSamples; ++n)
    {
        if (network.stepCurrent(0.0, dt) <= halfPeak)
            return static_cast<double>(n + 1) * dt;
    }
    return -1.0;
}

int main()
{
    CHECK(Tube6386GE::prepareLookup(), "GE 6386 bicubic lookup initializes before WDF processing");
    double maxCurrentError = 0.0, maxGpError = 0.0, maxGmError = 0.0;
    for (double va = 10.173; va < 290.0; va += 7.31)
        for (double vg = -39.87; vg < -1.0; vg += 2.17)
        {
            const auto fast = Tube6386GE::ipAndDerivatives(va, vg);
            const auto exact = Tube6386GE::ipAndDerivativesExact(va, vg);
            maxCurrentError = std::max(maxCurrentError,
                std::fabs(fast.current - exact.current) / std::max(std::fabs(exact.current), 1.0e-12));
            maxGpError = std::max(maxGpError,
                std::fabs(fast.gp - exact.gp) / std::max(std::fabs(exact.gp), 1.0e-12));
            maxGmError = std::max(maxGmError,
                std::fabs(fast.gm - exact.gm) / std::max(std::fabs(exact.gm), 1.0e-12));
        }
    CHECK(maxCurrentError < 2.0e-4 && maxGpError < 2.0e-4 && maxGmError < 2.0e-4,
          "GE 6386 bicubic current/gp/gm interpolation stays within 0.02% of exact law");

    using Hs52 = reference::TriadHs52;
    CHECK(std::fabs(Hs52::overallTurnsRatio - 5.6) < 1e-12,
          "HS-52 reference retains Triad's published 5.6:1 turns ratio");
    CHECK(std::fabs(Hs52::reflected600LoadOhms - 18816.0) < 1e-9
          && std::fabs(Hs52::reflected600LoadOhms - Hs52::primaryImpedanceCentreTappedOhms)
                 / Hs52::primaryImpedanceCentreTappedOhms < 0.07,
          "HS-52 600-ohm secondary reflects close to the nominal 20-kohm CT primary");
    CHECK(std::fabs(Hs52::primarySeriesDcrOhms - 1025.0) < 1e-12,
          "HS-52 primary section DCR matches the published 410 + 615 ohms");
    CHECK(std::fabs(Hs52::secondary600SeriesDcrOhms - 20.92) < 1e-12,
          "HS-52 600-ohm secondary section DCR sum matches the published winding sections");
    CHECK(Hs52::minimumPrimaryInductanceH == 360.0
          && Hs52::pushPullPlateApplication && Hs52::balanced600And250OhmSecondary,
          "HS-52 reference records minimum primary inductance and push-pull CT application");

    // An ideal WDF voltage source obeys b = 2*Vs - a at its own port.
    // This local identity is testable; it does not validate use as an internal
    // generic-tree child, which requires an explicit source adaptor/solution.
    WDFVoltageSource source;
    source.R = 1200.0;
    source.voltage = 240.0;
    const double sourceIncident = 37.0;
    const double sourceExpectedReflected = 2.0 * source.voltage - sourceIncident;
    const double sourceInstantReflected = source.reflected(sourceIncident);
    source.incident(sourceIncident);
    CHECK(std::fabs(sourceInstantReflected - sourceExpectedReflected) < 1e-12
          && std::fabs(source.portVoltage() - source.voltage) < 1e-12,
          "ideal WDF voltage source obeys its instantaneous scattering relation");

    // An ideal voltage source inside a SERIES WDF adaptor must scatter
    // with its same-sample incident wave (no cached-wave / one-sample delay).
    {
        WDFResistor seriesR;
        seriesR.R = 33.0;
        WDFVoltageSource idealSupply;
        idealSupply.R = 47.0; // wave-reference impedance only; physical Z=0
        idealSupply.voltage = 240.0;
        WDFSeriesNode<WDFResistor, WDFVoltageSource> series(seriesR, idealSupply);
        const double parentIncident = 18.0;
        const bool ok = series.incident(parentIncident);
        const double parentCurrent = series.current();
        const double sourceBranchCurrent = (idealSupply.lastA - idealSupply.lastB) / (2.0 * idealSupply.R);
        CHECK(ok && std::fabs(idealSupply.portVoltage() - 240.0) < 1.0e-10,
              "series adaptor preserves ideal voltage source clamp on the current sample");
        CHECK(ok && std::fabs(seriesR.current() - sourceBranchCurrent) < 1.0e-10,
              "series adaptor enforces equal branch current with ideal voltage source");
        CHECK(ok && std::fabs(series.voltage() - seriesR.voltage() - idealSupply.portVoltage()) < 1.0e-9,
              "series adaptor enforces KVL for ideal source and physical resistor");
        CHECK(ok && std::isfinite(parentCurrent),
              "series adaptor produces finite parent current for ideal source");
    }

    // An ideal source in a PARALLEL adaptor must clamp the common node
    // on this sample and satisfy KCL without using a cached reflected wave.
    {
        WDFVoltageSource clamp;
        clamp.R = 50.0; // wave-reference impedance only
        clamp.voltage = 12.0;
        WDFResistor load;
        load.R = 100.0;
        WDFParallelNode<WDFVoltageSource, WDFResistor> parallel(clamp, load);
        const bool ok = parallel.incident(20.0);
        const double parentCurrent = parallel.current();
        const double sourceCurrent = clamp.current();
        const double loadCurrent = load.current();
        CHECK(ok && std::fabs(clamp.portVoltage() - 12.0) < 1e-10
              && std::fabs(load.voltage() - 12.0) < 1e-10,
              "parallel adaptor preserves same-sample ideal-source voltage clamp");
        CHECK(ok && std::fabs(parentCurrent - sourceCurrent - loadCurrent) < 1e-10,
              "parallel adaptor satisfies KCL across ideal source and resistive load");
    }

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

    // Establish a measurable no-signal operating point before any host
    // integration. This is a circuit sanity gate, not a claim of hardware bias.
    {
        DafxSignalStage idle(config);
        bool prepared = idle.prepare(96000.0);
        DafxSignalStage::Result operatingPoint;
        for (int n = 0; n < 9600 && prepared; ++n)
            operatingPoint = idle.process(0.0, 0.0,
                                          DafxBiasNetwork::nominalZeroPosition,
                                          DafxBiasNetwork::nominalBalancePosition);
        std::printf("idle push: Vak %.4f V Vk %.4f V Vgk %.4f V Ia %.6f A; pull: Vak %.4f V Vk %.4f V Vgk %.4f V Ia %.6f A\\n",
                    operatingPoint.pushPlateVolts, operatingPoint.pushCathodeVolts,
                    operatingPoint.pushGridCathodeVolts, operatingPoint.pushCurrentAmps,
                    operatingPoint.pullPlateVolts, operatingPoint.pullCathodeVolts,
                    operatingPoint.pullGridCathodeVolts, operatingPoint.pullCurrentAmps);
        const double pushDissipationPerSection = operatingPoint.pushPlateVolts
            * operatingPoint.pushCurrentAmps / config.parallelSectionsPerHalf;
        const double pullDissipationPerSection = operatingPoint.pullPlateVolts
            * operatingPoint.pullCurrentAmps / config.parallelSectionsPerHalf;
        CHECK(prepared && operatingPoint.finite
              && operatingPoint.pushPlateVolts > 0.0 && operatingPoint.pushPlateVolts < config.plateSupplyVolts
              && operatingPoint.pullPlateVolts > 0.0 && operatingPoint.pullPlateVolts < config.plateSupplyVolts
              && operatingPoint.pushCurrentAmps > 0.0 && operatingPoint.pullCurrentAmps > 0.0
              && operatingPoint.pushGridCathodeVolts < 0.0 && operatingPoint.pullGridCathodeVolts < 0.0,
              "6386 no-signal operating point has valid plate voltage, current and negative grid-cathode bias");
        const double pushCurrentPerSection = operatingPoint.pushCurrentAmps / config.parallelSectionsPerHalf;
        const double pullCurrentPerSection = operatingPoint.pullCurrentAmps / config.parallelSectionsPerHalf;
        CHECK(pushDissipationPerSection < 1.5 && pullDissipationPerSection < 1.5
              && pushCurrentPerSection < 0.018 && pullCurrentPerSection < 0.018,
              "6386 no-signal point remains inside GE ET-T1113 per-section 1.5 W / 18 mA maximum ratings");
    }

    // The balanced push/pull stage should cancel most even-order distortion;
    // a deliberate R11/R21 imbalance should create a measurable H2 component.
    const auto balanced = measure(config, DafxBiasNetwork::nominalBalancePosition);
    const auto unbalanced = measure(config, 1.0);
    const double convergenceRatio = balanced.samples > 0
        ? static_cast<double>(balanced.converged) / balanced.samples : 0.0;
    CHECK(balanced.peak > 1e-9 && unbalanced.peak > 1e-9,
          "DAFx signal stage produces a non-zero differential output");
    CHECK(convergenceRatio > 0.99,
          "both nonlinear 6386 WDF ports converge for more than 99% of balanced samples");
    CHECK(balanced.validityContract && unbalanced.validityContract,
          "WDF stage never marks an unconverged nonlinear sample as valid");
    // Near-null balanced output makes H2/H1 an ill-conditioned metric: both
    // harmonics approach numerical cancellation and their ratio is meaningless.
    // Compare absolute H2 at the same input level instead.
    std::printf("BALANCE H2: balanced %.12g, unbalanced %.12g, H1 %.12g / %.12g\\n",
                balanced.h2, unbalanced.h2, balanced.h1, unbalanced.h1);
    CHECK(balanced.h2 < 5.0e-6 && unbalanced.h2 > balanced.h2 * 30.0,
          "BALANCE trim reduces differential H2 by at least 30x at the nominal operating point");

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
    CHECK(std::fabs(config.inputTurnsRatioNpNs - (1.0 / 7.0710678118654755)) < 1e-12,
          "original-unit input transformer profile retains the provisional 600:30k UTC A-26 ratio");
    const double geGmAt100V = Tube6386GE::gm(100.0, -16.0);
    CHECK(geGmAt100V > 80.0e-6 && geGmAt100V < 130.0e-6,
          "6386 GE ET-T1113 grid point at -16 V is near the specified 100 micromho gm");
    CHECK(std::fabs(config.outputTurnsRatioNpNs - 2.8) < 1e-12
          && std::fabs(config.outputTurnsRatioNpNs * config.outputTurnsRatioNpNs
                       * config.outputTransformer.secondaryLoad - 2940.0) < 1e-6,
          "original HS-52 5.6:1 full CT ratio maps to 2.8:1 per primary half against full secondary");
    const auto replacementConfig = DafxSignalStageConfig::sowterReplacementHypothesis();
    CHECK(std::fabs(replacementConfig.inputTurnsRatioNpNs - 1.0 / 9.0) < 1e-12
          && std::fabs(replacementConfig.outputTurnsRatioNpNs - 4.5) < 1e-12,
          "Sowter replacement ratios remain a separate profile, not original-iron data");
    const auto paperConfig = DafxSignalStageConfig::dafxReference();
    CHECK(paperConfig.parallelSectionsPerHalf == 2.0
          && std::fabs(paperConfig.outputTurnsRatioNpNs - 4.5) < 1e-12,
          "DAFx-12 full 9:1 CT output ratio is converted to 4.5:1 per primary half");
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

    // Check the six switched timing-network component configurations against
    // DAFx-12 Table 3. This verifies values/topology, not absolute attack and
    // release times; those still require trace/manual calibration.
    TimingNetwork timing;
    const double expectedDirectC[6] = { 2e-6, 2e-6, 4e-6, 8e-6, 4e-6, 2e-6 };
    const double expectedRt[6] = { 51900.0, 149900.0, 220000.0, 220000.0, 220000.0, 220000.0 };
    bool timingConfigOk = true;
    for (int position = 1; position <= 6; ++position)
    {
        timing.setPosition(position);
        timingConfigOk = timingConfigOk
            && timing.position() == position
            && std::fabs(timing.totalDirectC() - expectedDirectC[position - 1]) < 1e-12
            && std::fabs(timing.effectiveRtOhms() - expectedRt[position - 1]) < 250.0;
        const bool hasRu = position >= 5;
        const bool hasRv = position == 6;
        timingConfigOk = timingConfigOk
            && (hasRu ? (std::fabs(timing.branch1ResistanceOhms() - 100e3) < 1e-6
                         && std::fabs(timing.branch1CapacitanceFarads() - 8e-6) < 1e-12)
                      : (timing.branch1ResistanceOhms() == 0.0
                         && timing.branch1CapacitanceFarads() == 0.0))
            && (hasRv ? (std::fabs(timing.branch2ResistanceOhms() - 100e3) < 1e-6
                         && std::fabs(timing.branch2CapacitanceFarads() - 20e-6) < 1e-12)
                      : (timing.branch2ResistanceOhms() == 0.0
                         && timing.branch2CapacitanceFarads() == 0.0));
    }
    CHECK(timingConfigOk,
          "all six timing switch positions match DAFx-12 Table 3 component values");

    // Positions 1–4 are fixed-release RC configurations: after normalising
    // to the same fraction of each peak, pulse duration should not change
    // the release time. Positions 5–6 add CU/CV storage and must hold longer
    // after sustained drive than after a short transient.
    bool fixedReleaseOk = true;
    for (int position = 1; position <= 4; ++position)
    {
        const double shortRelease = timingReleaseToHalf(position, 0.020);
        const double longRelease = timingReleaseToHalf(position, 0.500);
        fixedReleaseOk = fixedReleaseOk && shortRelease > 0.0 && longRelease > 0.0
            && std::fabs(shortRelease - longRelease) < 0.010;
    }
    CHECK(fixedReleaseOk,
          "timing positions 1–4 retain fixed release independent of pulse duration");

    const double p5Short = timingReleaseToHalf(5, 0.020);
    const double p5Long = timingReleaseToHalf(5, 0.500);
    const double p6Short = timingReleaseToHalf(6, 0.020);
    const double p6Long = timingReleaseToHalf(6, 0.500);
    std::printf("program release t50: P5 %.3f / %.3f s; P6 %.3f / %.3f s\\n",
                p5Short, p5Long, p6Short, p6Long);
    CHECK(p5Short > 0.0 && p5Long > p5Short * 1.2
          && p6Short > 0.0 && p6Long > p6Short * 1.2,
          "timing positions 5–6 extend release after sustained program drive");

    // End-to-end feedback candidate: the signal stage receives only the
    // previous sidechain control voltage; there is no second static GR stage.
    {
        DafxFullChannel channel(config), bypass(config);
        bool prepared = channel.prepare(48000.0) && bypass.prepare(48000.0);
        channel.setControls(1.0, 0.0, 3,
                            DafxBiasNetwork::nominalZeroPosition,
                            DafxBiasNetwork::nominalBalancePosition);
        bypass.setControls(0.0, 0.0, 3,
                            DafxBiasNetwork::nominalZeroPosition,
                            DafxBiasNetwork::nominalBalancePosition);
        bool finite = prepared;
        double maxControl = 0.0;
        double maxStage3 = 0.0;
        double activeEnergy = 0.0, bypassEnergy = 0.0;
        int measuredSamples = 0;
        for (int n = 0; n < 4800; ++n)
        {
            const double x = 2.0 * std::sin(2.0 * kPi * 997.0 * n / 48000.0);
            const auto y = channel.process(x);
            const auto yBypass = bypass.process(x);
            finite = finite && y.finite && yBypass.finite
                     && std::isfinite(y.outputVolts) && std::isfinite(yBypass.outputVolts)
                     && std::isfinite(channel.controlVoltage())
                     && std::isfinite(channel.sidechainStage3Volts());
            maxControl = std::max(maxControl, channel.controlVoltage());
            maxStage3 = std::max(maxStage3, channel.sidechainStage3Volts());
            if (n >= 2400)
            {
                activeEnergy += y.outputVolts * y.outputVolts;
                bypassEnergy += yBypass.outputVolts * yBypass.outputVolts;
                ++measuredSamples;
            }
        }
        const double activeRms = measuredSamples > 0 ? std::sqrt(activeEnergy / measuredSamples) : 0.0;
        const double bypassRms = measuredSamples > 0 ? std::sqrt(bypassEnergy / measuredSamples) : 0.0;
        std::printf("closed-loop Vsc %.6f V, stage3 %.6f V, output RMS %.6f / %.6f\\n",
                    maxControl, maxStage3, activeRms, bypassRms);
        CHECK(finite && maxControl > 1.0e-4 && maxStage3 > 0.3
              && activeRms < bypassRms * 0.95,
              "output feedback produces measurable gain reduction through one sidechain path only");
        channel.reset();
        CHECK(std::fabs(channel.controlVoltage()) < 1e-12
              && std::fabs(channel.sidechainStage3Volts()) < 1e-12,
              "closed-loop channel reset clears sidechain and feedback state");
    }

    std::printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails);
    return fails;
}
