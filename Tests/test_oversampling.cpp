#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf("FAIL: %s\n", msg); ++fails; } else std::printf("ok:   %s\n", msg); } while (0)

static double amplitudeAt(const std::vector<float>& data, int start, int count,
                          double frequency, double sampleRate) {
    double re = 0.0, im = 0.0;
    for (int n = 0; n < count; ++n) {
        const double phase = -2.0 * 3.14159265358979323846 * frequency * n / sampleRate;
        const double x = data[static_cast<std::size_t>(start + n)];
        re += x * std::cos(phase);
        im += x * std::sin(phase);
    }
    return 2.0 * std::sqrt(re * re + im * im) / count;
}

int main() {
    constexpr double fs = 48000.0;
    constexpr int blockSize = 256;
    constexpr int measuredSamples = 48000;
    constexpr int warmupSamples = 48000;
    constexpr int totalSamples = warmupSamples + measuredSamples;
    constexpr double tone = 5000.0;

    std::vector<float> naive(totalSamples);
    juce::AudioBuffer<float> oversampledBuffer(1, totalSamples);
    juce::AudioBuffer<float> linearBuffer(1, totalSamples);
    juce::dsp::Oversampling<float> oversampling(
        1, 3, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    juce::dsp::Oversampling<float> linearOversampling(
        1, 3, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampling.initProcessing(blockSize);
    linearOversampling.initProcessing(blockSize);
    CHECK(oversampling.getOversamplingFactor() == 8,
          "JUCE oversampling configuration: factor order 3 produces 8x processing");
    oversampling.reset();
    linearOversampling.reset();

    juce::dsp::AudioBlock<float> fullBlock(oversampledBuffer);
    for (int offset = 0; offset < totalSamples; offset += blockSize) {
        const int count = std::min(blockSize, totalSamples - offset);
        auto block = fullBlock.getSubBlock(static_cast<size_t>(offset), static_cast<size_t>(count));
        float* input = block.getChannelPointer(0);
        for (int n = 0; n < count; ++n) {
            const int absolute = offset + n;
            const double x = 0.9 * std::sin(2.0 * 3.14159265358979323846 * tone * absolute / fs);
            input[n] = static_cast<float>(x);
            naive[static_cast<std::size_t>(absolute)] = static_cast<float>(std::tanh(5.0 * x));
        }

        auto highRate = oversampling.processSamplesUp(block);
        float* high = highRate.getChannelPointer(0);
        for (int n = 0; n < static_cast<int>(highRate.getNumSamples()); ++n)
            high[n] = std::tanh(5.0f * high[n]);
        oversampling.processSamplesDown(block);
    }

    std::vector<float> wet(static_cast<std::size_t>(totalSamples));
    const float* wetPtr = oversampledBuffer.getReadPointer(0);
    std::copy(wetPtr, wetPtr + totalSamples, wet.begin());

    juce::dsp::AudioBlock<float> linearFullBlock(linearBuffer);
    for (int offset = 0; offset < totalSamples; offset += blockSize) {
        const int count = std::min(blockSize, totalSamples - offset);
        auto block = linearFullBlock.getSubBlock(static_cast<size_t>(offset), static_cast<size_t>(count));
        float* input = block.getChannelPointer(0);
        for (int n = 0; n < count; ++n) {
            const int absolute = offset + n;
            input[n] = static_cast<float>(0.9 * std::sin(2.0 * 3.14159265358979323846 * tone * absolute / fs));
        }
        linearOversampling.processSamplesUp(block);
        linearOversampling.processSamplesDown(block);
    }
    std::vector<float> linear(static_cast<std::size_t>(totalSamples));
    const float* linearPtr = linearBuffer.getReadPointer(0);
    std::copy(linearPtr, linearPtr + totalSamples, linear.begin());
    const double linearFundamental = amplitudeAt(linear, warmupSamples, measuredSamples, tone, fs);
    const double naiveAlias23k = amplitudeAt(naive, warmupSamples, measuredSamples, 23000.0, fs);
    const double wetAlias23k = amplitudeAt(wet, warmupSamples, measuredSamples, 23000.0, fs);
    const double naiveAlias13k = amplitudeAt(naive, warmupSamples, measuredSamples, 13000.0, fs);
    const double wetAlias13k = amplitudeAt(wet, warmupSamples, measuredSamples, 13000.0, fs);
    const double naiveAlias17k = amplitudeAt(naive, warmupSamples, measuredSamples, 17000.0, fs);
    const double wetAlias17k = amplitudeAt(wet, warmupSamples, measuredSamples, 17000.0, fs);
    const double reduction23k = 20.0 * std::log10(std::max(naiveAlias23k, 1e-12)
                                                   / std::max(wetAlias23k, 1e-12));
    const double reduction13k = 20.0 * std::log10(std::max(naiveAlias13k, 1e-12)
                                                   / std::max(wetAlias13k, 1e-12));
    const double reduction17k = 20.0 * std::log10(std::max(naiveAlias17k, 1e-12)
                                                   / std::max(wetAlias17k, 1e-12));
    const double passbandErrorDb = 20.0 * std::log10(std::max(linearFundamental, 1e-12) / 0.9);

    std::printf("8x oversampling alias reduction: 23 kHz %.1f dB, 13 kHz %.1f dB, 17 kHz %.1f dB; passband delta %.3f dB; latency %.2f samples\n",
                reduction23k, reduction13k, reduction17k, passbandErrorDb, oversampling.getLatencyInSamples());
    CHECK(reduction23k > 6.0 && reduction13k > 15.0 && reduction17k > 15.0,
          "8x FIR oversampling: reduces folded nonlinear harmonics by at least 6/15/15 dB");
    CHECK(std::fabs(passbandErrorDb) < 0.2,
          "8x FIR oversampling: preserves the 5 kHz fundamental within 0.2 dB");
    CHECK(oversampling.getLatencyInSamples() > 0.0,
          "8x FIR oversampling: exposes non-zero latency for host compensation");

    std::printf("\n%s (%d failures)\n", fails ? "FAILED" : "ALL PASSED", fails);
    return fails;
}
