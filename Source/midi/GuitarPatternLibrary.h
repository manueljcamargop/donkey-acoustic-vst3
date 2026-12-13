#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <vector>

namespace donkey::midi
{
    enum class StrumAction
    {
        DownFull = 0, // All chord notes, low to high
        UpFull,       // All chord notes, high to low
        DownBass,     // Lower 2-3 notes, low to high
        UpTreble,     // Upper 3 notes, high to low
        Mute,         // Choke ringing notes + short percussive fret-mute thump
        Arp0,         // Single string 0 (lowest)
        Arp1,         // Single string 1
        Arp2,         // Single string 2
        Arp3,         // Single string 3
        Arp4,         // Single string 4
        Arp5          // Single string 5 (highest)
    };

    struct StrumStep
    {
        float beatPos = 0.0f;       // Position in quarter-note beats [0 .. lengthBeats)
        float durationBeats = 0.45f;
        StrumAction action = StrumAction::DownFull;
        float velocity = 0.85f;     // 0.0 .. 1.0
        float spreadScale = 1.0f;   // Multiplier on strumSpeedMs
    };

    struct GuitarPattern
    {
        const char* name = "";
        const char* genre = "";
        float defaultBpm = 100.0f;
        float lengthBeats = 4.0f;
        std::vector<StrumStep> steps;
    };

    /** Returns the built-in library of 12 acoustic guitar rhythmic patterns. */
    const std::vector<GuitarPattern>& getGuitarPatterns();

    /** Builds a standard SMF Type 0 MIDI file (480 TPQ) for the given pattern and chord voicing. */
    juce::MidiFile buildMidiFileForPattern(int patternIndex,
                                           const std::vector<int>& chordNotes,
                                           double bpm,
                                           float strumSpreadMs = 22.0f);

    /** Exports a pattern to a .mid file on disk. */
    bool exportPatternToMidiFile(int patternIndex,
                                 const std::vector<int>& chordNotes,
                                 double bpm,
                                 const juce::File& file,
                                 float strumSpreadMs = 22.0f);

    /** Sample-accurate rhythmic guitar pattern player, syncable to DAW host or internal BPM. */
    class GuitarPatternPlayer
    {
    public:
        void prepare(double sampleRate);
        void reset();

        void setPlaying(bool shouldPlay);
        bool isPlaying() const noexcept { return playing; }

        void setPatternIndex(int idx);
        int getPatternIndex() const noexcept { return patternIndex; }

        void setSyncToHost(bool sync) noexcept { syncToHost = sync; }
        bool isSyncToHost() const noexcept { return syncToHost; }

        void setInternalBpm(double bpm);
        double getInternalBpm() const noexcept { return internalBpm; }

        double getCurrentBeat() const noexcept { return currentBeat; }
        double getLastEffectiveBpm() const noexcept { return lastEffectiveBpm; }

        /** Generates staggered strum/arpeggio NoteOn and NoteOff events into midiOut. */
        void processBlock(juce::MidiBuffer& midiOut,
                          int numSamples,
                          double hostBpm,
                          bool hostPlaying,
                          double hostPpqBeat,
                          const std::vector<int>& chordNotes,
                          float strumSpreadMs);

    private:
        struct ActiveNote
        {
            int midiNote = -1;
            double endBeat = 0.0;
        };

        void flushActiveNotes(juce::MidiBuffer& midiOut, int samplePos);
        void triggerStep(juce::MidiBuffer& midiOut,
                         int samplePos,
                         const StrumStep& step,
                         double stepBeat,
                         double beatsPerSecond,
                         const std::vector<int>& chordNotes,
                         float strumSpreadMs);

        double sampleRate = 48000.0;
        bool playing = false;
        bool wasPlaying = false;
        bool syncToHost = true;
        bool wasHostPlaying = false;
        int patternIndex = 0;
        double internalBpm = 96.0;
        double currentBeat = 0.0;
        double expectedNextHostBeat = -1.0;
        double lastEffectiveBpm = 96.0;

        static constexpr int kMaxActiveNotes = 24;
        std::array<ActiveNote, kMaxActiveNotes> activeNotes{};
    };
}
