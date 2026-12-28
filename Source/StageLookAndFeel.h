#pragma once

#include <JuceHeader.h>

namespace StageColors
{
    inline const juce::Colour bgDark        (0xff080b18);
    inline const juce::Colour panelBg       (0xff0e1328);
    inline const juce::Colour cardBg        (0xff131936);
    inline const juce::Colour borderPurple  (0xff6d28d9);
    inline const juce::Colour borderBlue    (0xff2563eb);
    inline const juce::Colour accentPurple  (0xffa855f7);
    inline const juce::Colour accentBlue    (0xff00b4ff);
    inline const juce::Colour accentElec    (0xff3b82f6);
    inline const juce::Colour accentCyan    (0xff22d3ee);
    inline const juce::Colour textPrimary   (0xfff0f4ff);
    inline const juce::Colour textSecondary (0xff94a3b8);
    inline const juce::Colour clipMagenta   (0xffec4899);
}

class StageLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StageLookAndFeel();

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
};
