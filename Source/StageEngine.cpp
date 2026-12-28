#include "StageEngine.h"
#include <cmath>

void StageEngine::prepare(const juce::dsp::ProcessSpec& spec)
{
    currentSampleRate = spec.sampleRate > 0.0 ? spec.sampleRate : 44100.0;

    juce::dsp::ProcessSpec monoSpec;
    monoSpec.sampleRate = currentSampleRate;
    monoSpec.maximumBlockSize = spec.maximumBlockSize;
    monoSpec.numChannels = 1;

    lowShelfL.prepare(monoSpec);
    lowShelfR.prepare(monoSpec);
    midPeakL.prepare(monoSpec);
    midPeakR.prepare(monoSpec);
    highShelfL.prepare(monoSpec);
    highShelfR.prepare(monoSpec);

    reverb.prepare(spec);
    reverbParams.roomSize   = 0.62f;
    reverbParams.damping    = 0.48f;
    reverbParams.width      = 1.0f;
    reverbParams.freezeMode = 0.0f;
    reverbParams.wetLevel   = 1.0f;
    reverbParams.dryLevel   = 0.0f;
    reverb.setParameters(reverbParams);

    wetBuffer.setSize(2, static_cast<int>(spec.maximumBlockSize));
    wetBuffer.clear();

    panSmoothed.reset(currentSampleRate, 0.02);
    gainSmoothed.reset(currentSampleRate, 0.02);
    reverbMixSmoothed.reset(currentSampleRate, 0.03);

    panSmoothed.setCurrentAndTargetValue(0.0f);
    gainSmoothed.setCurrentAndTargetValue(1.0f);
    reverbMixSmoothed.setCurrentAndTargetValue(0.20f);

    lastLowDb  = -999.0f;
    lastMidDb  = -999.0f;
    lastHighDb = -999.0f;

    prepared = true;
    reset();
}

void StageEngine::reset()
{
    lowShelfL.reset();
    lowShelfR.reset();
    midPeakL.reset();
    midPeakR.reset();
    highShelfL.reset();
    highShelfR.reset();
    reverb.reset();
    wetBuffer.clear();

    inputPeakL.store(0.0f, std::memory_order_relaxed);
    inputPeakR.store(0.0f, std::memory_order_relaxed);
    outputPeakL.store(0.0f, std::memory_order_relaxed);
    outputPeakR.store(0.0f, std::memory_order_relaxed);
}

void StageEngine::updateParameters(float panPercent,
                                   float faderDb,
                                   float reverbPercent,
                                   float eqLowDb,
                                   float eqMidDb,
                                   float eqHighDb,
                                   bool isMuted)
{
    if (!prepared)
        return;

    const float clampedPan = juce::jlimit(-100.0f, 100.0f, panPercent) * 0.01f;
    const float targetGain = isMuted ? 0.0f : juce::Decibels::decibelsToGain(juce::jlimit(-24.0f, 12.0f, faderDb));
    const float targetRev  = juce::jlimit(0.0f, 100.0f, reverbPercent) * 0.01f;

    panSmoothed.setTargetValue(clampedPan);
    gainSmoothed.setTargetValue(targetGain);
    reverbMixSmoothed.setTargetValue(targetRev);

    reverbParams.roomSize = juce::jmap(targetRev, 0.0f, 1.0f, 0.38f, 0.85f);
    reverbParams.damping  = juce::jmap(targetRev, 0.0f, 1.0f, 0.65f, 0.30f);
    reverb.setParameters(reverbParams);

    if (std::abs(eqLowDb - lastLowDb) > 0.01f)
    {
        auto coeffs = juce::dsp::IIR::Coefficients<float>::makeLowShelf(
            currentSampleRate, 150.0f, 0.707f, juce::Decibels::decibelsToGain(eqLowDb));
        *lowShelfL.coefficients = *coeffs;
        *lowShelfR.coefficients = *coeffs;
        lastLowDb = eqLowDb;
    }

    if (std::abs(eqMidDb - lastMidDb) > 0.01f)
    {
        auto coeffs = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            currentSampleRate, 1200.0f, 1.0f, juce::Decibels::decibelsToGain(eqMidDb));
        *midPeakL.coefficients = *coeffs;
        *midPeakR.coefficients = *coeffs;
        lastMidDb = eqMidDb;
    }

    if (std::abs(eqHighDb - lastHighDb) > 0.01f)
    {
        auto coeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf(
            currentSampleRate, 6000.0f, 0.707f, juce::Decibels::decibelsToGain(eqHighDb));
        *highShelfL.coefficients = *coeffs;
        *highShelfR.coefficients = *coeffs;
        lastHighDb = eqHighDb;
    }
}

void StageEngine::process(juce::AudioBuffer<float>& buffer)
{
    if (!prepared || buffer.getNumSamples() == 0)
        return;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    float inL = buffer.getMagnitude(0, 0, numSamples);
    float inR = numChannels > 1 ? buffer.getMagnitude(1, 0, numSamples) : inL;
    inputPeakL.store(inL, std::memory_order_relaxed);
    inputPeakR.store(inR, std::memory_order_relaxed);

    if (wetBuffer.getNumSamples() < numSamples)
        wetBuffer.setSize(2, numSamples, false, false, true);

    auto* left = buffer.getWritePointer(0);
    auto* right = numChannels > 1 ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        float sL = lowShelfL.processSample(left[i]);
        sL = midPeakL.processSample(sL);
        sL = highShelfL.processSample(sL);
        left[i] = sL;

        if (right != nullptr)
        {
            float sR = lowShelfR.processSample(right[i]);
            sR = midPeakR.processSample(sR);
            sR = highShelfR.processSample(sR);
            right[i] = sR;
        }
    }

    auto* wetL = wetBuffer.getWritePointer(0);
    auto* wetR = wetBuffer.getWritePointer(1);

    for (int i = 0; i < numSamples; ++i)
    {
        const float pan = panSmoothed.getNextValue();
        const float angle = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
        const float panGainL = std::cos(angle) * 1.41421356f;
        const float panGainR = std::sin(angle) * 1.41421356f;

        const float inSampleL = left[i];
        const float inSampleR = right != nullptr ? right[i] : inSampleL;

        const float pannedL = inSampleL * panGainL;
        const float pannedR = inSampleR * panGainR;

        left[i] = pannedL;
        if (right != nullptr)
            right[i] = pannedR;

        wetL[i] = pannedL;
        wetR[i] = pannedR;
    }

    juce::dsp::AudioBlock<float> wetBlock(wetBuffer.getArrayOfWritePointers(), 2, static_cast<size_t>(numSamples));
    juce::dsp::ProcessContextReplacing<float> wetContext(wetBlock);
    reverb.process(wetContext);

    for (int i = 0; i < numSamples; ++i)
    {
        const float revMix = reverbMixSmoothed.getNextValue();
        const float gain   = gainSmoothed.getNextValue();
        const float dryAmt = 1.0f - (revMix * 0.45f);
        const float wetAmt = revMix * 0.75f;

        left[i] = (left[i] * dryAmt + wetL[i] * wetAmt) * gain;
        if (right != nullptr)
            right[i] = (right[i] * dryAmt + wetR[i] * wetAmt) * gain;
    }

    float outL = buffer.getMagnitude(0, 0, numSamples);
    float outR = numChannels > 1 ? buffer.getMagnitude(1, 0, numSamples) : outL;
    outputPeakL.store(outL, std::memory_order_relaxed);
    outputPeakR.store(outR, std::memory_order_relaxed);
}
