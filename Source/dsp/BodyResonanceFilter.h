#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>

namespace donkey::dsp
{
    // Models the wooden acoustic soundboard & Helmholtz cavity resonances
    // plus a smooth master Tone treble-shelf equalizer.
    class BodyResonanceFilter
    {
    public:
        void prepare(double sampleRate)
        {
            sr = (sampleRate > 1000.0) ? sampleRate : 48000.0;
            reset();
            updateCoefficients(0.35f, 0.0f);
        }

        void reset()
        {
            for (auto& ch : helmholtz) ch.reset();
            for (auto& ch : topPlate)  ch.reset();
            for (auto& ch : bridgeWood) ch.reset();
            for (auto& ch : toneShelf) ch.reset();
        }

        void updateCoefficients(float bodyAmount01, float toneNormMinus1To1)
        {
            const float bodyDb = juce::jlimit(0.0f, 1.0f, bodyAmount01);
            const float tone   = juce::jlimit(-1.0f, 1.0f, toneNormMinus1To1);

            if (std::abs(bodyDb - lastBody) < 1e-4f && std::abs(tone - lastTone) < 1e-4f)
                return;

            lastBody = bodyDb;
            lastTone = tone;

            // Dreadnought / Classical body modes:
            // 1) Helmholtz air cavity resonance (~98 Hz)
            // 2) Spruce top monopole mode (~212 Hz)
            // 3) Warm mahogany/rosewood back presence (~445 Hz)
            auto cAir   = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
                sr, 98.0f, 2.2f, juce::Decibels::decibelsToGain(bodyDb * 5.2f));
            auto cTop   = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
                sr, 212.0f, 2.6f, juce::Decibels::decibelsToGain(bodyDb * 4.4f));
            auto cWood  = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
                sr, 445.0f, 1.7f, juce::Decibels::decibelsToGain(bodyDb * 2.5f));
            auto cTone  = juce::dsp::IIR::Coefficients<float>::makeHighShelf(
                sr, 2600.0f, 0.707f, juce::Decibels::decibelsToGain(tone * 8.5f));

            for (size_t ch = 0; ch < 2; ++ch)
            {
                helmholtz[ch].coefficients  = cAir;
                topPlate[ch].coefficients   = cTop;
                bridgeWood[ch].coefficients = cWood;
                toneShelf[ch].coefficients  = cTone;
            }
        }

        void process(juce::AudioBuffer<float>& buffer) noexcept
        {
            const int numCh = juce::jmin(2, buffer.getNumChannels());
            const int numSamples = buffer.getNumSamples();

            for (int ch = 0; ch < numCh; ++ch)
            {
                auto* data = buffer.getWritePointer(ch);
                auto& f1 = helmholtz[static_cast<size_t>(ch)];
                auto& f2 = topPlate[static_cast<size_t>(ch)];
                auto& f3 = bridgeWood[static_cast<size_t>(ch)];
                auto& f4 = toneShelf[static_cast<size_t>(ch)];

                for (int i = 0; i < numSamples; ++i)
                {
                    float x = data[i];
                    x = f1.processSample(x);
                    x = f2.processSample(x);
                    x = f3.processSample(x);
                    x = f4.processSample(x);
                    data[i] = x;
                }
            }
        }

    private:
        double sr = 48000.0;
        float lastBody = -1.0f;
        float lastTone = -99.0f;

        std::array<juce::dsp::IIR::Filter<float>, 2> helmholtz;
        std::array<juce::dsp::IIR::Filter<float>, 2> topPlate;
        std::array<juce::dsp::IIR::Filter<float>, 2> bridgeWood;
        std::array<juce::dsp::IIR::Filter<float>, 2> toneShelf;
    };
}
