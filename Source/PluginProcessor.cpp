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
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "acThr" + suffix, 1 }, panelName + " THRESHOLD", NormalisableRange<float> (0.f, 10.f), 10.f));
        l.add (std::make_unique<AudioParameterChoice>(ParameterID { "timeC" + suffix, 1 }, panelName + " TIME CONSTANT", StringArray { "1", "2", "3", "4", "5", "6" }, 2));
        l.add (std::make_unique<AudioParameterChoice>(ParameterID { "meter" + suffix, 1 }, panelName + " METERING", StringArray { "BAL", "ZERO", "BAL" }, 1));
    }
    // Small front-panel screwdriver trimmers beneath each metering selector.
    l.add (std::make_unique<AudioParameterFloat>(ParameterID { "balanceL", 1 }, "LEFT-LAT BALANCE", NormalisableRange<float>(-50.0f, 50.0f, 0.1f), 0.0f));
    l.add (std::make_unique<AudioParameterFloat>(ParameterID { "zeroL", 1 }, "LEFT-LAT ZERO", NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.0f));
    l.add (std::make_unique<AudioParameterFloat>(ParameterID { "balanceR", 1 }, "RIGHT-VERT BALANCE", NormalisableRange<float>(-50.0f, 50.0f, 0.1f), 0.0f));
    l.add (std::make_unique<AudioParameterFloat>(ParameterID { "zeroR", 1 }, "RIGHT-VERT ZERO", NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.0f));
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

void Fairchild670Processor::prepareToPlay (double s, int samplesPerBlock)
{
    sr = std::isfinite(s) && s > 0.0 ? s : 44100.0;
    double processingSampleRate = sr;
    powerMix = apvts.getRawParameterValue ("power")->load() >= 0.5f ? 1.0f : 0.0f;
    modeMix = apvts.getRawParameterValue ("mode")->load() >= 0.5f ? 1.0f : 0.0f;
    // Recalibration hook: optional key=value file, read here (never on the audio thread). See docs/16_CALIBRATION.md.
    f670::Calibration cal;
    const auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                       .getChildFile ("CRAY LDR").getChildFile ("Fairchild670").getChildFile ("calibration.cfg");
    if (f.existsAsFile()) cal.fromText (f.loadFileAsString().toStdString());

    // Only the nonlinear experimental tube path requires 8x FIR oversampling.
    // The legacy static path stays zero-latency and avoids unnecessary CPU load.
    if (std::isfinite(cal.tubePathEnabled) && cal.tubePathEnabled >= 0.5 && cal.tubePathEnabled <= 1.0) {
        oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
            2, oversamplingOrder,
            juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple,
            true, true);
        oversampling->initProcessing(static_cast<size_t>(juce::jmax(1, samplesPerBlock)));
        oversampling->reset();
        setLatencySamples(juce::roundToInt(oversampling->getLatencyInSamples()));
        processingSampleRate = sr * static_cast<double>(oversampling->getOversamplingFactor());
    } else {
        oversampling.reset();
        setLatencySamples(0);
    }

    matrix.sIn = cal.matrixScale;
    meterStageL.zpp = meterStageR.zpp = cal.zpp;
    meterStageL.B = meterStageR.B = cal.bPlus;
    meterStageL.rk = meterStageR.rk = cal.rk;
    chLeft.prepare (processingSampleRate, cal); chRight.prepare (processingSampleRate, cal);
    chLat.prepare (processingSampleRate, cal); chVert.prepare (processingSampleRate, cal); // allocate tables and warm tube lookup outside processBlock
}

void Fairchild670Processor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    if (b.getNumChannels() < 2) return;
    juce::dsp::AudioBlock<float> inputBlock (b);
    auto processingBlock = oversampling ? oversampling->processSamplesUp (inputBlock) : inputBlock;
    const double processingSampleRate = sr * (oversampling ? static_cast<double>(oversampling->getOversamplingFactor()) : 1.0);
    auto val = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const auto gainL = (int) val ("inGainL"), gainR = (int) val ("inGainR");
    const auto thrL = val ("acThrL"), thrR = val ("acThrR");
    const auto timeL = 1 + (int) val ("timeCL"), timeR = 1 + (int) val ("timeCR");
    const auto balL = val ("balanceL"), balR = val ("balanceR");
    chLeft.setControls (gainL, thrL, timeL, balL); chLat.setControls (gainL, thrL, timeL, balL);
    chRight.setControls (gainR, thrR, timeR, balR); chVert.setControls (gainR, thrR, timeR, balR);
    const float targetMode = val ("mode") > 0.5f ? 1.0f : 0.0f;
    float* l = processingBlock.getChannelPointer (0);
    float* r = processingBlock.getChannelPointer (1);
    const float targetPower = val ("power") >= 0.5f ? 1.0f : 0.0f;
    const float powerStep = 1.0f / juce::jmax (1.0f, (float) (processingSampleRate * 0.010));
    for (int n = 0; n < (int) processingBlock.getNumSamples(); ++n)
    {
        const double dryL = l[n], dryR = r[n];
        double lrL = chLeft.process (dryL);
        double lrR = chRight.process (dryR);
        double lat, vert, msL, msR;
        matrix.encode (dryL, dryR, lat, vert);
        lat = chLat.process (lat);
        vert = chVert.process (vert);
        matrix.decode (lat, vert, msL, msR);

        // Independent 10 ms mode crossfade avoids clicks and preserves each topology's
        // detector/release history while the other mode is selected.
        if (modeMix < targetMode) modeMix = juce::jmin (targetMode, modeMix + powerStep);
        else if (modeMix > targetMode) modeMix = juce::jmax (targetMode, modeMix - powerStep);
        const double wetL = lrL + (msL - lrL) * modeMix;
        const double wetR = lrR + (msR - lrR) * modeMix;

        // Linear 10 ms crossfade prevents a discontinuity when the front-panel power switch is used.
        if (powerMix < targetPower) powerMix = juce::jmin (targetPower, powerMix + powerStep);
        else if (powerMix > targetPower) powerMix = juce::jmax (targetPower, powerMix - powerStep);
        l[n] = (float) (dryL + (wetL - dryL) * powerMix);
        r[n] = (float) (dryR + (wetR - dryR) * powerMix);
    }
    if (oversampling) oversampling->processSamplesDown (inputBlock);

    // The original selector reads plate-current bank A, a zero/null position, or bank B.
    // The zero-pot value is an internal calibration offset; the meter's final VU scale remains uncalibrated.
    meterStageL.balanceOhms = val("balanceL");
    meterStageR.balanceOhms = val("balanceR");
    const int meterSelL = juce::jlimit(0, 2, juce::roundToInt(val("meterL")));
    const int meterSelR = juce::jlimit(0, 2, juce::roundToInt(val("meterR")));
    const double vcLeft = chLeft.controlVoltage() + (chLat.controlVoltage() - chLeft.controlVoltage()) * modeMix;
    const double vcRight = chRight.controlVoltage() + (chVert.controlVoltage() - chRight.controlVoltage()) * modeMix;
    meterL.store((float) (meterStageL.meterReading(vcLeft, meterSelL, val("zeroL")) * powerMix));
    meterR.store((float) (meterStageR.meterReading(vcRight, meterSelR, val("zeroR")) * powerMix));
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
