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
    double getTailLengthSeconds() const override { return 25.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // BAL/ZERO/BAL plate-current readings from the two modeled 6386 banks.
    // The selector is implemented; absolute movement calibration and VU scale remain unvalidated.
    std::atomic<float> meterL { 0.0f }, meterR { 0.0f };
    // Applied gain reduction from the active gain-law stage, in dB.
    std::atomic<float> gainReductionL { 0.0f }, gainReductionR { 0.0f };
    std::atomic<float> meterControlVoltageL { 0.0f }, meterControlVoltageR { 0.0f };
    std::atomic<float> meterPowerLevel { 1.0f };
    void updateMeterReadings();

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
private:
    juce::String currentProgramName { "Default" };
    double sr = 44100.0;
    float powerMix = 1.0f; // 10 ms click-free transition between powered processing and bypass
    f670::LimiterChannel chA, chB;   // A = LEFT-LAT, B = RIGHT-VERT
    f670::StereoMatrix matrix;
    f670::PushPullStage meterStageL, meterStageR;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Fairchild670Processor)
};
