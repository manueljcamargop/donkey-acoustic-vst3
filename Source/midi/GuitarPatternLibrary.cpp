#include "GuitarPatternLibrary.h"
#include <algorithm>
#include <cmath>

namespace donkey::midi
{
    namespace
    {
        constexpr int kTicksPerQuarter = 480;

        std::vector<int> resolveChord(const std::vector<int>& chordNotes)
        {
            if (!chordNotes.empty())
                return chordNotes;
            // Default open Em voicing if no chord is held
            return { 40, 47, 52, 55, 59, 64 };
        }

        // Collects the subset of chord notes & direction for a StrumAction.
        void collectActionNotes(StrumAction action,
                                const std::vector<int>& sortedChord,
                                std::vector<int>& outNotes)
        {
            outNotes.clear();
            const int n = static_cast<int>(sortedChord.size());
            if (n <= 0)
                return;

            switch (action)
            {
                case StrumAction::DownFull:
                {
                    outNotes = sortedChord;
                    break;
                }
                case StrumAction::UpFull:
                {
                    outNotes.assign(sortedChord.rbegin(), sortedChord.rend());
                    break;
                }
                case StrumAction::DownBass:
                {
                    const int count = juce::jmin(n, 3);
                    for (int i = 0; i < count; ++i)
                        outNotes.push_back(sortedChord[static_cast<size_t>(i)]);
                    break;
                }
                case StrumAction::UpTreble:
                {
                    const int count = juce::jmin(n, 3);
                    for (int i = 0; i < count; ++i)
                        outNotes.push_back(sortedChord[static_cast<size_t>(n - 1 - i)]);
                    break;
                }
                case StrumAction::Mute:
                {
                    // Short ghost fret-mute on bottom 2 notes
                    const int count = juce::jmin(n, 2);
                    for (int i = 0; i < count; ++i)
                        outNotes.push_back(sortedChord[static_cast<size_t>(i)]);
                    break;
                }
                case StrumAction::Arp0:
                case StrumAction::Arp1:
                case StrumAction::Arp2:
                case StrumAction::Arp3:
                case StrumAction::Arp4:
                case StrumAction::Arp5:
                {
                    const int strIdx = static_cast<int>(action) - static_cast<int>(StrumAction::Arp0);
                    const int clamped = juce::jlimit(0, n - 1, strIdx);
                    outNotes.push_back(sortedChord[static_cast<size_t>(clamped)]);
                    break;
                }
            }
        }
    } // namespace

