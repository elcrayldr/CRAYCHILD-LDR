#pragma once
#include "PluginProcessor.h"
// Generic editor placeholder. The faithful panel is Phase 5 and needs the manual's
// front-panel photo plus measurements (docs/09). No fake GUI is claimed as final.
class Fairchild670Editor : public juce::GenericAudioProcessorEditor
{
public:
    explicit Fairchild670Editor (Fairchild670Processor& p) : juce::GenericAudioProcessorEditor (p) {}
};
