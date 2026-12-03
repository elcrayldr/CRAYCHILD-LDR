#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "dsp/DafxBiasNetwork.h"
#include "Fairchild670Data.h"
#include <cmath>

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout Fairchild670Processor::createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout l;
    // Front-panel controls plus the explicitly documented detector-control approximations below.
    for (int channel = 0; channel < 2; ++channel)
    {
        const String suffix = channel == 0 ? "L" : "R";
        const String panelName = channel == 0 ? "LEFT-LAT" : "RIGHT-VERT";
        l.add (std::make_unique<AudioParameterInt>   (ParameterID { "inGain" + suffix, 1 }, panelName + " INPUT GAIN", 0, f670::kInputGainSteps - 1, f670::kInputGainDefaultStep));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "acThr" + suffix, 1 }, panelName + " THRESHOLD", NormalisableRange<float> (0.f, 10.f), 10.f));
        l.add (std::make_unique<AudioParameterChoice>(ParameterID { "timeC" + suffix, 1 }, panelName + " TIME CONSTANT", StringArray { "1", "2", "3", "4", "5", "6" }, 2));
        l.add (std::make_unique<AudioParameterChoice>(ParameterID { "meter" + suffix, 1 }, panelName + " METERING", StringArray { "BAL A", "ZERO", "BAL B" }, 1));
        l.add (std::make_unique<AudioParameterFloat>(ParameterID { "dcThr" + suffix, 1 }, panelName + " DC THRESHOLD", NormalisableRange<float>(0.0f, 10.0f, 0.01f), 5.0f));
        l.add (std::make_unique<AudioParameterFloat>(ParameterID { "scFilt" + suffix, 1 }, panelName + " SIDECHAIN HIGH-PASS", NormalisableRange<float>(0.0f, 300.0f, 1.0f), 0.0f));
    }
    // Small front-panel screwdriver trimmers beneath each metering selector.
    l.add (std::make_unique<AudioParameterFloat>(ParameterID { "balanceL", 1 }, "LEFT-LAT BALANCE", NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));
    l.add (std::make_unique<AudioParameterFloat>(ParameterID { "zeroL", 1 }, "LEFT-LAT ZERO", NormalisableRange<float>(0.0f, 1.0f, 0.001f), (float) f670::DafxBiasNetwork::nominalZeroPosition));
    l.add (std::make_unique<AudioParameterFloat>(ParameterID { "balanceR", 1 }, "RIGHT-VERT BALANCE", NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.5f));
    l.add (std::make_unique<AudioParameterFloat>(ParameterID { "zeroR", 1 }, "RIGHT-VERT ZERO", NormalisableRange<float>(0.0f, 1.0f, 0.001f), (float) f670::DafxBiasNetwork::nominalZeroPosition));
    l.add (std::make_unique<AudioParameterChoice>(ParameterID { "mode", 1 }, "AGC MODE", StringArray { "LEFT RIGHT", "LAT VERT" }, 0));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "power", 1 }, "Power", true));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "linkLR", 1 }, "LINK L/R", false));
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
    powerMix = apvts.getRawParameterValue ("power")->load() >= 0.5f ? 1.0f : 0.0f;
    // Recalibration hook: optional key=value file, read here (never on the audio thread). See docs/16_CALIBRATION.md.
    f670::Calibration cal;
    const auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("CRAY LDR").getChildFile ("Fairchild670").getChildFile ("calibration.cfg");
    if (f.existsAsFile()) cal.fromText (f.loadFileAsString().toStdString());
    matrix.sIn = cal.matrixScale;
    meterStageL.zpp = meterStageR.zpp = cal.zpp;
    meterStageL.B = meterStageR.B = cal.bPlus;
    meterStageL.rk = meterStageR.rk = cal.rk;
    chA.prepare (sr, cal); chB.prepare (sr, cal);   // allocates gain tables here, never in processBlock
}

