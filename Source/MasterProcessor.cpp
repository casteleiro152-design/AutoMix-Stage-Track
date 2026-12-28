#include "MasterProcessor.h"
#include "MasterEditor.h"

AutoMixStageMasterProcessor::AutoMixStageMasterProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "MASTER_PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout AutoMixStageMasterProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("masterStyle", 1), "Estilo General",
        juce::StringArray{ "Rock Latino", "Pop Moderno", "Metal / Hard Rock", "Balada / Acustico", "Electronica / Synth" }, 0));
    return { params.begin(), params.end() };
}

void AutoMixStageMasterProcessor::prepareToPlay(double, int)
{
    masterPeakL.store(0.0f, std::memory_order_relaxed);
    masterPeakR.store(0.0f, std::memory_order_relaxed);
}

void AutoMixStageMasterProcessor::releaseResources()
{
    masterPeakL.store(0.0f, std::memory_order_relaxed);
    masterPeakR.store(0.0f, std::memory_order_relaxed);
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AutoMixStageMasterProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}
#endif

void AutoMixStageMasterProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    // 100% Transparent pass-through: never alters audio, only meters the Master Bus
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples > 0 && numChannels > 0)
    {
        float pL = buffer.getMagnitude(0, 0, numSamples);
        float pR = numChannels > 1 ? buffer.getMagnitude(1, 0, numSamples) : pL;
        masterPeakL.store(pL, std::memory_order_relaxed);
        masterPeakR.store(pR, std::memory_order_relaxed);
    }
}

void AutoMixStageMasterProcessor::applyAutoStageAll(int styleIndex)
{
    auto tracks = StageSharedBridge::getInstance().getActiveTracks();
    for (const auto& t : tracks)
    {
        int instIdx = StageSharedBridge::detectInstrumentFromName(t.trackName);
        if (t.instrumentIndex != 0)
            instIdx = t.instrumentIndex;

        auto prof = PresetManager::getRecommendedProfile(styleIndex, instIdx, t.trackName);
        StageSharedBridge::getInstance().sendRemoteCommand(
            t.nodeId, styleIndex, instIdx,
            prof.pan, prof.fader, prof.reverb,
            prof.eqLow, prof.eqMid, prof.eqHigh, false);
    }
}

juce::AudioProcessorEditor* AutoMixStageMasterProcessor::createEditor()
{
    return new AutoMixStageMasterEditor(*this);
}

void AutoMixStageMasterProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void AutoMixStageMasterProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AutoMixStageMasterProcessor();
}
