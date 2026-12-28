#pragma once

#include <JuceHeader.h>
#include "StageEngine.h"
#include "StageSharedMem.h"
#include "PresetManager.h"

class AutoMixStageTrackProcessor : public juce::AudioProcessor,
                                   private juce::Timer
{
public:
    AutoMixStageTrackProcessor();
    ~AutoMixStageTrackProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
   #endif

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void updateTrackProperties(const TrackProperties& properties) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    StageEngine& getEngine() noexcept { return stageEngine; }
    PresetManager& getPresetManager() noexcept { return presetManager; }

    uint64_t getNodeId() const noexcept { return nodeId; }
    juce::String getTrackName() const;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    void timerCallback() override;
    void setParameterPlain(const juce::String& paramID, float plainValue);

    juce::AudioProcessorValueTreeState apvts;
    StageEngine stageEngine;
    PresetManager presetManager;

    uint64_t nodeId = 0;
    mutable juce::CriticalSection nameLock;
    juce::String currentTrackName { "Track" };
    bool hasAutoDetectedInstrument = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoMixStageTrackProcessor)
};
