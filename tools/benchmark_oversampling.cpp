#include <juce_dsp/juce_dsp.h>
#include "../Source/dsp/DafxSignalStage.h"
#include "../Source/dsp/DafxBiasNetwork.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <vector>

namespace
{
constexpr double baseRate = 48000.0;
constexpr std::array<double, 3> toneHz { 997.0, 7301.0, 13111.0 };
constexpr double inputPeakVolts = 0.8;
constexpr int blockSize = 128;
constexpr int warmupSamples = 1024;
constexpr int measuredSamples = 2048;
constexpr int totalSamples = warmupSamples + measuredSamples;

struct Result
{
    int factor = 1;
    double latencySamples = 0.0;
    double microsecondsPerBaseSample = 0.0;
    std::vector<double> output;
    bool valid = false;
};

Result runFactor(int factor, const f670::DafxSignalStageConfig& config)
{
    Result result;
    result.factor = factor;
    result.output.resize(measuredSamples);

    f670::DafxSignalStage stage(config);
    if (!stage.prepare(baseRate * factor))
        return result;

    std::unique_ptr<juce::dsp::Oversampling<double>> oversampling;
    if (factor > 1)
    {
        int exponent = 0;
        for (int n = factor; n > 1; n >>= 1) ++exponent;
        if ((1 << exponent) != factor)
            return result;

        oversampling = std::make_unique<juce::dsp::Oversampling<double>>(
            1, static_cast<size_t>(exponent),
            juce::dsp::Oversampling<double>::filterHalfBandFIREquiripple,
            true, true);
        oversampling->initProcessing(blockSize);
        oversampling->reset();
        result.latencySamples = oversampling->getLatencyInSamples();
    }

    juce::AudioBuffer<double> buffer(1, blockSize);
    juce::dsp::AudioBlock<double> baseBlock(buffer);
    juce::dsp::AudioBlock<const double> inputBlock(buffer);
    int inputIndex = 0;
    int outputIndex = 0;

    const auto start = std::chrono::steady_clock::now();
    for (int blockStart = 0; blockStart < totalSamples; blockStart += blockSize)
    {
        double* input = buffer.getWritePointer(0);
        for (int n = 0; n < blockSize; ++n, ++inputIndex)
        {
            const double t = static_cast<double>(inputIndex) / baseRate;
            input[n] = inputPeakVolts
                * (0.55 * std::sin(2.0 * juce::MathConstants<double>::pi * toneHz[0] * t)
                 + 0.30 * std::sin(2.0 * juce::MathConstants<double>::pi * toneHz[1] * t)
                 + 0.15 * std::sin(2.0 * juce::MathConstants<double>::pi * toneHz[2] * t));
        }

        if (oversampling)
        {
            auto highBlock = oversampling->processSamplesUp(inputBlock);
            double* high = highBlock.getChannelPointer(0);
            for (size_t n = 0; n < highBlock.getNumSamples(); ++n)
            {
                const auto y = stage.process(high[n], 0.0,
                    f670::DafxBiasNetwork::nominalZeroPosition,
                    f670::DafxBiasNetwork::nominalBalancePosition);
                if (!y.finite || !std::isfinite(y.outputVolts))
                    return result;
                high[n] = y.outputVolts;
            }
            oversampling->processSamplesDown(baseBlock);
        }
        else
        {
            for (int n = 0; n < blockSize; ++n)
            {
                const auto y = stage.process(input[n], 0.0,
                    f670::DafxBiasNetwork::nominalZeroPosition,
                    f670::DafxBiasNetwork::nominalBalancePosition);
                if (!y.finite || !std::isfinite(y.outputVolts))
                    return result;
                input[n] = y.outputVolts;
            }
        }

        if (blockStart >= warmupSamples)
        {
            const double* output = buffer.getReadPointer(0);
            for (int n = 0; n < blockSize; ++n)
                result.output[static_cast<size_t>(outputIndex++)] = output[n];
        }
    }
    const auto stop = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(stop - start).count();
    result.microsecondsPerBaseSample = seconds * 1.0e6 / totalSamples;
    result.valid = outputIndex == measuredSamples;
    return result;
}

int bestAlignmentLag(const std::vector<double>& candidate,
                     const std::vector<double>& reference,
                     int expectedLag)
{
    int bestLag = expectedLag;
    double bestCorrelation = -std::numeric_limits<double>::infinity();
    constexpr int search = 8;
    for (int lag = expectedLag - search; lag <= expectedLag + search; ++lag)
    {
        double dot = 0.0, cc = 0.0, rr = 0.0;
        for (int i = search; i < static_cast<int>(candidate.size()) - search; ++i)
        {
            const int j = i + lag;
            if (j < 0 || j >= static_cast<int>(reference.size())) continue;
            const double a = candidate[static_cast<size_t>(i)];
            const double b = reference[static_cast<size_t>(j)];
            dot += a * b;
            cc += a * a;
            rr += b * b;
        }
        const double denominator = std::sqrt(cc * rr);
        if (denominator > 0.0)
        {
            const double correlation = dot / denominator;
            if (correlation > bestCorrelation)
            {
                bestCorrelation = correlation;
                bestLag = lag;
            }
        }
    }
    return bestLag;
}

double residualDb(const Result& candidate, const Result& reference)
{
    // JUCE reports integer-latency compensation for the FIR oversamplers.
    // Align only around that physical delay, avoiding a false one-cycle match
    // on the periodic multitone.
    const int expectedLag = static_cast<int>(std::llround(
        reference.latencySamples - candidate.latencySamples));
    const int lag = bestAlignmentLag(candidate.output, reference.output, expectedLag);
    double errorPower = 0.0, referencePower = 0.0;
    int count = 0;
    for (int i = 128; i < static_cast<int>(candidate.output.size()) - 128; ++i)
    {
        const int j = i + lag;
        if (j < 0 || j >= static_cast<int>(reference.output.size())) continue;
        const double error = candidate.output[static_cast<size_t>(i)]
                           - reference.output[static_cast<size_t>(j)];
        const double ref = reference.output[static_cast<size_t>(j)];
        errorPower += error * error;
        referencePower += ref * ref;
        ++count;
    }
    if (count == 0 || referencePower <= 1.0e-30) return 0.0;
    const double ratio = std::sqrt(errorPower / referencePower);
    return ratio > 0.0 ? 20.0 * std::log10(ratio) : -180.0;
}
}

