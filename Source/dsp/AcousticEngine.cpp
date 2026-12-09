#include "AcousticEngine.h"
#include <cmath>

namespace donkey::dsp
{
    AcousticEngine::AcousticEngine(std::shared_ptr<const GuitarSampleBank> bank)
        : sampleBank(std::move(bank))
    {
        for (auto& e : stringEnergy)
            e.store(0.0f, std::memory_order_relaxed);
    }

    void AcousticEngine::prepare(double sampleRate, int maxBlockSize)
    {
        hostSampleRate = (sampleRate > 1000.0) ? sampleRate : 48000.0;
        bodyFilter.prepare(hostSampleRate);
        chorus.prepare(hostSampleRate);

        juce::dsp::ProcessSpec spec{};
        spec.sampleRate = hostSampleRate;
        spec.maximumBlockSize = static_cast<juce::uint32>(juce::jmax(64, maxBlockSize));
        spec.numChannels = 2;
        reverb.prepare(spec);

        reverbParams.roomSize = 0.56f;
        reverbParams.damping = 0.42f;
        reverbParams.width = 0.85f;
        reverbParams.freezeMode = 0.0f;
        reverbParams.dryLevel = 1.0f;
        reverbParams.wetLevel = 0.0f;
        reverb.setParameters(reverbParams);

        dryWetTemp.setSize(2, juce::jmax(64, maxBlockSize), false, true, true);
        reset();
    }

    void AcousticEngine::reset()
    {
        for (auto& v : voices)
            v = GuitarVoice{};
        sustainPedalDown = false;
        pitchBendSemitones = 0.0f;
        bodyFilter.reset();
        chorus.reset();
        reverb.reset();

        for (auto& e : stringEnergy)
            e.store(0.0f, std::memory_order_relaxed);
        activeVoiceCount.store(0, std::memory_order_relaxed);
        peakLeft.store(0.0f, std::memory_order_relaxed);
        peakRight.store(0.0f, std::memory_order_relaxed);
        activeMaskLow.store(0, std::memory_order_relaxed);
        activeMaskHigh.store(0, std::memory_order_relaxed);
    }

    float AcousticEngine::readCubicHermite(const float* data, int length, double pos) noexcept
    {
        if (pos < 0.0 || pos >= static_cast<double>(length - 1))
            return 0.0f;

        const int i1 = static_cast<int>(pos);
        const float t = static_cast<float>(pos - static_cast<double>(i1));

        const int i0 = juce::jmax(0, i1 - 1);
        const int i2 = juce::jmin(length - 1, i1 + 1);
        const int i3 = juce::jmin(length - 1, i1 + 2);

        const float y0 = data[i0];
        const float y1 = data[i1];
        const float y2 = data[i2];
        const float y3 = data[i3];

        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

        return ((c3 * t + c2) * t + c1) * t + c0;
    }

    GuitarVoice* AcousticEngine::allocateVoice()
    {
        for (auto& v : voices)
            if (!v.active)
                return &v;

        // Steal oldest choking/releasing voice first, else oldest overall
        GuitarVoice* oldestRelease = nullptr;
        GuitarVoice* oldestAny = &voices[0];

        for (auto& v : voices)
        {
            if (v.state == GuitarVoice::State::Release || v.state == GuitarVoice::State::Choke)
            {
                if (oldestRelease == nullptr || v.ageCounter < oldestRelease->ageCounter)
                    oldestRelease = &v;
            }
            if (v.ageCounter < oldestAny->ageCounter)
                oldestAny = &v;
        }
        return (oldestRelease != nullptr) ? oldestRelease : oldestAny;
    }

