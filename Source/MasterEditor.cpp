#include "MasterEditor.h"
#include <cmath>

juce::Point<float> MasterRadarComponent::stageToScreen(float panPercent, float reverbPercent) const
{
    auto bounds = getLocalBounds().toFloat().reduced(16.0f);
    float cx = bounds.getCentreX();
    float bottomY = bounds.getBottom() - 24.0f;
    float maxRadius = juce::jmin(bounds.getWidth() * 0.46f, bounds.getHeight() - 48.0f);
    float normPan = juce::jlimit(-1.0f, 1.0f, panPercent * 0.01f);
    float normDepth = juce::jlimit(0.0f, 1.0f, reverbPercent * 0.01f);
    return { cx + normPan * maxRadius, bottomY - (0.12f + normDepth * 0.85f) * maxRadius };
}

void MasterRadarComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient bgGrad(juce::Colour(0xff0b1024), bounds.getCentreX(), bounds.getY(),
                                juce::Colour(0xff070a16), bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill(bgGrad);
    g.fillRoundedRectangle(bounds, 10.0f);
    g.setColour(StageColors::accentBlue.withAlpha(0.6f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.2f);

    auto inner = bounds.reduced(16.0f);
    float cx = inner.getCentreX();
    float bottomY = inner.getBottom() - 24.0f;
    float maxRadius = juce::jmin(inner.getWidth() * 0.46f, inner.getHeight() - 48.0f);

    for (int i = 1; i <= 4; ++i)
    {
        float r = maxRadius * (static_cast<float>(i) / 4.0f);
        juce::Path arc;
        arc.addCentredArc(cx, bottomY, r, r, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
        g.setColour((i % 2 == 0 ? StageColors::accentBlue : StageColors::accentPurple).withAlpha(0.18f));
        g.strokePath(arc, juce::PathStrokeType(1.1f));
    }

    g.setColour(StageColors::accentPurple.withAlpha(0.16f));
    for (float a : { 0.0f, -0.785398f, 0.785398f })
        g.drawLine(cx, bottomY, cx + std::sin(a) * maxRadius, bottomY - std::cos(a) * maxRadius, 1.0f);

    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.setColour(StageColors::textSecondary.withAlpha(0.75f));
    g.drawText("FONDO / REVERB", inner.removeFromTop(16.0f).toNearestInt(), juce::Justification::centred);
    g.drawText("100% IZQ (L)", static_cast<int>(bounds.getX() + 12), static_cast<int>(bottomY - 8), 80, 16, juce::Justification::left);
    g.drawText("100% DER (R)", static_cast<int>(bounds.getRight() - 92), static_cast<int>(bottomY - 8), 80, 16, juce::Justification::right);

    g.setColour(StageColors::accentBlue);
    g.fillEllipse(cx - 5.0f, bottomY - 5.0f, 10.0f, 10.0f);
    g.setColour(StageColors::textSecondary);
    g.drawText("PUESTO DE MEZCLA", static_cast<int>(cx - 65), static_cast<int>(bottomY + 8), 130, 14, juce::Justification::centred);

    auto tracks = StageSharedBridge::getInstance().getActiveTracks();
    if (tracks.empty())
    {
        g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
        g.setColour(StageColors::accentPurple);
        g.drawText("Inserta 'AutoMix Stage Track' en tus pistas para verlas aqui",
                   bounds.toNearestInt(), juce::Justification::centred);
        return;
    }

    if (selectedNodeId == 0)
        selectedNodeId = tracks.front().nodeId;

    const juce::Colour nodePalette[6] = {
        StageColors::accentPurple,
        StageColors::accentBlue,
        StageColors::accentCyan,
        StageColors::accentElec,
        StageColors::clipMagenta,
        juce::Colour(0xff818cf8)
    };

    for (size_t idx = 0; idx < tracks.size(); ++idx)
    {
        const auto& t = tracks[idx];
        auto pt = stageToScreen(t.pan, t.reverb);
        bool isSelected = (t.nodeId == selectedNodeId);
        auto col = nodePalette[idx % 6];

        if (isSelected)
        {
            g.setColour(col.withAlpha(0.28f));
            g.fillEllipse(pt.x - 22.0f, pt.y - 22.0f, 44.0f, 44.0f);
        }

        float r = isSelected ? 13.0f : 10.0f;
        g.setColour(t.mute ? juce::Colours::darkgrey : col);
        g.fillEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);
        g.setColour(isSelected ? juce::Colours::white : col.brighter(0.5f));
        g.drawEllipse(pt.x - r, pt.y - r, r * 2.0f, r * 2.0f, isSelected ? 2.2f : 1.2f);

        g.setFont(juce::Font(juce::FontOptions(isSelected ? 12.0f : 10.5f, isSelected ? juce::Font::bold : juce::Font::plain)));
        g.setColour(isSelected ? StageColors::textPrimary : StageColors::textSecondary);
        g.drawText(t.trackName, static_cast<int>(pt.x - 65), static_cast<int>(pt.y - r - 16), 130, 15, juce::Justification::centred);

        if (isSelected)
        {
            juce::String panStr = std::abs(t.pan) < 1.0f ? "C"
                                : (t.pan < 0.0f ? "L" + juce::String(static_cast<int>(std::round(-t.pan))) + "%"
                                                : "R" + juce::String(static_cast<int>(std::round(t.pan))) + "%");
            g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
            g.setColour(StageColors::accentBlue);
            g.drawText(panStr + " | " + juce::String(t.fader, 1) + " dB",
                       static_cast<int>(pt.x - 65), static_cast<int>(pt.y + r + 2), 130, 14, juce::Justification::centred);
        }
    }
}

void MasterRadarComponent::updateFromMouse(juce::Point<float> pos)
{
    auto inner = getLocalBounds().toFloat().reduced(16.0f);
    float cx = inner.getCentreX();
    float bottomY = inner.getBottom() - 24.0f;
    float maxRadius = juce::jmin(inner.getWidth() * 0.46f, inner.getHeight() - 48.0f);
    if (maxRadius <= 1.0f || selectedNodeId == 0) return;

    float newPan   = juce::jlimit(-100.0f, 100.0f, ((pos.x - cx) / maxRadius) * 100.0f);
    float newDepth = juce::jlimit(0.0f, 100.0f, (((bottomY - pos.y) / maxRadius - 0.12f) / 0.85f) * 100.0f);

    TrackSnapshot t;
    if (StageSharedBridge::getInstance().getTrackById(selectedNodeId, t))
    {
        StageSharedBridge::getInstance().sendRemoteCommand(
            t.nodeId, t.styleIndex, t.instrumentIndex,
            newPan, t.fader, newDepth,
            t.eqLow, t.eqMid, t.eqHigh, t.mute);
    }
    repaint();
}

void MasterRadarComponent::mouseDown(const juce::MouseEvent& e)
{
    auto tracks = StageSharedBridge::getInstance().getActiveTracks();
    float bestDist = 28.0f;
    uint64_t hitId = 0;
    for (const auto& t : tracks)
    {
        float d = stageToScreen(t.pan, t.reverb).getDistanceFrom(e.position);
        if (d < bestDist) { bestDist = d; hitId = t.nodeId; }
    }
    if (hitId != 0)
    {
        selectedNodeId = hitId;
        if (onSelectionChanged) onSelectionChanged(selectedNodeId);
    }
    if (selectedNodeId != 0)
    {
        isDragging = true;
        updateFromMouse(e.position);
    }
}

void MasterRadarComponent::mouseDrag(const juce::MouseEvent& e) { if (isDragging) updateFromMouse(e.position); }
void MasterRadarComponent::mouseUp(const juce::MouseEvent&) { isDragging = false; }

MasterLedMeter::MasterLedMeter(const juce::String& titleText, const juce::String& badgeText)
    : title(titleText), badge(badgeText) {}

void MasterLedMeter::setLevels(float leftPeak, float rightPeak)
{
    levelL = juce::jmax(leftPeak, levelL * 0.84f);
    levelR = juce::jmax(rightPeak, levelR * 0.84f);
    repaint();
}

void MasterLedMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    auto header = area.removeFromTop(16.0f);
    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.setColour(StageColors::accentBlue);
    g.drawText(title, header.toNearestInt(), juce::Justification::left);
    g.setColour(StageColors::accentPurple);
    g.drawText(badge, header.toNearestInt(), juce::Justification::right);

    auto drawBar = [&](juce::Rectangle<float> barRect, float peak)
    {
        g.setColour(juce::Colour(0xff141c38));
        g.fillRoundedRectangle(barRect, 3.0f);
        float db = juce::Decibels::gainToDecibels(juce::jmax(peak, 0.0001f), -60.0f);
        float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const int numSegs = 36;
        float segW = (barRect.getWidth() - static_cast<float>(numSegs - 1) * 2.0f) / static_cast<float>(numSegs);
        int litSegs = static_cast<int>(std::round(norm * static_cast<float>(numSegs)));
        for (int i = 0; i < numSegs; ++i)
        {
            juce::Rectangle<float> seg(barRect.getX() + static_cast<float>(i) * (segW + 2.0f),
                                       barRect.getY() + 1.0f, segW, barRect.getHeight() - 2.0f);
            g.setColour(i < litSegs ? (i >= 32 ? StageColors::clipMagenta : (i >= 22 ? StageColors::accentPurple : StageColors::accentBlue))
                                    : juce::Colour(0xff1e2749));
            g.fillRoundedRectangle(seg, 1.5f);
        }
    };

    area.removeFromTop(3.0f);
    drawBar(area.removeFromTop(8.0f), levelL);
    area.removeFromTop(4.0f);
    drawBar(area.removeFromTop(8.0f), levelR);
}

