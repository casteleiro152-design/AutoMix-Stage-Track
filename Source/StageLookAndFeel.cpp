#include "StageLookAndFeel.h"

StageLookAndFeel::StageLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, StageColors::bgDark);
    setColour(juce::Label::textColourId, StageColors::textPrimary);
    setColour(juce::ComboBox::backgroundColourId, StageColors::cardBg);
    setColour(juce::ComboBox::textColourId, StageColors::textPrimary);
    setColour(juce::ComboBox::outlineColourId, StageColors::borderBlue);
    setColour(juce::ComboBox::arrowColourId, StageColors::accentBlue);
    setColour(juce::PopupMenu::backgroundColourId, StageColors::panelBg);
    setColour(juce::PopupMenu::textColourId, StageColors::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, StageColors::borderPurple);
    setColour(juce::TextButton::buttonColourId, StageColors::cardBg);
    setColour(juce::TextButton::buttonOnColourId, StageColors::borderBlue);
    setColour(juce::TextButton::textColourOffId, StageColors::textPrimary);
    setColour(juce::TextButton::textColourOnId, StageColors::textPrimary);
}

void StageLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                        int x, int y, int width, int height,
                                        float sliderPos,
                                        float rotaryStartAngle,
                                        float rotaryEndAngle,
                                        juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                         static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
    auto radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    auto centre = bounds.getCentre();
    auto angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    juce::Path track;
    track.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff1e2948));
    g.strokePath(track, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto accentColour = slider.findColour(juce::Slider::rotarySliderFillColourId);
    if (accentColour.isTransparent())
        accentColour = StageColors::accentBlue;

    juce::Path valueArc;
    valueArc.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour(accentColour.withAlpha(0.28f));
    g.strokePath(valueArc, juce::PathStrokeType(8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(accentColour);
    g.strokePath(valueArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto innerRadius = radius - 6.0f;
    juce::ColourGradient grad(juce::Colour(0xff1e2544), centre.x, centre.y - innerRadius,
                              juce::Colour(0xff0b0f22), centre.x, centre.y + innerRadius, false);
    g.setGradientFill(grad);
    g.fillEllipse(centre.x - innerRadius, centre.y - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f);

    g.setColour(StageColors::borderPurple.withAlpha(0.55f));
    g.drawEllipse(centre.x - innerRadius, centre.y - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f, 1.2f);

    juce::Path pointer;
    auto pointerLen = innerRadius * 0.65f;
    pointer.addRoundedRectangle(-1.6f, -innerRadius + 3.0f, 3.2f, pointerLen, 1.5f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centre.x, centre.y));
    g.setColour(StageColors::textPrimary);
    g.fillPath(pointer);
}

void StageLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                            juce::Button& button,
                                            const juce::Colour& backgroundColour,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    const float corner = 6.0f;

    auto base = button.getToggleState()
        ? button.findColour(juce::TextButton::buttonOnColourId)
        : backgroundColour;

    if (shouldDrawButtonAsDown)
        base = base.brighter(0.2f);
    else if (shouldDrawButtonAsHighlighted)
        base = base.brighter(0.1f);

    if (button.getToggleState())
    {
        juce::ColourGradient grad(StageColors::borderPurple, bounds.getX(), bounds.getY(),
                                  StageColors::borderBlue, bounds.getRight(), bounds.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(bounds, corner);
        g.setColour(StageColors::accentBlue.withAlpha(0.9f));
        g.drawRoundedRectangle(bounds, corner, 1.3f);
    }
    else
    {
        g.setColour(base);
        g.fillRoundedRectangle(bounds, corner);
        g.setColour(StageColors::borderPurple.withAlpha(shouldDrawButtonAsHighlighted ? 0.9f : 0.45f));
        g.drawRoundedRectangle(bounds, corner, 1.1f);
    }
}

void StageLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool,
                                    int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(StageColors::cardBg);
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(StageColors::borderBlue.withAlpha(0.75f));
    g.drawRoundedRectangle(bounds, 6.0f, 1.2f);

    juce::Path arrow;
    float cx = static_cast<float>(width) - 14.0f;
    float cy = static_cast<float>(height) * 0.5f;
    arrow.startNewSubPath(cx - 4.0f, cy - 2.0f);
    arrow.lineTo(cx, cy + 3.0f);
    arrow.lineTo(cx + 4.0f, cy - 2.0f);
    g.setColour(StageColors::accentBlue);
    g.strokePath(arrow, juce::PathStrokeType(1.8f));
    juce::ignoreUnused(box);
}

juce::Font StageLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
{
    return juce::Font(juce::FontOptions(juce::jmin(12.5f, static_cast<float>(buttonHeight) * 0.55f), juce::Font::bold));
}

juce::Font StageLookAndFeel::getComboBoxFont(juce::ComboBox&)
{
    return juce::Font(juce::FontOptions(12.5f, juce::Font::bold));
}
