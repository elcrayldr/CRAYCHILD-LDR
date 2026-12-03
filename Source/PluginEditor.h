#pragma once
#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>

class Fairchild670Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Fairchild670Editor(Fairchild670Processor&);
    ~Fairchild670Editor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class HardwareLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
        void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    };

    class MeterView : public juce::Component
    {
    public:
        MeterView(std::atomic<float>& v, std::atomic<float>& gr, bool isLeft)
            : value(v), gainReduction(gr), leftChannel(isLeft) {}
        void setSelector(int s) { selector = juce::jlimit(0, 2, s); repaint(); }
        void paint(juce::Graphics&) override;
    private:
        std::atomic<float>& value;
        std::atomic<float>& gainReduction;
        bool leftChannel = true;
        int selector = 1;
    };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void configureDial(juce::Slider&, double, double, double, double);

    Fairchild670Processor& processor;
    HardwareLookAndFeel hardwareLook;

    juce::Slider meterSelL, balanceTrimL, zeroTrimL, inputGainL, thresholdL, timeConstantL, dcThresholdL, scFilterL;
    juce::Slider meterSelR, balanceTrimR, zeroTrimR, inputGainR, thresholdR, timeConstantR, dcThresholdR, scFilterR;
    juce::Slider modeSelector;
    juce::ToggleButton powerButton;
    juce::ToggleButton linkButton;
    bool syncingLinkedControls = false;
    bool lastAppliedLinkState = false;

    MeterView meterLeft;
    MeterView meterRight;

    std::unique_ptr<SliderAttachment> meterSelLAttachment, balanceTrimLAttachment, zeroTrimLAttachment, inputGainLAttachment, thresholdLAttachment, timeConstantLAttachment, dcThresholdLAttachment, scFilterLAttachment;
    std::unique_ptr<SliderAttachment> meterSelRAttachment, balanceTrimRAttachment, zeroTrimRAttachment, inputGainRAttachment, thresholdRAttachment, timeConstantRAttachment, dcThresholdRAttachment, scFilterRAttachment;
    std::unique_ptr<SliderAttachment> modeAttachment;
    std::unique_ptr<ButtonAttachment> powerAttachment, linkAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Fairchild670Editor)
};