    const std::vector<GuitarPattern>& getGuitarPatterns()
    {
        static const std::vector<GuitarPattern> patterns = {
            // 0: Balada Pop (4/4, 2 bars = 8 beats)
            {
                "Balada Pop", "Balada / Pop", 76.0f, 8.0f,
                {
                    { 0.00f, 0.90f, StrumAction::DownFull, 0.88f, 1.2f },
                    { 1.00f, 0.90f, StrumAction::DownFull, 0.72f, 1.0f },
                    { 1.50f, 0.45f, StrumAction::UpTreble, 0.65f, 0.9f },
                    { 2.50f, 0.45f, StrumAction::UpFull,   0.74f, 0.9f },
                    { 3.00f, 0.45f, StrumAction::DownFull, 0.80f, 1.0f },
                    { 3.50f, 0.45f, StrumAction::UpTreble, 0.68f, 0.9f },

                    { 4.00f, 0.90f, StrumAction::DownBass, 0.85f, 1.1f },
                    { 5.00f, 0.90f, StrumAction::DownFull, 0.75f, 1.0f },
                    { 5.50f, 0.45f, StrumAction::UpTreble, 0.66f, 0.9f },
                    { 6.50f, 0.45f, StrumAction::UpFull,   0.76f, 0.9f },
                    { 7.00f, 0.45f, StrumAction::DownFull, 0.82f, 1.0f },
                    { 7.50f, 0.45f, StrumAction::UpTreble, 0.70f, 0.9f }
                }
            },
            // 1: Pop / Rock (4/4, 4 beats)
            {
                "Pop / Rock", "Pop / Rock", 112.0f, 4.0f,
                {
                    { 0.00f, 0.90f, StrumAction::DownFull, 0.92f, 0.9f },
                    { 1.00f, 0.45f, StrumAction::DownFull, 0.80f, 0.9f },
                    { 1.50f, 0.45f, StrumAction::UpTreble, 0.72f, 0.8f },
                    { 2.00f, 0.18f, StrumAction::Mute,     0.45f, 0.5f },
                    { 2.50f, 0.45f, StrumAction::UpFull,   0.82f, 0.8f },
                    { 3.00f, 0.45f, StrumAction::DownFull, 0.85f, 0.9f },
                    { 3.50f, 0.45f, StrumAction::UpTreble, 0.76f, 0.8f }
                }
            },
            // 2: Bolero (4/4, 4 beats)
            {
                "Bolero", "Latino", 88.0f, 4.0f,
                {
                    { 0.00f, 0.90f, StrumAction::DownBass, 0.86f, 1.2f },
                    { 1.00f, 0.45f, StrumAction::UpTreble, 0.68f, 1.0f },
                    { 1.50f, 0.45f, StrumAction::DownFull, 0.78f, 1.1f },
                    { 2.00f, 0.90f, StrumAction::DownBass, 0.80f, 1.1f },
                    { 2.75f, 0.35f, StrumAction::UpTreble, 0.66f, 0.9f },
                    { 3.00f, 0.45f, StrumAction::DownFull, 0.74f, 1.0f },
                    { 3.50f, 0.45f, StrumAction::UpTreble, 0.70f, 0.9f }
                }
            },
            // 3: Rumba Flamenca (4/4, 4 beats)
            {
                "Rumba Flamenca", "Flamenco / Rumba", 108.0f, 4.0f,
                {
                    { 0.00f, 0.45f, StrumAction::DownFull, 0.94f, 0.8f },
                    { 0.50f, 0.45f, StrumAction::UpTreble, 0.74f, 0.7f },
                    { 1.00f, 0.16f, StrumAction::Mute,     0.55f, 0.4f },
                    { 1.50f, 0.45f, StrumAction::UpFull,   0.82f, 0.7f },
                    { 2.00f, 0.45f, StrumAction::DownFull, 0.88f, 0.8f },
                    { 2.50f, 0.45f, StrumAction::UpTreble, 0.76f, 0.7f },
                    { 3.00f, 0.16f, StrumAction::Mute,     0.58f, 0.4f },
                    { 3.50f, 0.45f, StrumAction::UpFull,   0.84f, 0.7f }
                }
            },
            // 4: Vallenato (4/4, 4 beats)
            {
                "Vallenato", "Tropical", 102.0f, 4.0f,
                {
                    { 0.00f, 0.45f, StrumAction::DownBass, 0.90f, 0.9f },
                    { 0.50f, 0.45f, StrumAction::UpTreble, 0.72f, 0.8f },
                    { 1.00f, 0.16f, StrumAction::Mute,     0.50f, 0.4f },
                    { 1.50f, 0.45f, StrumAction::DownFull, 0.84f, 0.8f },
                    { 2.00f, 0.45f, StrumAction::DownBass, 0.86f, 0.9f },
                    { 2.75f, 0.35f, StrumAction::UpFull,   0.78f, 0.8f },
                    { 3.00f, 0.16f, StrumAction::Mute,     0.52f, 0.4f },
                    { 3.50f, 0.45f, StrumAction::UpTreble, 0.75f, 0.8f }
                }
            },
            // 5: Cumbia (4/4, 4 beats)
            {
                "Cumbia", "Tropical", 96.0f, 4.0f,
                {
                    { 0.00f, 0.45f, StrumAction::DownBass, 0.88f, 0.9f },
                    { 0.50f, 0.35f, StrumAction::UpTreble, 0.78f, 0.7f },
                    { 1.00f, 0.16f, StrumAction::Mute,     0.52f, 0.4f },
                    { 1.50f, 0.35f, StrumAction::UpTreble, 0.82f, 0.7f },
                    { 2.00f, 0.45f, StrumAction::DownBass, 0.86f, 0.9f },
                    { 2.50f, 0.35f, StrumAction::UpTreble, 0.78f, 0.7f },
                    { 3.00f, 0.16f, StrumAction::Mute,     0.52f, 0.4f },
                    { 3.50f, 0.35f, StrumAction::UpTreble, 0.84f, 0.7f }
                }
            },
            // 6: Bachata (4/4, 4 beats)
            {
                "Bachata", "Tropical", 124.0f, 4.0f,
                {
                    { 0.00f, 0.45f, StrumAction::Arp0,     0.86f, 1.0f },
                    { 0.50f, 0.45f, StrumAction::Arp2,     0.74f, 1.0f },
                    { 1.00f, 0.45f, StrumAction::Arp3,     0.78f, 1.0f },
                    { 1.50f, 0.45f, StrumAction::Arp4,     0.82f, 1.0f },
                    { 2.00f, 0.45f, StrumAction::DownFull, 0.84f, 0.8f },
                    { 2.50f, 0.45f, StrumAction::UpTreble, 0.76f, 0.8f },
                    { 3.00f, 0.18f, StrumAction::Mute,     0.48f, 0.4f },
                    { 3.50f, 0.45f, StrumAction::UpTreble, 0.80f, 0.8f }
                }
            },
            // 7: Son / Guajira (4/4, 8 beats)
            {
                "Son / Guajira", "Cubano", 105.0f, 8.0f,
                {
                    { 0.00f, 0.45f, StrumAction::DownBass, 0.88f, 1.0f },
                    { 0.75f, 0.45f, StrumAction::UpTreble, 0.76f, 0.8f },
                    { 1.50f, 0.45f, StrumAction::DownFull, 0.84f, 0.9f },
                    { 2.50f, 0.45f, StrumAction::UpTreble, 0.78f, 0.8f },
                    { 3.00f, 0.16f, StrumAction::Mute,     0.46f, 0.4f },
                    { 3.50f, 0.45f, StrumAction::UpFull,   0.80f, 0.8f },

                    { 4.00f, 0.45f, StrumAction::DownBass, 0.84f, 1.0f },
                    { 4.75f, 0.45f, StrumAction::UpTreble, 0.75f, 0.8f },
                    { 5.50f, 0.45f, StrumAction::DownFull, 0.86f, 0.9f },
                    { 6.50f, 0.45f, StrumAction::UpTreble, 0.78f, 0.8f },
                    { 7.25f, 0.45f, StrumAction::DownFull, 0.82f, 0.9f }
                }
            },
            // 8: Reggae (4/4, 4 beats)
            {
                "Reggae", "Reggae / Ska", 84.0f, 4.0f,
                {
                    { 0.50f, 0.22f, StrumAction::UpTreble, 0.86f, 0.6f },
                    { 1.00f, 0.15f, StrumAction::Mute,     0.44f, 0.4f },
                    { 1.50f, 0.22f, StrumAction::DownFull, 0.88f, 0.6f },
                    { 2.50f, 0.22f, StrumAction::UpTreble, 0.84f, 0.6f },
                    { 3.00f, 0.15f, StrumAction::Mute,     0.44f, 0.4f },
                    { 3.50f, 0.22f, StrumAction::DownFull, 0.88f, 0.6f }
                }
            },
            // 9: Country / Folk (4/4, 4 beats)
            {
                "Country / Folk", "Folk", 118.0f, 4.0f,
                {
                    { 0.00f, 0.48f, StrumAction::Arp0,     0.90f, 1.0f },
                    { 1.00f, 0.45f, StrumAction::DownFull, 0.82f, 0.9f },
                    { 1.50f, 0.45f, StrumAction::UpTreble, 0.70f, 0.8f },
                    { 2.00f, 0.48f, StrumAction::Arp1,     0.84f, 1.0f },
                    { 3.00f, 0.45f, StrumAction::DownFull, 0.82f, 0.9f },
                    { 3.50f, 0.45f, StrumAction::UpTreble, 0.72f, 0.8f }
                }
            },
            // 10: Joropo / Vals (3/4, 3 beats)
            {
                "Joropo / Vals 3/4", "Folklore 3/4", 132.0f, 3.0f,
                {
                    { 0.00f, 0.45f, StrumAction::DownBass, 0.92f, 0.8f },
                    { 0.50f, 0.45f, StrumAction::UpTreble, 0.74f, 0.7f },
                    { 1.00f, 0.45f, StrumAction::DownFull, 0.84f, 0.8f },
                    { 1.50f, 0.16f, StrumAction::Mute,     0.56f, 0.4f },
                    { 2.00f, 0.45f, StrumAction::DownFull, 0.86f, 0.8f },
                    { 2.50f, 0.45f, StrumAction::UpTreble, 0.76f, 0.7f }
                }
            },
            // 11: Arpegio Balada (4/4, 4 beats)
            {
                "Arpegio Balada", "Fingerstyle", 72.0f, 4.0f,
                {
                    { 0.00f, 0.95f, StrumAction::Arp0, 0.88f, 1.0f },
                    { 0.50f, 0.85f, StrumAction::Arp2, 0.70f, 1.0f },
                    { 1.00f, 0.85f, StrumAction::Arp3, 0.74f, 1.0f },
                    { 1.50f, 0.85f, StrumAction::Arp4, 0.78f, 1.0f },
                    { 2.00f, 0.95f, StrumAction::Arp5, 0.82f, 1.0f },
                    { 2.50f, 0.85f, StrumAction::Arp4, 0.74f, 1.0f },
                    { 3.00f, 0.85f, StrumAction::Arp3, 0.72f, 1.0f },
                    { 3.50f, 0.48f, StrumAction::Arp2, 0.68f, 1.0f }
                }
            }
        };
        return patterns;
    }