AutoMixStageMasterEditor::AutoMixStageMasterEditor(AutoMixStageMasterProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&stageLAF);
    setSize(980, 630);

    styleBox.addItemList({ "Rock Latino", "Pop Moderno", "Metal / Hard Rock", "Balada / Acustico", "Electronica / Synth" }, 1);
    addAndMakeVisible(styleBox);
    styleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.getAPVTS(), "masterStyle", styleBox);

    autoAllButton.setColour(juce::TextButton::buttonColourId, StageColors::borderBlue);
    autoAllButton.onClick = [this]
    {
        audioProcessor.applyAutoStageAll(juce::jmax(0, styleBox.getSelectedItemIndex()));
        syncControlsFromSelectedTrack();
    };
    addAndMakeVisible(autoAllButton);

    masterRadar.onSelectionChanged = [this](uint64_t) { syncControlsFromSelectedTrack(); };
    addAndMakeVisible(masterRadar);
    addAndMakeVisible(masterMeter);

    instrumentBox.addItemList({ "Voz Principal", "Coros / Harmonies", "Guitarra Solo", "Guitarra Ritmica",
                                "Bajo Electrico", "Bateria Kick", "Bateria Snare", "Percusion",
                                "Teclado / Piano", "Strings / Vientos" }, 1);
    instrumentBox.onChange = [this] { if (!isSyncingUI) pushControlsToSelectedTrack(); };
    addAndMakeVisible(instrumentBox);

    resetBtn.onClick = [this]
    {
        TrackSnapshot t;
        if (StageSharedBridge::getInstance().getTrackById(masterRadar.getSelectedNodeId(), t))
        {
            StageSharedBridge::getInstance().sendRemoteCommand(
                t.nodeId, t.styleIndex, t.instrumentIndex,
                0.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f, false);
            syncControlsFromSelectedTrack();
        }
    };
    addAndMakeVisible(resetBtn);

    muteBtn.setClickingTogglesState(true);
    muteBtn.onClick = [this] { if (!isSyncingUI) pushControlsToSelectedTrack(); };
    addAndMakeVisible(muteBtn);

    setupKnob(panSlider,    panTitle,    panVal,    "Panorama",    StageColors::accentBlue,   0.0, -100.0, 100.0, 0.1);
    setupKnob(faderSlider,  faderTitle,  faderVal,  "Fader",       StageColors::accentElec,   0.0,  -24.0,  12.0, 0.1);
    setupKnob(reverbSlider, reverbTitle, reverbVal, "Reverb",      StageColors::accentPurple, 20.0,   0.0, 100.0, 0.1);
    setupKnob(eqLowSlider,  eqLowTitle,  eqLowVal,  "Bajos 150Hz", StageColors::accentPurple, 0.0,  -12.0,  12.0, 0.1);
    setupKnob(eqMidSlider,  eqMidTitle,  eqMidVal,  "Medios 1.2k", StageColors::accentBlue,   0.0,  -12.0,  12.0, 0.1);
    setupKnob(eqHighSlider, eqHighTitle, eqHighVal, "Agudos 6k",   StageColors::accentElec,   0.0,  -12.0,  12.0, 0.1);

    auto setupQuick = [this](juce::TextButton& btn, int idx) {
        addAndMakeVisible(btn);
        btn.onClick = [this, idx] { applyQuickReference(idx); };
    };
    setupQuick(quickVozBtn, 0); setupQuick(quickSoloBtn, 2); setupQuick(quickRitmBtn, 3);
    setupQuick(quickBajoBtn, 4); setupQuick(quickKickBtn, 5); setupQuick(quickPercBtn, 7);

    startTimerHz(30);
}

