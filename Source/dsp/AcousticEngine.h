#pragma once

#include "GuitarSampleBank.h"
#include "BodyResonanceFilter.h"
#include "AcousticChorus.h"
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace donkey::dsp
{
    struct EngineParameters
    {
        GuitarModel model = GuitarModel::Steel;
        PlayStyle style = PlayStyle::Auto;
        bool stringChoke = true;
        float pluckAttackMs = 1.5f;
        float sustainMs = 1450.0f;
        float bodyResonance = 0.35f;
        float tone = 0.08f;
        float chorusMix = 0.10f;
        float reverbMix = 0.22f;
        float stereoWidth = 0.45f;
        float masterGainDb = 0.0f;
        bool strumMode = false;
        float strumSpeedMs = 22.0f;
    };

    struct GuitarVoice
    {
        enum class State { Idle, Attack, Sustain, Release, Choke };

        bool active = false;
        State state = State::Idle;
        const GuitarSample* sample = nullptr;
        int midiNote = 60;
        int velocity = 100;
        int stringIndex = 0;
        bool heldByKey = false;
        bool heldByPedal = false;

        double samplePos = 0.0;
        double baseIncrement = 1.0;
        float noteGain = 1.0f;
        float panL = 0.707f;
        float panR = 0.707f;

        float envLevel = 0.0f;
        float attackStep = 1.0f;
        float releaseCoef = 0.999f;
        float chokeStep = 0.01f;
        uint64_t ageCounter = 0;
    };

    class AcousticEngine
    {
    public:
        static constexpr int kMaxVoices = 24;

        explicit AcousticEngine(std::shared_ptr<const GuitarSampleBank> bank);

        void prepare(double sampleRate, int maxBlockSize);
        void reset();

        void process(juce::AudioBuffer<float>& output,
                     const juce::MidiBuffer& midiMessages,
                     const EngineParameters& params,
                     const juce::MidiBuffer* patternMidi = nullptr);

        // Lock-free telemetry for UI
        float getStringEnergy(int strIdx) const noexcept;
        int getLastMidiNote() const noexcept { return lastMidiNote.load(std::memory_order_relaxed); }
        int getLastVelocity() const noexcept { return lastVelocity.load(std::memory_order_relaxed); }
        int getActiveVoiceCount() const noexcept { return activeVoiceCount.load(std::memory_order_relaxed); }
        float getPeakLeft() const noexcept { return peakLeft.load(std::memory_order_relaxed); }
        float getPeakRight() const noexcept { return peakRight.load(std::memory_order_relaxed); }
        void getActiveNoteMask(uint64_t& low64, uint64_t& high64) const noexcept;
        void getHeldChordMask(uint64_t& low64, uint64_t& high64) const noexcept;
        const std::vector<int>& getHeldChordNotes() const noexcept { return heldChordNotes; }
        bool hadChordInteractionSinceReset() const noexcept { return chordInteracted.load(std::memory_order_relaxed); }
        void clearChordInteractionFlag() noexcept { chordInteracted.store(false, std::memory_order_relaxed); }

    private:
        struct PendingStrumNote
        {
            bool active = false;
            int midiNote = 0;
            int velocity = 96;
            int channel = 1;
            int64_t samplesRemaining = 0;
            bool isNoteOff = false;
        };

        void handleMidiMessage(const juce::MidiMessage& msg, const EngineParameters& params, bool allowStrumMode);
        void handleStrumKeyswitch(int keyMidi, int velocity, const EngineParameters& params);
        void scheduleStrumNote(int midiNote, int velocity, int channel, int64_t delaySamples, bool isNoteOff);
        void chokeAllRingingVoices(float fadeSeconds = 0.016f);
        void tickPendingStrum(int chunkLen, const EngineParameters& params);
        void triggerNote(int midiNote, int velocity, int midiChannel, const EngineParameters& params);
        void releaseNote(int midiNote, const EngineParameters& params);
        void releasePedalNotes(const EngineParameters& params);
        GuitarVoice* allocateVoice();

        static float readCubicHermite(const float* data, int length, double pos) noexcept;

        std::shared_ptr<const GuitarSampleBank> sampleBank;
        double hostSampleRate = 48000.0;
        uint64_t voiceAgeSeq = 0;
        bool sustainPedalDown = false;
        float pitchBendSemitones = 0.0f;
        uint32_t rngState = 0x13579BDFu;

        std::array<GuitarVoice, kMaxVoices> voices{};
        BodyResonanceFilter bodyFilter;
        AcousticChorus chorus;
        juce::dsp::Reverb reverb;
        juce::dsp::Reverb::Parameters reverbParams;

        std::array<std::atomic<float>, 6> stringEnergy{};
        std::atomic<int> lastMidiNote{ -1 };
        std::atomic<int> lastVelocity{ 0 };
        std::atomic<int> activeVoiceCount{ 0 };
        std::atomic<float> peakLeft{ 0.0f };
        std::atomic<float> peakRight{ 0.0f };
        std::atomic<uint64_t> activeMaskLow{ 0 };
        std::atomic<uint64_t> activeMaskHigh{ 0 };
        std::atomic<uint64_t> heldMaskLow{ 0 };
        std::atomic<uint64_t> heldMaskHigh{ 0 };
        std::atomic<bool> chordInteracted{ false };

        std::vector<int> heldChordNotes;
        std::array<PendingStrumNote, 64> pendingStrumQueue{};

        juce::AudioBuffer<float> dryWetTemp;
    };
}
