#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <memory>
#include <vector>

namespace donkey::dsp
{
    enum class GuitarModel : int
    {
        Steel = 0,
        Nylon = 1
    };

    enum class PlayStyle : int
    {
        Auto = 0,
        Finger = 1,
        Pick = 2
    };

    struct GuitarSample
    {
        int midiNote = 60;
        int stringIndex = 0; // 0=Low E, 1=A, 2=D, 3=G, 4=B, 5=High E
        int velLayer = 0;    // 0=soft/finger, 1=medium/light-pick, 2=hard/firm-pick
        double sampleRate = 48000.0;
        juce::AudioBuffer<float> audio; // Mono PCM float
    };

    struct SampleMatch
    {
        const GuitarSample* sample = nullptr;
        float gainScale = 1.0f;
        float pitchRatio = 1.0f;
        int stringIndex = 0;
    };

    class GuitarSampleBank
    {
    public:
        GuitarSampleBank();

        bool isLoaded() const noexcept { return loaded; }
        int getSteelSampleCount() const noexcept { return static_cast<int>(steelSamples.size()); }
        int getNylonSampleCount() const noexcept { return static_cast<int>(nylonSamples.size()); }

        // Finds best matching sample (or nearest pitch-shifted fallback for out-of-range notes)
        SampleMatch findSample(GuitarModel model, PlayStyle style, int midiNote, int velocity) const noexcept;

        // Maps any MIDI note to the physical guitar string index (0=LowE..5=HighE)
        static int getPreferredStringForNote(int midiNote) noexcept;

    private:
        void loadAll();
        static int parseMidiNote(const juce::String& noteStr) noexcept;
        static int parseStringIndex(const juce::String& strToken) noexcept;

        std::vector<std::unique_ptr<GuitarSample>> steelSamples;
        std::vector<std::unique_ptr<GuitarSample>> nylonSamples;

        // Fast lookup tables: [midiNote 0..127][velLayer 0..2] -> GuitarSample*
        std::array<std::array<const GuitarSample*, 3>, 128> steelMap{};
        std::array<std::array<const GuitarSample*, 3>, 128> nylonMap{};

        bool loaded = false;
    };
}
