#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Fairchild670Data.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout Fairchild670Processor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout l;
    // Original front-panel controls only. DC THRESHOLD is internal and NOT exposed.
    for (int channel = 0; channel < 2; ++channel)
    {
        const String suffix = channel == 0 ? "L" : "R";
        const String panelName = channel == 0 ? "LEFT-LAT" : "RIGHT-VERT";
        l.add (std::make_unique<AudioParameterInt>   (ParameterID { "inGain" + suffix, 1 }, panelName + " INPUT GAIN", 0, f670::kInputGainSteps - 1, f670::kInputGainDefaultStep));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "acThr" + suffix, 1 }, panelName + " THRESHOLD", NormalisableRange<float> (0.f, 10.f), 0.f));
        l.add (std::make_unique<AudioParameterChoice>(ParameterID { "timeC" + suffix, 1 }, panelName + " TIME CONSTANT", StringArray { "1", "2", "3", "4", "5", "6" }, 2));
        l.add (std::make_unique<AudioParameterChoice>(ParameterID { "meter" + suffix, 1 }, panelName + " METERING", StringArray { "BAL", "ZERO", "BAL" }, 1));
    }
    l.add (std::make_unique<AudioParameterChoice>(ParameterID { "mode", 1 }, "MODE SELECTOR", StringArray { "LEFT-RIGHT", "LATERAL-VERTICAL" }, 0));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "power", 1 }, "Power", true));
    return l;
}

Fairchild670Processor::Fairchild670Processor()
  : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
    apvts (*this, nullptr, "STATE", createLayout()) {}

bool Fairchild670Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Fairchild670Processor::prepareToPlay (double s, int)
{
    sr = s;
    // Recalibration hook: optional key=value file, read here (never on the audio thread). See docs/16_CALIBRATION.md.
    f670::Calibration cal;
    const auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("CRAY LDR").getChildFile ("Fairchild670").getChildFile ("calibration.cfg");
    if (f.existsAsFile()) cal.fromText (f.loadFileAsString().toStdString());
    matrix.sIn = cal.matrixScale;
    meterStage.zpp = cal.zpp; meterStage.B = cal.bPlus; meterStage.rk = cal.rk;
    chA.prepare (sr, cal); chB.prepare (sr, cal);   // allocates gain tables here, never in processBlock
}

void Fairchild670Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    if (b.getNumChannels() < 2) return;
    auto val = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    if (val ("power") < 0.5f) return;                       // POWER off == bypass (INFERRED behaviour)

    chA.setControls ((int) val ("inGainL"), val ("acThrL"), 1 + (int) val ("timeCL"));
    chB.setControls ((int) val ("inGainR"), val ("acThrR"), 1 + (int) val ("timeCR"));
    const bool vl = val ("mode") > 0.5f;
    float* l = b.getWritePointer (0);
    float* r = b.getWritePointer (1);
    for (int n = 0; n < b.getNumSamples(); ++n)
    {
        double a = l[n], c = r[n];
        if (vl) { double lat, vert; matrix.encode (a, c, lat, vert); lat = chA.process (lat); vert = chB.process (vert); matrix.decode (lat, vert, a, c); }
        else    { a = chA.process (a); c = chB.process (c); }
        l[n] = (float) a; r[n] = (float) c;
    }
    // Meter source: normalised plate current of the control tubes (what the original meter senses). Needle scale mapping is UNKNOWN.
    const double i0 = meterStage.meterCurrentSide (0.0);
    meterL.store ((float) (meterStage.meterCurrentSide (chA.controlVoltage()) / i0));
    meterR.store ((float) (meterStage.meterCurrentSide (chB.controlVoltage()) / i0));
}

juce::AudioProcessorEditor* Fairchild670Processor::createEditor() { return new Fairchild670Editor (*this); }

void Fairchild670Processor::getStateInformation (juce::MemoryBlock& d)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, d);
}
void Fairchild670Processor::setStateInformation (const void* p, int n)
{
    if (auto xml = getXmlFromBinary (p, n))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Fairchild670Processor(); }
