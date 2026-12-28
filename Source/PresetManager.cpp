#include "PresetManager.h"
#include <cmath>

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& apvtsRef)
    : apvts(apvtsRef)
{
    buildFactoryPresets();
}

void PresetManager::buildFactoryPresets()
{
    factoryPresets = {
        { "Rock Latino - Voz Principal", 0, 0,   0.0f,  2.0f, 25.0f, -2.0f,  2.0f,  3.0f },
        { "Rock Latino - Coros Wide",    0, 1,  70.0f, -2.0f, 40.0f, -3.0f,  0.0f,  2.5f },
        { "Rock Latino - Gtr Solo",      0, 2,  60.0f,  1.0f, 30.0f, -2.0f,  3.0f,  2.0f },
        { "Rock Latino - Gtr Ritmica",   0, 3, -70.0f, -1.5f, 22.0f, -1.5f,  1.5f,  1.0f },
        { "Rock Latino - Bajo Centro",   0, 4,   0.0f,  0.5f,  6.0f,  3.0f,  1.0f, -2.0f },
        { "Rock Latino - Kick Punch",    0, 5,   0.0f,  1.5f,  5.0f,  3.5f, -2.0f,  2.0f },
        { "Rock Latino - Percusion",     0, 7,  65.0f, -1.0f, 28.0f, -2.5f,  1.0f,  3.5f },
        { "Pop Moderno - Voz Air",       1, 0,   0.0f,  2.5f, 22.0f, -2.5f,  1.5f,  4.0f },
        { "Pop Moderno - Teclado",       1, 8, -55.0f, -2.0f, 35.0f, -1.0f,  0.5f,  2.0f },
        { "Metal - Guitarra Wall L",     2, 3, -85.0f,  0.0f, 12.0f, -1.0f,  2.5f,  2.5f },
        { "Balada - Strings Profundo",   3, 9,  45.0f, -2.5f, 55.0f, -2.0f, -1.0f,  2.5f },
        { "Init / Neutral Stage",        0, 0,   0.0f,  0.0f, 20.0f,  0.0f,  0.0f,  0.0f }
    };
}

juce::String PresetManager::getPresetName(int index) const
{
    if (index >= 0 && index < static_cast<int>(factoryPresets.size()))
        return factoryPresets[static_cast<size_t>(index)].name;
    return "Init";
}

void PresetManager::setParamValue(const juce::String& paramID, float plainValue)
{
    if (auto* param = apvts.getParameter(paramID))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(plainValue));
        param->endChangeGesture();
    }
}

void PresetManager::loadPreset(int index)
{
    if (index < 0 || index >= static_cast<int>(factoryPresets.size()))
        return;

    currentPresetIndex = index;
    const auto& p = factoryPresets[static_cast<size_t>(index)];

    setParamValue("style", static_cast<float>(p.styleIndex));
    setParamValue("instrument", static_cast<float>(p.instrumentIndex));
    setParamValue("pan", p.pan);
    setParamValue("fader", p.fader);
    setParamValue("reverb", p.reverb);
    setParamValue("eqLow", p.eqLow);
    setParamValue("eqMid", p.eqMid);
    setParamValue("eqHigh", p.eqHigh);
    setParamValue("mute", 0.0f);
}

void PresetManager::loadNextPreset()
{
    if (factoryPresets.empty()) return;
    loadPreset((currentPresetIndex + 1) % static_cast<int>(factoryPresets.size()));
}

void PresetManager::loadPreviousPreset()
{
    if (factoryPresets.empty()) return;
    int next = currentPresetIndex - 1;
    if (next < 0) next = static_cast<int>(factoryPresets.size()) - 1;
    loadPreset(next);
}