void Fairchild670Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    if (b.getNumChannels() < 2) return;
    auto val = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    // LINK L/R is evaluated in the audio thread as well as reflected by the editor.
    // LEFT is the master channel while linked, so host automation is deterministic
    // even when the editor is closed or a host writes parameter values directly.
    const bool linkLR = val ("linkLR") >= 0.5f;
    const float inputGainR = linkLR ? val ("inGainL") : val ("inGainR");
    const float thresholdR = linkLR ? val ("acThrL") : val ("acThrR");
    const float timeConstantR = linkLR ? val ("timeCL") : val ("timeCR");
    const float dcThresholdR = linkLR ? val ("dcThrL") : val ("dcThrR");
    const float scFilterR = linkLR ? val ("scFiltL") : val ("scFiltR");
    chA.setControls ((int) val ("inGainL"), val ("acThrL"), 1 + (int) val ("timeCL"));
    chB.setControls ((int) inputGainR, thresholdR, 1 + (int) timeConstantR);
    chA.setSidechainControls (val ("dcThrL"), val ("scFiltL"));
    chB.setSidechainControls (dcThresholdR, scFilterR);
    chA.setZeroBiasPosition (val ("zeroL"));
    chB.setZeroBiasPosition (val ("zeroR"));
    const bool vl = val ("mode") > 0.5f;
    float* l = b.getWritePointer (0);
    float* r = b.getWritePointer (1);
    const float targetPower = val ("power") >= 0.5f ? 1.0f : 0.0f;
    const float powerStep = 1.0f / juce::jmax (1.0f, (float) (sr * 0.010));
    for (int n = 0; n < b.getNumSamples(); ++n)
    {
        const double dryL = std::isfinite(l[n]) ? (double) l[n] : 0.0;
        const double dryR = std::isfinite(r[n]) ? (double) r[n] : 0.0;
        double wetL = dryL, wetR = dryR;
        if (vl)
        {
            double lat, vert;
            matrix.encode (dryL, dryR, lat, vert);
            lat = chA.process (lat);
            vert = chB.process (vert);
            matrix.decode (lat, vert, wetL, wetR);
            matrix.applySeparation (wetL, wetR, true);
        }
        else
        {
            wetL = chA.process (dryL);
            wetR = chB.process (dryR);
            matrix.applySeparation (wetL, wetR, false);
        }

        // Linear 10 ms crossfade prevents a discontinuity when the front-panel power switch is used.
        if (powerMix < targetPower) powerMix = juce::jmin (targetPower, powerMix + powerStep);
        else if (powerMix > targetPower) powerMix = juce::jmax (targetPower, powerMix - powerStep);
        l[n] = (float) (dryL + (wetL - dryL) * powerMix);
        r[n] = (float) (dryR + (wetR - dryR) * powerMix);
    }
    // Publish lightweight state only. The nonlinear meter-current calculation runs on the GUI timer,
    // never on the real-time audio thread.
    meterControlVoltageL.store((float) chA.controlVoltage(), std::memory_order_relaxed);
    meterControlVoltageR.store((float) chB.controlVoltage(), std::memory_order_relaxed);
    meterPowerLevel.store(powerMix, std::memory_order_relaxed);

    // Publish the gain reduction actually applied by each active channel.
    gainReductionL.store((float) (chA.grDbMeter() * powerMix), std::memory_order_relaxed);
    gainReductionR.store((float) (chB.grDbMeter() * powerMix), std::memory_order_relaxed);
}

void Fairchild670Processor::updateMeterReadings()
{
    auto val = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    meterStageL.balanceOhms = f670::DafxBiasNetwork::balanceOffsetOhms (val ("balanceL"));
    meterStageR.balanceOhms = f670::DafxBiasNetwork::balanceOffsetOhms (val ("balanceR"));
    const int meterSelL = juce::jlimit (0, 2, juce::roundToInt (val ("meterL")));
    const int meterSelR = juce::jlimit (0, 2, juce::roundToInt (val ("meterR")));
    const double power = meterPowerLevel.load (std::memory_order_relaxed);
    meterL.store ((float) (meterStageL.meterReading (meterControlVoltageL.load (std::memory_order_relaxed),
                                                      meterSelL, val ("zeroL") - f670::DafxBiasNetwork::nominalZeroPosition) * power),
                  std::memory_order_relaxed);
    meterR.store ((float) (meterStageR.meterReading (meterControlVoltageR.load (std::memory_order_relaxed),
                                                      meterSelR, val ("zeroR") - f670::DafxBiasNetwork::nominalZeroPosition) * power),
                  std::memory_order_relaxed);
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
