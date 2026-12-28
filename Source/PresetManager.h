#pragma once

#include <JuceHeader.h>
#include <vector>

struct StagePreset
{
    juce::String name;
    int styleIndex = 0;
    int instrumentIndex = 0;
    float pan = 0.0f;
    float fader = 0.0f;
    float reverb = 20.0f;
    float eqLow = 0.0f;
    float eqMid = 0.0f;
    float eqHigh = 0.0f;
};

struct StageProfile
{
    float pan = 0.0f;
    float fader = 0.0f;
    float reverb = 20.0f;
    float eqLow = 0.0f;
    float eqMid = 0.0f;
    float eqHigh = 0.0f;
};

class PresetManager
{
public:
    explicit PresetManager(juce::AudioProcessorValueTreeState& apvtsRef);

    const std::vector<StagePreset>& getFactoryPresets() const noexcept { return factoryPresets; }
    int getNumPresets() const noexcept { return static_cast<int>(factoryPresets.size()); }
    int getCurrentPresetIndex() const noexcept { return currentPresetIndex; }
    juce::String getPresetName(int index) const;

    void loadPreset(int index);
    void loadNextPreset();
    void loadPreviousPreset();

    void applyAutoProfile(int styleIndex, int instrumentIndex);
    static StageProfile getRecommendedProfile(int styleIndex, int instrumentIndex, const juce::String& trackName = {});

    void savePresetToFile(juce::Component* parent);
    void loadPresetFromFile(juce::Component* parent);

private:
    juce::AudioProcessorValueTreeState& apvts;
    std::vector<StagePreset> factoryPresets;
    int currentPresetIndex = 0;
    std::unique_ptr<juce::FileChooser> fileChooser;

    void setParamValue(const juce::String& paramID, float plainValue);
    void buildFactoryPresets();
};
