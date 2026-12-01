#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "dsp/LimiterChannel.h"
#include "dsp/StereoMatrix.h"

class Fairchild670Processor : public juce::AudioProcessor
{
public:
    Fairchild670Processor();
    ~Fairchild670Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "CRAY LDR FAIRCHILD 670"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Normalised plate-current proxy from the current 6386 push-pull model.
    // The meter's exact calibration, switching network and hardware correspondence remain unvalidated.
    std::atomic<float> meterL { 0.0f }, meterR { 0.0f };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
private:
    double sr = 44100.0;
    f670::LimiterChannel chA, chB;   // A = LEFT-LAT, B = RIGHT-VERT
    f670::StereoMatrix matrix;
    f670::PushPullStage meterStageL, meterStageR;
    double meterZeroL = 0.0, meterZeroR = 0.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Fairchild670Processor)
};
