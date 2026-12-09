#include "GuitarSampleBank.h"
#include "BinaryData.h"
#include <cmath>

namespace donkey::dsp
{
    GuitarSampleBank::GuitarSampleBank()
    {
        for (auto& row : steelMap) row.fill(nullptr);
        for (auto& row : nylonMap) row.fill(nullptr);
        loadAll();
    }

    int GuitarSampleBank::parseStringIndex(const juce::String& token) noexcept
    {
        if (token == "StringLowE")  return 0;
        if (token == "StringA")     return 1;
        if (token == "StringD")     return 2;
        if (token == "StringG")     return 3;
        if (token == "StringB")     return 4;
        if (token == "StringHighE") return 5;
        return 0;
    }

    int GuitarSampleBank::parseMidiNote(const juce::String& noteStr) noexcept
    {
        if (noteStr.length() < 2)
            return -1;

        int baseSemitone = -1;
        switch (noteStr[0])
        {
            case 'C': baseSemitone = 0; break;
            case 'D': baseSemitone = 2; break;
            case 'E': baseSemitone = 4; break;
            case 'F': baseSemitone = 5; break;
            case 'G': baseSemitone = 7; break;
            case 'A': baseSemitone = 9; break;
            case 'B': baseSemitone = 11; break;
            default: return -1;
        }

        int pos = 1;
        if (noteStr[pos] == 's' || noteStr[pos] == '#')
        {
            baseSemitone += 1;
            ++pos;
        }
        else if (noteStr[pos] == 'b')
        {
            baseSemitone -= 1;
            ++pos;
        }

        const int octave = noteStr.substring(pos).getIntValue();
        const int midi = (octave + 1) * 12 + baseSemitone;
        return juce::jlimit(0, 127, midi);
    }

    int GuitarSampleBank::getPreferredStringForNote(int midiNote) noexcept
    {
        // Standard guitar tuning in first position:
        // E2(40)..G#2(44) -> Low E (0)
        // A2(45)..C#3(49) -> A (1)
        // D3(50)..F#3(54) -> D (2)
        // G3(55)..A#3(58) -> G (3)
        // B3(59)..D#4(63) -> B (4)
        // E4(64)+         -> High E (5)
        if (midiNote < 45) return 0;
        if (midiNote < 50) return 1;
        if (midiNote < 55) return 2;
        if (midiNote < 59) return 3;
        if (midiNote < 64) return 4;
        return 5;
    }

    void GuitarSampleBank::loadAll()
    {
        juce::OggVorbisAudioFormat oggFormat;

        for (int i = 0; i < DonKeyAssets::namedResourceListSize; ++i)
        {
            const juce::String origName(DonKeyAssets::originalFilenames[i]);
            if (!origName.endsWithIgnoreCase(".ogg"))
                continue;

            const bool isSteel = origName.startsWith("INSGuitarSteel_");
            const bool isNylon = origName.startsWith("INSGuitarNylon_");
            if (!isSteel && !isNylon)
                continue;

            // Example: INSGuitarSteel_StringLowE_Vel01_E2_01.ogg
            //          INSGuitarNylon_StringLowE_Vel01Finger_E2_01.ogg
            const auto stem = origName.upToLastOccurrenceOf(".", false, false);
            const auto parts = juce::StringArray::fromTokens(stem, "_", "");
            if (parts.size() < 4)
                continue;

            const int strIdx = parseStringIndex(parts[1]);
            const juce::String velTok = parts[2];
            int velLayer = 0;
            if (velTok.contains("Vel01"))      velLayer = 0;
            else if (velTok.contains("Vel02")) velLayer = 1;
            else if (velTok.contains("Vel03")) velLayer = 2;

            const int midiNote = parseMidiNote(parts[3]);
            if (midiNote < 0 || midiNote > 127)
                continue;

            int dataSize = 0;
            const char* dataPtr = DonKeyAssets::getNamedResource(DonKeyAssets::namedResourceList[i], dataSize);
            if (dataPtr == nullptr || dataSize <= 0)
                continue;

            auto memStream = std::make_unique<juce::MemoryInputStream>(dataPtr, static_cast<size_t>(dataSize), false);
            std::unique_ptr<juce::AudioFormatReader> reader(oggFormat.createReaderFor(memStream.release(), true));
            if (reader == nullptr || reader->lengthInSamples <= 0)
                continue;

            auto sample = std::make_unique<GuitarSample>();
            sample->midiNote = midiNote;
            sample->stringIndex = strIdx;
            sample->velLayer = velLayer;
            sample->sampleRate = reader->sampleRate;

            const int numSamples = static_cast<int>(reader->lengthInSamples);
            sample->audio.setSize(1, numSamples, false, false, true);
            reader->read(&sample->audio, 0, numSamples, 0, true, false);

            // Normalize silent/click tail slightly with gentle 2ms fade-in if needed?
            // Keep original studio transient untouched; ensure end 4ms fades cleanly to zero.
            const int fadeOut = juce::jmin(192, numSamples);
            auto* ch = sample->audio.getWritePointer(0);
            for (int k = 0; k < fadeOut; ++k)
                ch[numSamples - 1 - k] *= static_cast<float>(k) / static_cast<float>(fadeOut);

            const GuitarSample* rawPtr = sample.get();
            if (isSteel)
            {
                steelSamples.push_back(std::move(sample));
                steelMap[static_cast<size_t>(midiNote)][static_cast<size_t>(velLayer)] = rawPtr;
            }
            else
            {
                nylonSamples.push_back(std::move(sample));
                nylonMap[static_cast<size_t>(midiNote)][static_cast<size_t>(velLayer)] = rawPtr;
            }
        }

        loaded = (!steelSamples.empty() || !nylonSamples.empty());
    }