AutoMixStageMasterEditor::~AutoMixStageMasterEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void AutoMixStageMasterEditor::setupKnob(juce::Slider& slider, juce::Label& titleLbl, juce::Label& valueLbl,
                                         const juce::String& title, juce::Colour accent, double defaultVal,
                                         double minV, double maxV, double stepV)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRange(minV, maxV, stepV);
    slider.setDoubleClickReturnValue(true, defaultVal);
    slider.setColour(juce::Slider::rotarySliderFillColourId, accent);
    slider.onValueChange = [this] { if (!isSyncingUI) pushControlsToSelectedTrack(); };
    addAndMakeVisible(slider);

    titleLbl.setText(title, juce::dontSendNotification);
    titleLbl.setJustificationType(juce::Justification::centred);
    titleLbl.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    titleLbl.setColour(juce::Label::textColourId, StageColors::textSecondary);
    addAndMakeVisible(titleLbl);

    valueLbl.setJustificationType(juce::Justification::centred);
    valueLbl.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    valueLbl.setColour(juce::Label::textColourId, StageColors::accentBlue);
    addAndMakeVisible(valueLbl);
}

void AutoMixStageMasterEditor::syncControlsFromSelectedTrack()
{
    TrackSnapshot t;
    if (!StageSharedBridge::getInstance().getTrackById(masterRadar.getSelectedNodeId(), t))
    {
        auto tracks = StageSharedBridge::getInstance().getActiveTracks();
        if (tracks.empty()) return;
        masterRadar.setSelectedNodeId(tracks.front().nodeId);
        t = tracks.front();
    }

    isSyncingUI = true;
    panSlider.setValue(t.pan, juce::dontSendNotification);
    faderSlider.setValue(t.fader, juce::dontSendNotification);
    reverbSlider.setValue(t.reverb, juce::dontSendNotification);
    eqLowSlider.setValue(t.eqLow, juce::dontSendNotification);
    eqMidSlider.setValue(t.eqMid, juce::dontSendNotification);
    eqHighSlider.setValue(t.eqHigh, juce::dontSendNotification);
    muteBtn.setToggleState(t.mute, juce::dontSendNotification);
    instrumentBox.setSelectedItemIndex(t.instrumentIndex, juce::dontSendNotification);
    isSyncingUI = false;
}

