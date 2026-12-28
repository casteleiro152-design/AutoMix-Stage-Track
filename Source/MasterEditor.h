#pragma once

#include <JuceHeader.h>
#include "MasterProcessor.h"
#include "StageLookAndFeel.h"
#include <functional>

class MasterRadarComponent : public juce::Component
{
public:
    MasterRadarComponent() = default;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

    uint64_t getSelectedNodeId() const noexcept { return selectedNodeId; }
    void setSelectedNodeId(uint64_t id) noexcept { selectedNodeId = id; repaint(); }

    std::function<void(uint64_t)> onSelectionChanged;

private:
    uint64_t selectedNodeId = 0;
    bool isDragging = false;

    void updateFromMouse(juce::Point<float> pos);
    juce::Point<float> stageToScreen(float panPercent, float reverbPercent) const;
};

class MasterLedMeter : public juce::Component
{
public:
    MasterLedMeter(const juce::String& titleText, const juce::String& badgeText);
    void setLevels(float leftPeak, float rightPeak);
    void paint(juce::Graphics& g) override;

private:
    juce::String title, badge;
    float levelL = 0.0f, levelR = 0.0f;
};

class AutoMixStageMasterEditor : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit AutoMixStageMasterEditor(AutoMixStageMasterProcessor&);
    ~AutoMixStageMasterEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& slider, juce::Label& titleLbl, juce::Label& valueLbl,
                   const juce::String& title, juce::Colour accent, double defaultVal,
                   double minV, double maxV, double stepV);
    void syncControlsFromSelectedTrack();
    void pushControlsToSelectedTrack();
    void applyQuickReference(int instrumentIndex);

    AutoMixStageMasterProcessor& audioProcessor;
    StageLookAndFeel stageLAF;
    bool isSyncingUI = false;

    juce::ComboBox styleBox;
    juce::TextButton autoAllButton { "AUTO ALL" };

    MasterRadarComponent masterRadar;
    MasterLedMeter masterMeter { "MASTER BUS L/R", "BUS" };

    juce::ComboBox instrumentBox;
    juce::TextButton resetBtn { "RESET" }, muteBtn { "MUTE" };

    juce::Slider panSlider, faderSlider, reverbSlider;
    juce::Label  panTitle, faderTitle, reverbTitle;
    juce::Label  panVal, faderVal, reverbVal;

    juce::Slider eqLowSlider, eqMidSlider, eqHighSlider;
    juce::Label  eqLowTitle, eqMidTitle, eqHighTitle;
    juce::Label  eqLowVal, eqMidVal, eqHighVal;

    juce::TextButton quickVozBtn { "Voz" }, quickSoloBtn { "Gtr Solo" }, quickRitmBtn { "Gtr Ritm" };
    juce::TextButton quickBajoBtn { "Bajo" }, quickKickBtn { "Kick" }, quickPercBtn { "Percusion" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> styleAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoMixStageMasterEditor)
};
