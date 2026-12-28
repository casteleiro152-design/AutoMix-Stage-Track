#include "TrackProcessor.h"
#include "TrackEditor.h"

AutoMixStageTrackProcessor::AutoMixStageTrackProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout()),
      presetManager(apvts)
{
    nodeId = StageSharedBridge::getInstance().registerTrack("Track");
    startTimerHz(30);
}

AutoMixStageTrackProcessor::~AutoMixStageTrackProcessor()
{
    stopTimer();
    StageSharedBridge::getInstance().unregisterTrack(nodeId);
}

juce::AudioProcessorValueTreeState::ParameterLayout AutoMixStageTrackProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("pan", 1), "Panorama",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("fader", 1), "Fader",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("reverb", 1), "Reverb",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 20.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("eqLow", 1), "Bajos 150Hz",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("eqMid", 1), "Medios 1.2k",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("eqHigh", 1), "Agudos 6k",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("mute", 1), "Mute", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("style", 1), "Estilo",
        juce::StringArray{ "Rock Latino", "Pop Moderno", "Metal / Hard Rock", "Balada / Acustico", "Electronica / Synth" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("instrument", 1), "Instrumento",
        juce::StringArray{ "Voz Principal", "Coros / Harmonies", "Guitarra Solo", "Guitarra Ritmica",
                           "Bajo Electrico", "Bateria Kick", "Bateria Snare", "Percusion",
                           "Teclado / Piano", "Strings / Vientos" }, 0));

    return { params.begin(), params.end() };
}

void AutoMixStageTrackProcessor::updateTrackProperties(const TrackProperties& properties)
{
    if (properties.name.has_value() && properties.name->isNotEmpty())
    {
        const juce::String newName = *properties.name;
        {
            const juce::ScopedLock sl(nameLock);
            currentTrackName = newName;
        }

        if (!hasAutoDetectedInstrument)
        {
            hasAutoDetectedInstrument = true;
            int detected = StageSharedBridge::detectInstrumentFromName(newName);
            juce::MessageManager::callAsync([this, detected]()
            {
                setParameterPlain("instrument", static_cast<float>(detected));
            });
        }
    }
}

juce::String AutoMixStageTrackProcessor::getTrackName() const
{
    const juce::ScopedLock sl(nameLock);
    return currentTrackName;
}

void AutoMixStageTrackProcessor::setParameterPlain(const juce::String& paramID, float plainValue)
{
    if (auto* p = apvts.getParameter(paramID))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(plainValue));
        p->endChangeGesture();
    }
}

void AutoMixStageTrackProcessor::timerCallback()
{
    // 1. Apply any remote command sent by AutoMix Stage Master
    TrackSnapshot cmd;
    if (StageSharedBridge::getInstance().consumePendingRemote(nodeId, cmd))
    {
        setParameterPlain("style", static_cast<float>(cmd.styleIndex));
        setParameterPlain("instrument", static_cast<float>(cmd.instrumentIndex));
        setParameterPlain("pan", cmd.pan);
        setParameterPlain("fader", cmd.fader);
        setParameterPlain("reverb", cmd.reverb);
        setParameterPlain("eqLow", cmd.eqLow);
        setParameterPlain("eqMid", cmd.eqMid);
        setParameterPlain("eqHigh", cmd.eqHigh);
        setParameterPlain("mute", cmd.mute ? 1.0f : 0.0f);
    }

    // 2. Publish current state + heartbeat to shared memory
    StageSharedBridge::getInstance().publishTrackState(
        nodeId,
        getTrackName(),
        static_cast<int>(apvts.getRawParameterValue("style")->load()),
        static_cast<int>(apvts.getRawParameterValue("instrument")->load()),
        apvts.getRawParameterValue("pan")->load(),
        apvts.getRawParameterValue("fader")->load(),
        apvts.getRawParameterValue("reverb")->load(),
        apvts.getRawParameterValue("eqLow")->load(),
        apvts.getRawParameterValue("eqMid")->load(),
        apvts.getRawParameterValue("eqHigh")->load(),
        apvts.getRawParameterValue("mute")->load() > 0.5f);
}

void AutoMixStageTrackProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());
    stageEngine.prepare(spec);
}

void AutoMixStageTrackProcessor::releaseResources()
{
    stageEngine.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool AutoMixStageTrackProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif

void AutoMixStageTrackProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const float pan    = apvts.getRawParameterValue("pan")->load();
    const float fader  = apvts.getRawParameterValue("fader")->load();
    const float reverb = apvts.getRawParameterValue("reverb")->load();
    const float eqLow  = apvts.getRawParameterValue("eqLow")->load();
    const float eqMid  = apvts.getRawParameterValue("eqMid")->load();
    const float eqHigh = apvts.getRawParameterValue("eqHigh")->load();
    const bool  mute   = apvts.getRawParameterValue("mute")->load() > 0.5f;

    stageEngine.updateParameters(pan, fader, reverb, eqLow, eqMid, eqHigh, mute);
    stageEngine.process(buffer);
}

juce::AudioProcessorEditor* AutoMixStageTrackProcessor::createEditor()
{
    return new AutoMixStageTrackEditor(*this);
}

void AutoMixStageTrackProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void AutoMixStageTrackProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
    {
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AutoMixStageTrackProcessor();
}
