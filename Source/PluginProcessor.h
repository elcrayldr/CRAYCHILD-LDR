#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <memory>
#include "dsp/LimiterChannel.h"
#include "dsp/StereoMatrix.h"

class Fairchild670Processor : public juce::AudioProcessor
{
public:
    Fairchild670Processor();
    ~Fairchild670Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override { oversampling.reset(); setLatencySamples(0); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "CRAY LDR FAIRCHILD 670"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 25.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // BAL/ZERO/BAL plate-current readings from the two modeled 6386 banks.
    // The selector is implemented; absolute movement calibration and VU scale remain unvalidated.
    std::atomic<float> meterL { 0.0f }, meterR { 0.0f };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
private:
    double sr = 44100.0;
    static constexpr int oversamplingOrder = 3; // 8x for the nonlinear tube path.
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    float powerMix = 1.0f; // 10 ms click-free transition between powered processing and bypass
    float modeMix = 0.0f;  // 10 ms crossfade: 0 = LEFT-RIGHT, 1 = LAT-VERT
    // Run both matrix topologies in parallel so changing MODE never reuses a limiter's
    // detector history for a different signal and never hard-switches the audio path.
    f670::LimiterChannel chLeft, chRight, chLat, chVert;
    f670::StereoMatrix matrix;
    f670::PushPullStage meterStageL, meterStageR;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Fairchild670Processor)
};