void AutoMixStageMasterEditor::pushControlsToSelectedTrack()
{
    uint64_t targetId = masterRadar.getSelectedNodeId();
    if (targetId == 0) return;

    StageSharedBridge::getInstance().sendRemoteCommand(
        targetId,
        juce::jmax(0, styleBox.getSelectedItemIndex()),
        juce::jmax(0, instrumentBox.getSelectedItemIndex()),
        static_cast<float>(panSlider.getValue()),
        static_cast<float>(faderSlider.getValue()),
        static_cast<float>(reverbSlider.getValue()),
        static_cast<float>(eqLowSlider.getValue()),
        static_cast<float>(eqMidSlider.getValue()),
        static_cast<float>(eqHighSlider.getValue()),
        muteBtn.getToggleState());
}

void AutoMixStageMasterEditor::applyQuickReference(int instrumentIndex)
{
    TrackSnapshot t;
    if (StageSharedBridge::getInstance().getTrackById(masterRadar.getSelectedNodeId(), t))
    {
        int sIdx = juce::jmax(0, styleBox.getSelectedItemIndex());
        auto prof = PresetManager::getRecommendedProfile(sIdx, instrumentIndex, t.trackName);
        StageSharedBridge::getInstance().sendRemoteCommand(
            t.nodeId, sIdx, instrumentIndex,
            prof.pan, prof.fader, prof.reverb,
            prof.eqLow, prof.eqMid, prof.eqHigh, false);
        syncControlsFromSelectedTrack();
    }
}