    juce::MidiFile buildMidiFileForPattern(int patternIndex,
                                           const std::vector<int>& chordNotes,
                                           double bpm,
                                           float strumSpreadMs)
    {
        const auto& patterns = getGuitarPatterns();
        const int idx = juce::jlimit(0, static_cast<int>(patterns.size()) - 1, patternIndex);
        const auto& pat = patterns[static_cast<size_t>(idx)];

        auto sortedChord = resolveChord(chordNotes);
        std::sort(sortedChord.begin(), sortedChord.end());
        sortedChord.erase(std::unique(sortedChord.begin(), sortedChord.end()), sortedChord.end());

        const double effectiveBpm = juce::jlimit(40.0, 240.0, bpm > 0.0 ? bpm : static_cast<double>(pat.defaultBpm));
        const double beatsPerSec = effectiveBpm / 60.0;

        juce::MidiFile midiFile;
        midiFile.setTicksPerQuarterNote(kTicksPerQuarter);

        juce::MidiMessageSequence seq;
        seq.addEvent(juce::MidiMessage::tempoMetaEvent(static_cast<int>(std::round(60000000.0 / effectiveBpm))), 0.0);

        std::vector<int> stepNotes;
        for (const auto& step : pat.steps)
        {
            collectActionNotes(step.action, sortedChord, stepNotes);
            const double spreadBeats = (static_cast<double>(strumSpreadMs * step.spreadScale) * 0.001) * beatsPerSec;
            const juce::uint8 vel = static_cast<juce::uint8>(juce::jlimit(18, 127, static_cast<int>(std::round(step.velocity * 127.0f))));

            for (size_t i = 0; i < stepNotes.size(); ++i)
            {
                const int note = juce::jlimit(0, 127, stepNotes[i]);
                const double startBeat = static_cast<double>(step.beatPos) + static_cast<double>(i) * spreadBeats;
                const double durBeat = juce::jmax(0.06, static_cast<double>(step.durationBeats));
                const double startTick = startBeat * static_cast<double>(kTicksPerQuarter);
                const double endTick = (startBeat + durBeat) * static_cast<double>(kTicksPerQuarter);

                seq.addEvent(juce::MidiMessage::noteOn(1, note, vel), startTick);
                seq.addEvent(juce::MidiMessage::noteOff(1, note), endTick);
            }
        }

        seq.updateMatchedPairs();
        seq.sort();
        midiFile.addTrack(seq);
        return midiFile;
    }

