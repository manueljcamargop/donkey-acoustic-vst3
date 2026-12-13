#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace donkey::params
{
    inline constexpr const char* guitarModel   = "guitarModel";   // 0 = Steel Dreadnought, 1 = Nylon Classical
    inline constexpr const char* playStyle     = "playStyle";     // 0 = Auto Dynamic, 1 = Finger, 2 = Pick
    inline constexpr const char* stringChoke   = "stringChoke";   // bool: 6-string physical choke vs free poly
    inline constexpr const char* pluckAttack   = "pluckAttack";   // 0..60 ms
    inline constexpr const char* sustainMs     = "sustainMs";     // 150..4500 ms release
    inline constexpr const char* bodyResonance = "bodyResonance"; // 0..100 %
    inline constexpr const char* toneBright    = "toneBright";    // -100..100 %
    inline constexpr const char* chorusMix     = "chorusMix";     // 0..100 %
    inline constexpr const char* reverbMix     = "reverbMix";     // 0..100 %
    inline constexpr const char* stereoWidth   = "stereoWidth";   // 0..100 %
    inline constexpr const char* masterGainDb  = "masterGainDb";  // -24..+6 dB
    inline constexpr const char* strumMode     = "strumMode";     // bool: MIDI keyboard strum mode (C1-A1 keyswitches)
    inline constexpr const char* strumSpeedMs  = "strumSpeedMs";  // 8..60 ms between strings

    inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

        p.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ guitarModel, 1 },
            "Guitar Model",
            juce::StringArray{ "Steel Dreadnought", "Nylon Classical" },
            0));

        p.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ playStyle, 1 },
            "Play Style",
            juce::StringArray{ "Auto Dynamic", "Fingerstyle", "Pick" },
            0));

        p.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ stringChoke, 1 },
            "6-String Realistic Mode",
            true));

        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ pluckAttack, 1 },
            "Pluck Attack",
            juce::NormalisableRange<float>(0.0f, 60.0f, 0.1f, 0.5f),
            1.5f,
            juce::AudioParameterFloatAttributes().withLabel("ms")));

        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ sustainMs, 1 },
            "Sustain / Release",
            juce::NormalisableRange<float>(120.0f, 4500.0f, 1.0f, 0.4f),
            1450.0f,
            juce::AudioParameterFloatAttributes().withLabel("ms")));

        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ bodyResonance, 1 },
            "Body Resonance",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f),
            35.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));

        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ toneBright, 1 },
            "Tone",
            juce::NormalisableRange<float>(-100.0f, 100.0f, 0.5f),
            8.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));

        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ chorusMix, 1 },
            "Chorus",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f),
            10.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));

        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ reverbMix, 1 },
            "Studio Reverb",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f),
            22.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));

        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ stereoWidth, 1 },
            "Stereo Width",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f),
            45.0f,
            juce::AudioParameterFloatAttributes().withLabel("%")));

        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ masterGainDb, 1 },
            "Master Gain",
            juce::NormalisableRange<float>(-24.0f, 6.0f, 0.1f),
            0.0f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));

        p.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ strumMode, 1 },
            "MIDI Strum Mode",
            false));

        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ strumSpeedMs, 1 },
            "Strum Speed",
            juce::NormalisableRange<float>(8.0f, 60.0f, 0.5f),
            22.0f,
            juce::AudioParameterFloatAttributes().withLabel("ms")));

        return { p.begin(), p.end() };
    }
}