    SampleMatch GuitarSampleBank::findSample(GuitarModel model, PlayStyle style, int midiNote, int velocity) const noexcept
    {
        SampleMatch out;
        const int clampedNote = juce::jlimit(0, 127, midiNote);
        const int clampedVel  = juce::jlimit(1, 127, velocity);
        out.stringIndex = getPreferredStringForNote(clampedNote);

        const auto& map = (model == GuitarModel::Steel) ? steelMap : nylonMap;

        // Velocity layer selection matching Meta Open Sound SFZ specification
        int layer = 0;
        float layerGain = 1.0f;

        if (style == PlayStyle::Finger)
        {
            layer = 0;
            // Smooth dynamic scaling across velocity 1..127
            layerGain = 0.45f + 0.55f * (static_cast<float>(clampedVel) / 127.0f);
        }
        else if (style == PlayStyle::Pick)
        {
            if (clampedVel <= 64)
            {
                layer = 1;
                const float t = static_cast<float>(clampedVel - 1) / 63.0f;
                layerGain = 0.65f + 0.35f * t;
            }
            else
            {
                layer = 2;
                const float t = static_cast<float>(clampedVel - 65) / 62.0f;
                layerGain = 0.72f + 0.28f * t;
            }
        }
        else // Auto Dynamic (3 layers)
        {
            if (clampedVel <= 48)
            {
                layer = 0;
                const float t = static_cast<float>(clampedVel - 1) / 47.0f;
                layerGain = 0.68f + 0.32f * t;
            }
            else if (clampedVel <= 96)
            {
                layer = 1;
                const float t = static_cast<float>(clampedVel - 49) / 47.0f;
                layerGain = 0.72f + 0.28f * t;
            }
            else
            {
                layer = 2;
                const float t = static_cast<float>(clampedVel - 97) / 30.0f;
                layerGain = 0.74f + 0.26f * t;
            }
        }

        // Exact note lookup first
        const GuitarSample* found = map[static_cast<size_t>(clampedNote)][static_cast<size_t>(layer)];
        if (found == nullptr)
        {
            // Try adjacent velocity layers at exact note
            for (int l = 0; l < 3 && found == nullptr; ++l)
                found = map[static_cast<size_t>(clampedNote)][static_cast<size_t>(l)];
        }

        if (found != nullptr)
        {
            out.sample = found;
            out.pitchRatio = 1.0f;
            out.gainScale = layerGain;
            out.stringIndex = found->stringIndex;
            return out;
        }

        // Fallback: search nearest sampled pitch (e.g. if playing below E2 or above C6)
        int bestDist = 999;
        const GuitarSample* nearest = nullptr;
        for (int n = 0; n < 128; ++n)
        {
            const GuitarSample* candidate = map[static_cast<size_t>(n)][static_cast<size_t>(layer)];
            if (candidate == nullptr)
            {
                for (int l = 0; l < 3 && candidate == nullptr; ++l)
                    candidate = map[static_cast<size_t>(n)][static_cast<size_t>(l)];
            }
            if (candidate != nullptr)
            {
                const int d = std::abs(n - clampedNote);
                if (d < bestDist)
                {
                    bestDist = d;
                    nearest = candidate;
                }
            }
        }

        if (nearest != nullptr)
        {
            out.sample = nearest;
            out.pitchRatio = std::pow(2.0f, static_cast<float>(clampedNote - nearest->midiNote) / 12.0f);
            out.gainScale = layerGain;
            out.stringIndex = getPreferredStringForNote(clampedNote);
        }

        return out;
    }
}