void AutoMixStageMasterEditor::timerCallback()
{
    syncControlsFromSelectedTrack();
    masterMeter.setLevels(audioProcessor.getMasterPeakL(), audioProcessor.getMasterPeakR());

    panVal.setText(juce::String(panSlider.getValue(), 1) + " %", juce::dontSendNotification);
    faderVal.setText(juce::String(faderSlider.getValue(), 1) + " dB", juce::dontSendNotification);
    reverbVal.setText(juce::String(reverbSlider.getValue(), 1) + " %", juce::dontSendNotification);
    eqLowVal.setText(juce::String(eqLowSlider.getValue(), 1) + " dB", juce::dontSendNotification);
    eqMidVal.setText(juce::String(eqMidSlider.getValue(), 1) + " dB", juce::dontSendNotification);
    eqHighVal.setText(juce::String(eqHighSlider.getValue(), 1) + " dB", juce::dontSendNotification);

    masterRadar.repaint();
    repaint(14, 12, getWidth() - 28, 120);
}

void AutoMixStageMasterEditor::paint(juce::Graphics& g)
{
    g.fillAll(StageColors::bgDark);

    auto tracks = StageSharedBridge::getInstance().getActiveTracks();

    juce::Rectangle<float> headerRect(14.0f, 12.0f, static_cast<float>(getWidth() - 28), 64.0f);
    g.setColour(StageColors::panelBg);
    g.fillRoundedRectangle(headerRect, 10.0f);
    g.setColour(StageColors::accentBlue.withAlpha(0.8f));
    g.drawRoundedRectangle(headerRect, 10.0f, 1.5f);

    juce::Rectangle<float> logoRect(26.0f, 23.0f, 42.0f, 42.0f);
    juce::ColourGradient logoGrad(StageColors::accentBlue, logoRect.getX(), logoRect.getY(),
                                  StageColors::accentPurple, logoRect.getRight(), logoRect.getBottom(), false);
    g.setGradientFill(logoGrad);
    g.fillRoundedRectangle(logoRect, 10.0f);
    g.setColour(juce::Colours::white.withAlpha(0.9f));
    g.drawEllipse(logoRect.reduced(8.0f), 2.0f);
    g.drawEllipse(logoRect.reduced(14.0f), 1.5f);

    g.setFont(juce::Font(juce::FontOptions(19.0f, juce::Font::bold)));
    g.setColour(StageColors::accentBlue);
    g.drawText("AutoMix Stage Master", 80, 19, 260, 24, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    g.setColour(StageColors::accentPurple);
    g.drawText("CONTROL GENERAL  |  " + juce::String(tracks.size()) + " Pistas Conectadas",
               80, 44, 300, 16, juce::Justification::left);

    juce::Rectangle<float> leftPanel(14.0f, 88.0f, 550.0f, 500.0f);
    g.setColour(StageColors::panelBg);
    g.fillRoundedRectangle(leftPanel, 10.0f);
    g.setColour(StageColors::borderBlue.withAlpha(0.6f));
    g.drawRoundedRectangle(leftPanel, 10.0f, 1.2f);

    g.setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
    g.setColour(StageColors::textPrimary);
    g.drawText("Escenario General 2D (Todas las Pistas)", 28, 98, 300, 20, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::plain)));
    g.setColour(StageColors::textSecondary);
    g.drawText("Clic y arrastra cualquier pista", 330, 99, 220, 18, juce::Justification::right);

    juce::Rectangle<float> meterBox(28.0f, 512.0f, 522.0f, 62.0f);
    g.setColour(StageColors::cardBg);
    g.fillRoundedRectangle(meterBox, 8.0f);
    g.setColour(StageColors::borderPurple.withAlpha(0.45f));
    g.drawRoundedRectangle(meterBox, 8.0f, 1.0f);

    juce::Rectangle<float> rightPanel(578.0f, 88.0f, 388.0f, 500.0f);
    g.setColour(StageColors::panelBg);
    g.fillRoundedRectangle(rightPanel, 10.0f);
    g.setColour(StageColors::borderPurple.withAlpha(0.65f));
    g.drawRoundedRectangle(rightPanel, 10.0f, 1.2f);

    juce::String stripTitle = "Sin pista seleccionada";
    TrackSnapshot sel;
    if (StageSharedBridge::getInstance().getTrackById(masterRadar.getSelectedNodeId(), sel))
        stripTitle = "Pista: " + sel.trackName;

    g.setFont(juce::Font(juce::FontOptions(13.5f, juce::Font::bold)));
    g.setColour(StageColors::textPrimary);
    g.drawText(stripTitle, 594, 98, 220, 20, juce::Justification::left);

    auto drawSubCard = [&](juce::Rectangle<float> r, const juce::String& heading) {
        g.setColour(StageColors::cardBg);
        g.fillRoundedRectangle(r, 8.0f);
        g.setColour(StageColors::borderBlue.withAlpha(0.4f));
        g.drawRoundedRectangle(r, 8.0f, 1.0f);
        g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        g.setColour(StageColors::accentPurple);
        g.drawText(heading, static_cast<int>(r.getX() + 12), static_cast<int>(r.getY() + 8), 240, 16, juce::Justification::left);
    };

    drawSubCard({ 592.0f, 134.0f, 360.0f, 146.0f }, "POSICION & NIVEL (REMOTO)");
    drawSubCard({ 592.0f, 292.0f, 360.0f, 146.0f }, "ECUALIZADOR 3 BANDAS (REMOTO)");
    drawSubCard({ 592.0f, 450.0f, 360.0f, 124.0f }, "REFERENCIA RAPIDA");

    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::plain)));
    g.setColour(StageColors::textSecondary.withAlpha(0.75f));
    g.drawText("AutoMix Stage Master VST3  |  Audio 100% Transparente (Bus Controller)", 16, 598, 520, 20, juce::Justification::left);
    g.drawText("Doble clic en perilla para resetear", getWidth() - 280, 598, 264, 20, juce::Justification::right);
}