StageProfile PresetManager::getRecommendedProfile(int styleIndex, int instrumentIndex, const juce::String& trackName)
{
    StageProfile prof;
    switch (instrumentIndex)
    {
        case 0: prof = {   0.0f,  2.0f, 25.0f, -2.0f,  2.0f,  3.0f }; break; // Voz Principal
        case 1: prof = {  70.0f, -2.0f, 40.0f, -3.0f,  0.0f,  2.5f }; break; // Coros
        case 2: prof = {  60.0f,  1.0f, 30.0f, -2.0f,  3.0f,  2.0f }; break; // Gtr Solo
        case 3: prof = { -70.0f, -1.5f, 22.0f, -1.5f,  1.5f,  1.0f }; break; // Gtr Ritmica
        case 4: prof = {   0.0f,  0.5f,  6.0f,  3.0f,  1.0f, -2.0f }; break; // Bajo
        case 5: prof = {   0.0f,  1.5f,  5.0f,  3.5f, -2.0f,  2.0f }; break; // Kick / Bateria
        case 6: prof = { -10.0f,  0.5f, 18.0f,  0.5f,  1.5f,  2.5f }; break; // Snare
        case 7: prof = {  65.0f, -1.0f, 28.0f, -2.5f,  1.0f,  3.5f }; break; // Percusion
        case 8: prof = { -55.0f, -1.5f, 32.0f, -1.0f,  0.5f,  2.0f }; break; // Teclado
        case 9: prof = {  45.0f, -2.5f, 50.0f, -2.0f, -1.0f,  2.0f }; break; // Strings / Vientos
        default: break;
    }

    if (styleIndex == 1) // Pop Moderno
    {
        prof.reverb = juce::jlimit(0.0f, 100.0f, prof.reverb + 5.0f);
        prof.eqHigh = juce::jlimit(-12.0f, 12.0f, prof.eqHigh + 1.0f);
    }
    else if (styleIndex == 2) // Metal / Hard Rock
    {
        prof.pan    = juce::jlimit(-100.0f, 100.0f, prof.pan * 1.15f);
        prof.reverb = juce::jlimit(0.0f, 100.0f, prof.reverb * 0.65f);
        prof.eqMid  = juce::jlimit(-12.0f, 12.0f, prof.eqMid + 1.0f);
    }
    else if (styleIndex == 3) // Balada / Acustico
    {
        prof.reverb = juce::jlimit(0.0f, 100.0f, prof.reverb + 15.0f);
        prof.pan    = prof.pan * 0.8f;
    }
    else if (styleIndex == 4) // Electronica / Synth
    {
        prof.reverb = juce::jlimit(0.0f, 100.0f, prof.reverb + 12.0f);
        prof.eqLow  = juce::jlimit(-12.0f, 12.0f, prof.eqLow + 1.0f);
        prof.eqHigh = juce::jlimit(-12.0f, 12.0f, prof.eqHigh + 1.5f);
    }

    // Smart L/R mirroring based on REAPER track name (e.g., "CORO L", "CORO R", "CUERDAS 1", "CUERDAS 2")
    if (trackName.isNotEmpty())
    {
        auto t = trackName.trim().toUpperCase();
        float absPan = std::max(35.0f, std::abs(prof.pan));
        if (t.endsWith(" L") || t.endsWith("_L") || t.endsWith("-L") || t.endsWith(" 1"))
            prof.pan = -absPan;
        else if (t.endsWith(" R") || t.endsWith("_R") || t.endsWith("-R") || t.endsWith(" 2"))
            prof.pan = absPan;
    }

    return prof;
}

void PresetManager::applyAutoProfile(int styleIndex, int instrumentIndex)
{
    const auto prof = getRecommendedProfile(styleIndex, instrumentIndex);
    setParamValue("pan", prof.pan);
    setParamValue("fader", prof.fader);
    setParamValue("reverb", prof.reverb);
    setParamValue("eqLow", prof.eqLow);
    setParamValue("eqMid", prof.eqMid);
    setParamValue("eqHigh", prof.eqHigh);
    setParamValue("mute", 0.0f);
}

void PresetManager::savePresetToFile(juce::Component* parent)
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Guardar Preset AutoMix Stage Studio",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.xml");

    auto flags = juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync(flags, [this](const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file == juce::File{}) return;
        if (!file.hasFileExtension(".xml")) file = file.withFileExtension(".xml");
        auto state = apvts.copyState();
        if (auto xml = state.createXml()) xml->writeTo(file);
    });
    juce::ignoreUnused(parent);
}

void PresetManager::loadPresetFromFile(juce::Component* parent)
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Cargar Preset AutoMix Stage Studio",
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        "*.xml");

    auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    fileChooser->launchAsync(flags, [this](const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (!file.existsAsFile()) return;
        if (auto xml = juce::XmlDocument::parse(file))
        {
            if (xml->hasTagName(apvts.state.getType()))
                apvts.replaceState(juce::ValueTree::fromXml(*xml));
        }
    });
    juce::ignoreUnused(parent);
}