    void AcousticEngine::triggerNote(int midiNote, int velocity, int midiChannel, const EngineParameters& params)
    {
        if (sampleBank == nullptr || !sampleBank->isLoaded())
            return;

        const auto match = sampleBank->findSample(params.model, params.style, midiNote, velocity);
        if (match.sample == nullptr || match.sample->audio.getNumSamples() < 4)
            return;

        // Channel 2..7 can explicitly choose string 0..5 if desired (SFZ convention)
        const int strIdx = (midiChannel >= 2 && midiChannel <= 7) ? (midiChannel - 2) : match.stringIndex;

        // 6-String realistic physical choke: plucking a string stops previous ringing on that string
        if (params.stringChoke)
        {
            const float chokeSamples = static_cast<float>(hostSampleRate * 0.018); // 18 ms smooth fret mute
            const float step = 1.0f / juce::jmax(16.0f, chokeSamples);
            for (auto& v : voices)
            {
                if (v.active && v.stringIndex == strIdx && v.state != GuitarVoice::State::Choke)
                {
                    v.state = GuitarVoice::State::Choke;
                    v.chokeStep = step;
                    v.heldByKey = false;
                    v.heldByPedal = false;
                }
            }
        }

        GuitarVoice* voice = allocateVoice();
        *voice = GuitarVoice{};
        voice->active = true;
        voice->sample = match.sample;
        voice->midiNote = midiNote;
        voice->velocity = velocity;
        voice->stringIndex = strIdx;
        voice->heldByKey = true;
        voice->heldByPedal = false;
        voice->ageCounter = ++voiceAgeSeq;

        // Subtle human organic variation (+-3 cents pitch, +-0.8 dB level)
        rngState = rngState * 1664525u + 1013904223u;
        const float rnd1 = static_cast<float>((rngState >> 16) & 0xFFFF) / 32768.0f - 1.0f; // -1..1
        rngState = rngState * 1664525u + 1013904223u;
        const float rnd2 = static_cast<float>((rngState >> 16) & 0xFFFF) / 32768.0f - 1.0f;

        const float microPitch = std::pow(2.0f, (rnd1 * 3.0f) / 1200.0f);
        const float microAmp   = juce::Decibels::decibelsToGain(rnd2 * 0.8f);

        voice->baseIncrement = (match.sample->sampleRate / hostSampleRate) * static_cast<double>(match.pitchRatio * microPitch);
        voice->samplePos = 0.0;

        // Acoustic string stereo placement across -0.28..+0.28 scaled by stereoWidth
        static constexpr std::array<float, 6> kStringPanNorm{ -1.0f, -0.6f, -0.2f, 0.2f, 0.6f, 1.0f };
        const float pan = kStringPanNorm[static_cast<size_t>(juce::jlimit(0, 5, strIdx))] * 0.30f * params.stereoWidth;
        const float angle = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
        voice->panL = std::cos(angle);
        voice->panR = std::sin(angle);

        // Gain calibration: real acoustic samples sit around -14 dBFS average, boost gracefully for DAW headroom
        const float modelBoost = (params.model == GuitarModel::Nylon) ? 1.55f : 1.45f;
        voice->noteGain = match.gainScale * microAmp * modelBoost;

        if (params.pluckAttackMs <= 0.3f)
        {
            voice->state = GuitarVoice::State::Sustain;
            voice->envLevel = 1.0f;
            voice->attackStep = 1.0f;
        }
        else
        {
            voice->state = GuitarVoice::State::Attack;
            voice->envLevel = 0.0f;
            const float attSamples = static_cast<float>(hostSampleRate * (params.pluckAttackMs * 0.001));
            voice->attackStep = 1.0f / juce::jmax(1.0f, attSamples);
        }

        // Release decay factor (exponential tail reaching -60 dB in sustainMs)
        const float relSamples = static_cast<float>(hostSampleRate * (juce::jmax(60.0f, params.sustainMs) * 0.001));
        voice->releaseCoef = std::exp(-6.907755f / relSamples);

        // Update UI telemetry
        lastMidiNote.store(midiNote, std::memory_order_relaxed);
        lastVelocity.store(velocity, std::memory_order_relaxed);
        const float velNorm = juce::jlimit(0.15f, 1.0f, static_cast<float>(velocity) / 127.0f);
        const float prevE = stringEnergy[static_cast<size_t>(strIdx)].load(std::memory_order_relaxed);
        stringEnergy[static_cast<size_t>(strIdx)].store(juce::jmax(prevE, velNorm), std::memory_order_relaxed);
    }

    void AcousticEngine::releaseNote(int midiNote, const EngineParameters& params)
    {
        const float relSamples = static_cast<float>(hostSampleRate * (juce::jmax(60.0f, params.sustainMs) * 0.001));
        const float relCoef = std::exp(-6.907755f / relSamples);

        for (auto& v : voices)
        {
            if (v.active && v.midiNote == midiNote && v.heldByKey)
            {
                v.heldByKey = false;
                if (sustainPedalDown)
                {
                    v.heldByPedal = true;
                }
                else if (v.state != GuitarVoice::State::Choke)
                {
                    v.state = GuitarVoice::State::Release;
                    v.releaseCoef = relCoef;
                }
            }
        }
    }