    bool exportPatternToMidiFile(int patternIndex,
                                 const std::vector<int>& chordNotes,
                                 double bpm,
                                 const juce::File& file,
                                 float strumSpreadMs)
    {
        auto midiFile = buildMidiFileForPattern(patternIndex, chordNotes, bpm, strumSpreadMs);
        file.deleteFile();
        juce::FileOutputStream out(file);
        if (!out.openedOk())
            return false;
        return midiFile.writeTo(out);
    }

    //==============================================================================
    void GuitarPatternPlayer::prepare(double sr)
    {
        sampleRate = (sr > 1000.0) ? sr : 48000.0;
        reset();
    }

    void GuitarPatternPlayer::reset()
    {
        currentBeat = 0.0;
        expectedNextHostBeat = -1.0;
        wasHostPlaying = false;
        for (auto& n : activeNotes)
            n = ActiveNote{};
    }

    void GuitarPatternPlayer::setPlaying(bool shouldPlay)
    {
        playing = shouldPlay;
        if (!playing)
            expectedNextHostBeat = -1.0;
    }

    void GuitarPatternPlayer::setPatternIndex(int idx)
    {
        const auto& patterns = getGuitarPatterns();
        patternIndex = juce::jlimit(0, static_cast<int>(patterns.size()) - 1, idx);
        currentBeat = 0.0;
        expectedNextHostBeat = -1.0;
    }