int main()
{
    const auto config = f670::DafxSignalStageConfig::originalIronHypothesis();
    constexpr std::array<int, 5> factors { 1, 2, 4, 8, 16 };
    std::array<Result, factors.size()> results;

    std::puts("WDF 6386 oversampling sweep; 48 kHz base, 997/7301/13111 Hz multitone, 0.8 V peak total");
    std::puts("Residual is aligned RMS error versus the 16x FIR reference (alias/convergence proxy, not absolute alias power or a hardware measurement).");
    std::puts("Factor    CPU us/base-sample    Latency samples    Residual vs 16x dB");

    for (size_t i = 0; i < factors.size(); ++i)
    {
        results[i] = runFactor(factors[i], config);
        if (!results[i].valid)
        {
            std::printf("%2dx       FAILED (non-finite sample or oversampler setup)\n", factors[i]);
            return 2;
        }
    }

    // The 16x run is the reference, not a candidate: assigning it -180 dB
    // would make the selection tautologically choose 16x even when every
    // lower factor misses the convergence target.
    int selectedFactor = 0;
    for (size_t i = 0; i < results.size(); ++i)
    {
        if (i + 1 == results.size())
        {
            std::printf("%2dx       %12.3f          %8.3f             %8s\n",
                        results[i].factor, results[i].microsecondsPerBaseSample,
                        results[i].latencySamples, "REF");
            continue;
        }
        const double error = residualDb(results[i], results.back());
        std::printf("%2dx       %12.3f          %8.3f             %8.2f\n",
                    results[i].factor, results[i].microsecondsPerBaseSample,
                    results[i].latencySamples, error);
        if (selectedFactor == 0 && error <= -70.0)
            selectedFactor = results[i].factor;
    }

    if (selectedFactor == 0)
        std::puts("Measured candidate selection: NONE (no tested factor below 16x met the -70 dB residual target).");
    else
        std::printf("Measured candidate selection (<= -70 dB residual): %dx\n", selectedFactor);
    std::puts("Interpretation: repeat on the target CPU and with music/transient material before release.");
    return 0;
}
