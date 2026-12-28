#pragma once

#include <JuceHeader.h>
#include "TrackProcessor.h"
#include "StageLookAndFeel.h"

class TrackRadarComponent : public juce::Component
{
public:
    explicit TrackRadarComponent(AutoMixStageTrackProcessor& proc);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    AutoMixStageTrackProcessor& processor;
    bool isDragging = false;

    void updateFromMouse(juce::Point<float> pos);
    juce::Point<float> stageToScreen(float panPercent, float reverbPercent) const;
};

class TrackLedMeter : public juce::Component
{
public:
    TrackLedMeter(const juce::String& titleText, const juce::String& badgeText);
    void setLevels(float leftPeak, float rightPeak);
    void paint(juce::Graphics& g) override;

private:
    juce::String title, badge;
    float levelL = 0.0f, levelR = 0.0f;
};

class AutoMixStageTrackEditor : public juce::AudioProcessorEditor,
                                private juce::Timer
{
public:
    explicit AutoMixStageTrackEditor(AutoMixStageTrackProcessor&);
    ~AutoMixStageTrackEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& slider, juce::Label& titleLbl, juce::Label& valueLbl,
                   const juce::String& title, juce::Colour accent, double defaultVal);
    void updateKnobLabels();
    void applyQuickReference(int instrumentIndex);
    void refreshPresetBox();

    AutoMixStageTrackProcessor& audioProcessor;
    StageLookAndFeel stageLAF;

    juce::ComboBox styleBox, instrumentBox;
    juce::TextButton autoButton { "AUTO" };

    juce::TextButton prevPresetBtn { "<" }, nextPresetBtn { ">" };
    juce::ComboBox presetBox;
    juce::TextButton savePresetBtn { "SAVE" }, loadPresetBtn { "LOAD" };

    TrackRadarComponent stageRadar;
    TrackLedMeter inputMeter  { "ENTRADA L/R", "IN" };
    TrackLedMeter outputMeter { "SALIDA STAGE L/R", "OUT" };

    juce::TextButton resetBtn { "RESET" }, muteBtn { "MUTE" };

    juce::Slider panSlider, faderSlider, reverbSlider;
    juce::Label  panTitle, faderTitle, reverbTitle;
    juce::Label  panVal, faderVal, reverbVal;

    juce::Slider eqLowSlider, eqMidSlider, eqHighSlider;
    juce::Label  eqLowTitle, eqMidTitle, eqHighTitle;
    juce::Label  eqLowVal, eqMidVal, eqHighVal;

    juce::TextButton quickVozBtn { "Voz" }, quickSoloBtn { "Gtr Solo" }, quickRitmBtn { "Gtr Ritm" };
    juce::TextButton quickBajoBtn { "Bajo" }, quickKickBtn { "Kick" }, quickPercBtn { "Percusion" };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAtt> panAtt, faderAtt, reverbAtt, eqLowAtt, eqMidAtt, eqHighAtt;
    std::unique_ptr<ButtonAtt> muteAtt;
    std::unique_ptr<ComboAtt>  styleAtt, instrumentAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoMixStageTrackEditor)
};