    void GuitarPatternPlayer::setInternalBpm(double bpm)
    {
        internalBpm = juce::jlimit(40.0, 220.0, bpm);
    }

    void GuitarPatternPlayer::flushActiveNotes(juce::MidiBuffer& midiOut, int samplePos)
    {
        for (auto& n : activeNotes)
        {
            if (n.midiNote >= 0)
            {
                midiOut.addEvent(juce::MidiMessage::noteOff(1, n.midiNote), samplePos);
                n = ActiveNote{};
            }
        }
    }

    void GuitarPatternPlayer::triggerStep(juce::MidiBuffer& midiOut,
                                          int samplePos,
                                          const StrumStep& step,
                                          double stepBeat,
                                          double beatsPerSecond,
                                          const std::vector<int>& chordNotes,
                                          float strumSpreadMs)
    {
        // Mute action chokes currently ringing pattern notes first
        if (step.action == StrumAction::Mute)
            flushActiveNotes(midiOut, samplePos);

        std::vector<int> stepNotes;
        collectActionNotes(step.action, chordNotes, stepNotes);
        if (stepNotes.empty())
            return;

        const double spreadBeats = (static_cast<double>(strumSpreadMs * step.spreadScale) * 0.001) * beatsPerSecond;
        const double spreadSamples = (static_cast<double>(strumSpreadMs * step.spreadScale) * 0.001) * sampleRate;
        const int baseVel = juce::jlimit(18, 127, static_cast<int>(std::round(step.velocity * 127.0f)));

        for (size_t i = 0; i < stepNotes.size(); ++i)
        {
            const int note = juce::jlimit(0, 127, stepNotes[i]);
            const int offsetSamples = samplePos + static_cast<int>(std::round(static_cast<double>(i) * spreadSamples));

            // Turn off previous instance of same note if still active
            for (auto& an : activeNotes)
            {
                if (an.midiNote == note)
                {
                    midiOut.addEvent(juce::MidiMessage::noteOff(1, note), offsetSamples);
                    an = ActiveNote{};
                }
            }

            const int vel = (step.action == StrumAction::Mute)
                                ? juce::jlimit(16, 42, baseVel)
                                : juce::jlimit(20, 127, baseVel - static_cast<int>(i) * 2);

            midiOut.addEvent(juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(vel)), offsetSamples);

            const double endBeat = stepBeat + static_cast<double>(i) * spreadBeats + static_cast<double>(step.durationBeats);
            for (auto& an : activeNotes)
            {
                if (an.midiNote < 0)
                {
                    an.midiNote = note;
                    an.endBeat = endBeat;
                    break;
                }
            }
        }
    }

    void GuitarPatternPlayer::processBlock(juce::MidiBuffer& midiOut,
                                           int numSamples,
                                           double hostBpm,
                                           bool hostPlaying,
                                           double hostPpqBeat,
                                           const std::vector<int>& chordNotes,
                                           float strumSpreadMs)
    {
        if (numSamples <= 0)
            return;

        if (!playing)
        {
            if (wasPlaying)
            {
                flushActiveNotes(midiOut, 0);
                wasPlaying = false;
            }
            return;
        }

        const auto& patterns = getGuitarPatterns();
        if (patterns.empty())
            return;

        const auto& pat = patterns[static_cast<size_t>(juce::jlimit(0, static_cast<int>(patterns.size()) - 1, patternIndex))];
        const double lenBeats = juce::jmax(1.0, static_cast<double>(pat.lengthBeats));

        const double bpm = (syncToHost && hostBpm > 20.0) ? hostBpm : internalBpm;
        lastEffectiveBpm = bpm;
        const double beatsPerSec = bpm / 60.0;
        const double beatsPerSample = beatsPerSec / sampleRate;

        if (!wasPlaying)
        {
            currentBeat = 0.0;
            expectedNextHostBeat = -1.0;
            wasPlaying = true;
        }

        if (syncToHost && hostPlaying && hostPpqBeat >= 0.0)
        {
            const double wrappedHostBeat = std::fmod(std::max(0.0, hostPpqBeat), lenBeats);
            const bool jumped = !wasHostPlaying
                             || expectedNextHostBeat < 0.0
                             || std::abs(hostPpqBeat - expectedNextHostBeat) > 0.05;
            if (jumped)
            {
                flushActiveNotes(midiOut, 0);
                currentBeat = wrappedHostBeat;
            }
            expectedNextHostBeat = hostPpqBeat + static_cast<double>(numSamples) * beatsPerSample;
            wasHostPlaying = true;
        }
        else
        {
            wasHostPlaying = false;
            expectedNextHostBeat = -1.0;
        }

        const double blockBeats = static_cast<double>(numSamples) * beatsPerSample;
        const double startBeat = currentBeat;
        const double endBeat = startBeat + blockBeats;

        // Check active note offs
        for (auto& an : activeNotes)
        {
            if (an.midiNote < 0)
                continue;

            double relEnd = an.endBeat - startBeat;
            if (relEnd < 0.0)
                relEnd += lenBeats;

            if (relEnd >= 0.0 && relEnd < blockBeats)
            {
                const int samplePos = juce::jlimit(0, numSamples - 1, static_cast<int>(std::round(relEnd / beatsPerSample)));
                midiOut.addEvent(juce::MidiMessage::noteOff(1, an.midiNote), samplePos);
                an = ActiveNote{};
            }
        }

        // Trigger pattern steps falling inside [startBeat, endBeat)
        if (!chordNotes.empty())
        {
            for (const auto& step : pat.steps)
            {
                double sb = static_cast<double>(step.beatPos);
                // Handle wrap-around at loop boundary
                if (sb < startBeat && endBeat >= lenBeats)
                    sb += lenBeats;

                if (sb >= startBeat && sb < endBeat)
                {
                    const int samplePos = juce::jlimit(0, numSamples - 1,
                        static_cast<int>(std::round((sb - startBeat) / beatsPerSample)));
                    triggerStep(midiOut, samplePos, step, sb, beatsPerSec, chordNotes, strumSpreadMs);
                }
            }
        }

        currentBeat = std::fmod(endBeat, lenBeats);
    }
}
