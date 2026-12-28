#pragma once

#include <JuceHeader.h>
#include <atomic>

class StageEngine
{
public:
    StageEngine() = default;

    void prepare(const juce::dsp::ProcessSpec& spec);
    void reset();

    void updateParameters(float panPercent,
                          float faderDb,
                          float reverbPercent,
                          float eqLowDb,
                          float eqMidDb,
                          float eqHighDb,
                          bool isMuted);

    void process(juce::AudioBuffer<float>& buffer);

    float getInputPeakL() const noexcept  { return inputPeakL.load(std::memory_order_relaxed); }
    float getInputPeakR() const noexcept  { return inputPeakR.load(std::memory_order_relaxed); }
    float getOutputPeakL() const noexcept { return outputPeakL.load(std::memory_order_relaxed); }
    float getOutputPeakR() const noexcept { return outputPeakR.load(std::memory_order_relaxed); }

private:
    double currentSampleRate = 44100.0;
    bool prepared = false;

    juce::dsp::IIR::Filter<float> lowShelfL, lowShelfR;
    juce::dsp::IIR::Filter<float> midPeakL, midPeakR;
    juce::dsp::IIR::Filter<float> highShelfL, highShelfR;

    float lastLowDb  = -999.0f;
    float lastMidDb  = -999.0f;
    float lastHighDb = -999.0f;

    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;
    juce::AudioBuffer<float> wetBuffer;

    juce::SmoothedValue<float> panSmoothed;
    juce::SmoothedValue<float> gainSmoothed;
    juce::SmoothedValue<float> reverbMixSmoothed;

    std::atomic<float> inputPeakL  { 0.0f };
    std::atomic<float> inputPeakR  { 0.0f };
    std::atomic<float> outputPeakL { 0.0f };
    std::atomic<float> outputPeakR { 0.0f };
};