    void AcousticEngine::releasePedalNotes(const EngineParameters& params)
    {
        const float relSamples = static_cast<float>(hostSampleRate * (juce::jmax(60.0f, params.sustainMs) * 0.001));
        const float relCoef = std::exp(-6.907755f / relSamples);

        for (auto& v : voices)
        {
            if (v.active && v.heldByPedal)
            {
                v.heldByPedal = false;
                if (!v.heldByKey && v.state != GuitarVoice::State::Choke)
                {
                    v.state = GuitarVoice::State::Release;
                    v.releaseCoef = relCoef;
                }
            }
        }
    }

    void AcousticEngine::handleMidiMessage(const juce::MidiMessage& msg, const EngineParameters& params)
    {
        if (msg.isNoteOn())
        {
            triggerNote(msg.getNoteNumber(), msg.getVelocity(), msg.getChannel(), params);
        }
        else if (msg.isNoteOff())
        {
            releaseNote(msg.getNoteNumber(), params);
        }
        else if (msg.isSustainPedalOn())
        {
            sustainPedalDown = true;
        }
        else if (msg.isSustainPedalOff())
        {
            sustainPedalDown = false;
            releasePedalNotes(params);
        }
        else if (msg.isPitchWheel())
        {
            const float norm = static_cast<float>(msg.getPitchWheelValue() - 8192) / 8192.0f;
            pitchBendSemitones = norm * 2.0f; // +-2 semitones
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            sustainPedalDown = false;
            for (auto& v : voices)
            {
                if (v.active)
                {
                    v.state = GuitarVoice::State::Choke;
                    v.chokeStep = 1.0f / juce::jmax(16.0f, static_cast<float>(hostSampleRate * 0.015));
                    v.heldByKey = false;
                    v.heldByPedal = false;
                }
            }
        }
    }

