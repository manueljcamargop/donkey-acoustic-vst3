#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>

namespace donkey::dsp
{
    // Warm stereo BBD-inspired acoustic doubling chorus with zero audio-thread allocation.
    class AcousticChorus
    {
    public:
        void prepare(double sampleRate)
        {
            sr = (sampleRate > 1000.0) ? sampleRate : 48000.0;
            const int maxDelay = static_cast<int>(sr * 0.05) + 16; // 50 ms
            for (auto& buf : delayBuf)
                buf.assign(static_cast<size_t>(maxDelay), 0.0f);
            bufMaskSize = maxDelay;
            reset();
        }

        void reset()
        {
            for (auto& buf : delayBuf)
                std::fill(buf.begin(), buf.end(), 0.0f);
            writePos = 0;
            lfoPhase = 0.0;
        }

        void process(juce::AudioBuffer<float>& buffer, float mix01) noexcept
        {
            const float wet = juce::jlimit(0.0f, 1.0f, mix01) * 0.55f;
            if (wet <= 0.0005f || bufMaskSize <= 4 || buffer.getNumChannels() < 2)
                return;

            const float dry = 1.0f - wet * 0.35f;
            auto* left  = buffer.getWritePointer(0);
            auto* right = buffer.getWritePointer(1);
            const int n = buffer.getNumSamples();

            const double phaseInc = (2.0 * juce::MathConstants<double>::pi * 0.65) / sr;
            const float baseDelaySamples = static_cast<float>(sr * 0.011); // 11 ms
            const float depthSamples     = static_cast<float>(sr * 0.0038); // +-3.8 ms

            for (int i = 0; i < n; ++i)
            {
                const float inL = left[i];
                const float inR = right[i];

                delayBuf[0][static_cast<size_t>(writePos)] = inL;
                delayBuf[1][static_cast<size_t>(writePos)] = inR;

                const float lfoL = static_cast<float>(std::sin(lfoPhase));
                const float lfoR = static_cast<float>(std::cos(lfoPhase)); // 90 deg quadrature

                const float dL = baseDelaySamples + lfoL * depthSamples;
                const float dR = baseDelaySamples + lfoR * depthSamples;

                const float tapL = readLinear(delayBuf[0], dL);
                const float tapR = readLinear(delayBuf[1], dR);

                left[i]  = dry * inL + wet * (0.7f * tapL + 0.3f * tapR);
                right[i] = dry * inR + wet * (0.7f * tapR + 0.3f * tapL);

                writePos = (writePos + 1) % bufMaskSize;
                lfoPhase += phaseInc;
                if (lfoPhase >= 2.0 * juce::MathConstants<double>::pi)
                    lfoPhase -= 2.0 * juce::MathConstants<double>::pi;
            }
        }

    private:
        float readLinear(const std::vector<float>& buf, float delaySamples) const noexcept
        {
            float r = static_cast<float>(writePos) - delaySamples;
            while (r < 0.0f) r += static_cast<float>(bufMaskSize);
            const int idx0 = static_cast<int>(r) % bufMaskSize;
            const int idx1 = (idx0 + 1) % bufMaskSize;
            const float frac = r - std::floor(r);
            return buf[static_cast<size_t>(idx0)] * (1.0f - frac) + buf[static_cast<size_t>(idx1)] * frac;
        }

        double sr = 48000.0;
        int bufMaskSize = 0;
        int writePos = 0;
        double lfoPhase = 0.0;
        std::array<std::vector<float>, 2> delayBuf;
    };
}