void AutoMixStageMasterEditor::resized()
{
    styleBox.setBounds(690, 28, 150, 30);
    autoAllButton.setBounds(848, 28, 108, 30);

    masterRadar.setBounds(28, 128, 522, 374);
    masterMeter.setBounds(40, 522, 498, 42);

    instrumentBox.setBounds(592, 96, 218, 26);
    resetBtn.setBounds(818, 96, 64, 26);
    muteBtn.setBounds(888, 96, 64, 26);

    auto layoutKnob = [](juce::Slider& s, juce::Label& t, juce::Label& v, int x, int y) {
        s.setBounds(x + 14, y, 76, 76);
        t.setBounds(x, y + 76, 104, 16);
        v.setBounds(x, y + 93, 104, 16);
    };
    layoutKnob(panSlider, panTitle, panVal, 604, 162);
    layoutKnob(faderSlider, faderTitle, faderVal, 718, 162);
    layoutKnob(reverbSlider, reverbTitle, reverbVal, 832, 162);
    layoutKnob(eqLowSlider, eqLowTitle, eqLowVal, 604, 320);
    layoutKnob(eqMidSlider, eqMidTitle, eqMidVal, 718, 320);
    layoutKnob(eqHighSlider, eqHighTitle, eqHighVal, 832, 320);

    const int qx = 604, qy1 = 482, qy2 = 524, qw = 108, qh = 30;
    quickVozBtn.setBounds(qx, qy1, qw, qh);
    quickSoloBtn.setBounds(qx + 114, qy1, qw, qh);
    quickRitmBtn.setBounds(qx + 228, qy1, qw, qh);
    quickBajoBtn.setBounds(qx, qy2, qw, qh);
    quickKickBtn.setBounds(qx + 114, qy2, qw, qh);
    quickPercBtn.setBounds(qx + 228, qy2, qw, qh);
}