    void AcousticEngine::process(juce::AudioBuffer<float>& output,
                                 const juce::MidiBuffer& midiMessages,
                                 const EngineParameters& params)
    {
        juce::ScopedNoDenormals noDenormals;

        const int numSamples = output.getNumSamples();
        const int numCh = output.getNumChannels();
        if (numSamples <= 0 || numCh <= 0)
            return;

        output.clear();

        auto midiIt = midiMessages.cbegin();
        const auto midiEnd = midiMessages.cend();

        const double pitchBendRatio = std::pow(2.0, static_cast<double>(pitchBendSemitones) / 12.0);
        auto* outL = output.getWritePointer(0);
        auto* outR = (numCh > 1) ? output.getWritePointer(1) : nullptr;

        int pos = 0;
        while (pos < numSamples)
        {
            while (midiIt != midiEnd && (*midiIt).samplePosition <= pos)
            {
                handleMidiMessage((*midiIt).getMessage(), params);
                ++midiIt;
            }

            const int nextEvent = (midiIt != midiEnd) ? juce::jmin(numSamples, (*midiIt).samplePosition) : numSamples;
            const int chunkLen = juce::jmax(1, nextEvent - pos);

            for (auto& v : voices)
            {
                if (!v.active || v.sample == nullptr)
                    continue;

                const float* src = v.sample->audio.getReadPointer(0);
                const int srcLen = v.sample->audio.getNumSamples();
                const double inc = v.baseIncrement * pitchBendRatio;

                for (int i = 0; i < chunkLen; ++i)
                {
                    if (v.samplePos >= static_cast<double>(srcLen - 2))
                    {
                        v.active = false;
                        v.state = GuitarVoice::State::Idle;
                        break;
                    }

                    if (v.state == GuitarVoice::State::Attack)
                    {
                        v.envLevel += v.attackStep;
                        if (v.envLevel >= 1.0f)
                        {
                            v.envLevel = 1.0f;
                            v.state = GuitarVoice::State::Sustain;
                        }
                    }
                    else if (v.state == GuitarVoice::State::Release)
                    {
                        v.envLevel *= v.releaseCoef;
                        if (v.envLevel <= 0.0004f)
                        {
                            v.active = false;
                            v.state = GuitarVoice::State::Idle;
                            break;
                        }
                    }
                    else if (v.state == GuitarVoice::State::Choke)
                    {
                        v.envLevel -= v.chokeStep;
                        if (v.envLevel <= 0.0001f)
                        {
                            v.active = false;
                            v.state = GuitarVoice::State::Idle;
                            break;
                        }
                    }

                    const float s = readCubicHermite(src, srcLen, v.samplePos) * v.envLevel * v.noteGain;
                    const int idx = pos + i;
                    outL[idx] += s * v.panL;
                    if (outR != nullptr)
                        outR[idx] += s * v.panR;

                    v.samplePos += inc;
                }
            }

            pos += chunkLen;
        }

        // Flush any remaining MIDI events stamped at numSamples
        while (midiIt != midiEnd)
        {
            handleMidiMessage((*midiIt).getMessage(), params);
            ++midiIt;
        }

        // Acoustic body resonance & tone EQ
        bodyFilter.updateCoefficients(params.bodyResonance, params.tone);
        bodyFilter.process(output);

        // Stereo chorus
        if (numCh >= 2)
            chorus.process(output, params.chorusMix);

        // Studio acoustic reverb
        if (params.reverbMix > 0.001f && numCh >= 2)
        {
            const float wet = juce::jlimit(0.0f, 1.0f, params.reverbMix) * 0.42f;
            reverbParams.dryLevel = 1.0f - wet * 0.25f;
            reverbParams.wetLevel = wet;
            reverbParams.width = juce::jlimit(0.2f, 1.0f, 0.45f + 0.55f * params.stereoWidth);
            reverb.setParameters(reverbParams);

            juce::dsp::AudioBlock<float> block(output);
            juce::dsp::ProcessContextReplacing<float> ctx(block);
            reverb.process(ctx);
        }

        // Master gain, soft protection limiter & peak metering
        const float masterGain = juce::Decibels::decibelsToGain(params.masterGainDb);
        float pL = 0.0f;
        float pR = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            float l = outL[i] * masterGain;
            // Gentle soft-clip above 0.92 to prevent harsh digital overs
            if (std::abs(l) > 0.92f)
                l = std::tanh(l * 0.92f) / 0.92f;
            outL[i] = l;
            pL = juce::jmax(pL, std::abs(l));

            if (outR != nullptr)
            {
                float r = outR[i] * masterGain;
                if (std::abs(r) > 0.92f)
                    r = std::tanh(r * 0.92f) / 0.92f;
                outR[i] = r;
                pR = juce::jmax(pR, std::abs(r));
            }
            else
            {
                pR = pL;
            }
        }

        peakLeft.store(pL, std::memory_order_relaxed);
        peakRight.store(pR, std::memory_order_relaxed);

        // Update string energy decay & active note bitmask for UI
        const float decayFactor = std::exp(-static_cast<float>(numSamples) / static_cast<float>(hostSampleRate * 0.55));
        for (auto& e : stringEnergy)
        {
            float val = e.load(std::memory_order_relaxed) * decayFactor;
            if (val < 0.002f) val = 0.0f;
            e.store(val, std::memory_order_relaxed);
        }

        int count = 0;
        uint64_t lo = 0;
        uint64_t hi = 0;
        for (const auto& v : voices)
        {
            if (v.active)
            {
                ++count;
                if (v.state == GuitarVoice::State::Attack || v.state == GuitarVoice::State::Sustain)
                {
                    if (v.midiNote < 64)
                        lo |= (uint64_t{ 1 } << v.midiNote);
                    else
                        hi |= (uint64_t{ 1 } << (v.midiNote - 64));
                }
            }
        }
        activeVoiceCount.store(count, std::memory_order_relaxed);
        activeMaskLow.store(lo, std::memory_order_relaxed);
        activeMaskHigh.store(hi, std::memory_order_relaxed);
    }

    float AcousticEngine::getStringEnergy(int strIdx) const noexcept
    {
        if (strIdx < 0 || strIdx >= 6)
            return 0.0f;
        return stringEnergy[static_cast<size_t>(strIdx)].load(std::memory_order_relaxed);
    }

    void AcousticEngine::getActiveNoteMask(uint64_t& low64, uint64_t& high64) const noexcept
    {
        low64 = activeMaskLow.load(std::memory_order_relaxed);
        high64 = activeMaskHigh.load(std::memory_order_relaxed);
    }
}
