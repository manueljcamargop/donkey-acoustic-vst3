#pragma once

#include "../PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <vector>

namespace donkey::ui
{
    // Bottom console strip: 6 realistic acoustic chord strum pads + interactive audition keys.
    class AuditionStrip : public juce::Component,
                          private juce::Timer
    {
    public:
        explicit AuditionStrip(DonKeyAcousticProcessor& proc) : processor(proc)
        {
            static constexpr std::array<const char*, 6> kChordNames{ "Em", "Am", "C", "G", "D", "F" };
            for (size_t i = 0; i < 6; ++i)
            {
                auto& btn = chordButtons[i];
                btn.setButtonText(kChordNames[i]);
                btn.onClick = [this, i]() { triggerChordStrum(static_cast<int>(i)); };
                addAndMakeVisible(btn);
            }
            startTimerHz(120);
        }

        ~AuditionStrip() override { stopTimer(); }

        void resized() override
        {
            const auto r = getLocalBounds().reduced(6, 4);
            const int chordAreaW = juce::jmin(280, static_cast<int>(r.getWidth() * 0.34f));
            auto chordArea = r.withWidth(chordAreaW);
            const int btnW = (chordArea.getWidth() - 5 * 4) / 6;

            for (size_t i = 0; i < 6; ++i)
            {
                chordButtons[i].setBounds(chordArea.getX() + static_cast<int>(i) * (btnW + 4),
                                          chordArea.getY() + 4,
                                          btnW,
                                          chordArea.getHeight() - 8);
            }

            keysBounds = r.withLeft(chordArea.getRight() + 14);
        }

        void paint(juce::Graphics& g) override
        {
            if (keysBounds.isEmpty())
                return;

            // Draw compact E2..E4 (25 semitones, 15 white keys) realistic ivory/ebony strip
            const int numWhites = 15;
            const float kw = static_cast<float>(keysBounds.getWidth()) / static_cast<float>(numWhites);
            const float kh = static_cast<float>(keysBounds.getHeight());
            const float kx = static_cast<float>(keysBounds.getX());
            const float ky = static_cast<float>(keysBounds.getY());

            static constexpr std::array<int, 15> kWhiteMidi{
                40, 41, 43, 45, 47, 48, 50, 52, 53, 55, 57, 59, 60, 62, 64
            };

            // White keys (warm aged ivory)
            for (int i = 0; i < numWhites; ++i)
            {
                const int midi = kWhiteMidi[static_cast<size_t>(i)];
                const bool held = (midi == activeMouseMidi);
                const juce::Rectangle<float> kr(kx + static_cast<float>(i) * kw + 0.5f, ky + 1.0f, kw - 1.5f, kh - 2.0f);

                g.setColour(held ? juce::Colour(0xFFFFCF75) : juce::Colour(0xFFE9DEC8));
                g.fillRoundedRectangle(kr, 2.5f);
                g.setColour(juce::Colour(0x88362314));
                g.drawRoundedRectangle(kr, 2.5f, 0.9f);

                if (midi == 40 || midi == 48 || midi == 60)
                {
                    g.setFont(juce::FontOptions(8.5f).withStyle("Bold"));
                    g.setColour(juce::Colour(0xFF4A3420));
                    g.drawText(juce::MidiMessage::getMidiNoteName(midi, true, true, 4),
                               kr.reduced(1.0f), juce::Justification::centredBottom, false);
                }
            }

            // Black keys (ebony)
            static constexpr std::array<std::pair<int, int>, 10> kBlackKeys{{
                { 1, 42 }, { 2, 44 }, { 3, 46 },
                { 5, 49 }, { 6, 51 },
                { 8, 54 }, { 9, 56 }, { 10, 58 },
                { 12, 61 }, { 13, 63 }
            }};

            const float bw = kw * 0.62f;
            const float bh = kh * 0.60f;
            for (const auto& bk : kBlackKeys)
            {
                const float bx = kx + static_cast<float>(bk.first) * kw - bw * 0.5f;
                const bool held = (bk.second == activeMouseMidi);
                const juce::Rectangle<float> br(bx, ky + 1.0f, bw, bh);

                g.setColour(held ? juce::Colour(0xFFD99335) : juce::Colour(0xFF1A130F));
                g.fillRoundedRectangle(br, 2.0f);
                g.setColour(juce::Colour(0x668C7044));
                g.drawRoundedRectangle(br, 2.0f, 0.8f);
            }
        }

        void mouseDown(const juce::MouseEvent& e) override { handleKeyMouse(e.position, true); }
        void mouseDrag(const juce::MouseEvent& e) override { handleKeyMouse(e.position, true); }
        void mouseUp(const juce::MouseEvent&) override { releaseMouseKey(); }

    private:
        struct StrumEvent
        {
            int midiNote = 0;
            int velocity = 95;
            double triggerTimeMs = 0.0;
            bool noteOff = false;
        };

        void triggerChordStrum(int chordIdx)
        {
            static constexpr std::array<std::array<int, 6>, 6> kChords{{
                { 40, 47, 52, 55, 59, 64 }, // Em
                { 45, 52, 57, 60, 64, -1 }, // Am
                { 48, 52, 55, 60, 64, -1 }, // C
                { 43, 47, 50, 55, 59, 67 }, // G
                { 50, 57, 62, 66, -1, -1 }, // D
                { 41, 48, 53, 57, 60, 65 }  // F
            }};

            const double now = juce::Time::getMillisecondCounterHiRes();
            const auto& notes = kChords[static_cast<size_t>(juce::jlimit(0, 5, chordIdx))];

            std::vector<int> chordVec;
            for (int n : notes)
                if (n >= 0) chordVec.push_back(n);
            processor.setUiLatchedChord(chordVec);

            if (processor.isPatternPlaying())
                return;

            double offsetMs = 0.0;
            for (int n : notes)
            {
                if (n < 0) continue;
                pendingStrum.push_back({ n, 98, now + offsetMs, false });
                pendingStrum.push_back({ n, 0,  now + offsetMs + 950.0, true });
                offsetMs += 24.0;
            }
        }

        void timerCallback() override
        {
            if (pendingStrum.empty())
                return;

            const double now = juce::Time::getMillisecondCounterHiRes();
            for (auto it = pendingStrum.begin(); it != pendingStrum.end();)
            {
                if (now >= it->triggerTimeMs)
                {
                    if (it->noteOff)
                        processor.postNoteOffFromUI(it->midiNote, 1);
                    else
                        processor.postNoteOnFromUI(it->midiNote, it->velocity, 1);
                    it = pendingStrum.erase(it);
                }
                else
                {
                    ++it;
                }
            }
        }

        int hitTestKey(juce::Point<float> p) const noexcept
        {
            if (!keysBounds.toFloat().contains(p))
                return -1;

            const int numWhites = 15;
            const float kw = static_cast<float>(keysBounds.getWidth()) / static_cast<float>(numWhites);
            const float kh = static_cast<float>(keysBounds.getHeight());
            const float kx = static_cast<float>(keysBounds.getX());
            const float ky = static_cast<float>(keysBounds.getY());
            const float bw = kw * 0.62f;
            const float bh = kh * 0.60f;

            static constexpr std::array<std::pair<int, int>, 10> kBlackKeys{{
                { 1, 42 }, { 2, 44 }, { 3, 46 },
                { 5, 49 }, { 6, 51 },
                { 8, 54 }, { 9, 56 }, { 10, 58 },
                { 12, 61 }, { 13, 63 }
            }};
            for (const auto& bk : kBlackKeys)
            {
                const float bx = kx + static_cast<float>(bk.first) * kw - bw * 0.5f;
                if (juce::Rectangle<float>(bx, ky + 1.0f, bw, bh).contains(p))
                    return bk.second;
            }

            static constexpr std::array<int, 15> kWhiteMidi{
                40, 41, 43, 45, 47, 48, 50, 52, 53, 55, 57, 59, 60, 62, 64
            };
            const int idx = juce::jlimit(0, numWhites - 1, static_cast<int>((p.x - kx) / kw));
            return kWhiteMidi[static_cast<size_t>(idx)];
        }

        void handleKeyMouse(juce::Point<float> p, bool isDown)
        {
            if (!isDown) return;
            const int midi = hitTestKey(p);
            if (midi >= 0 && midi != activeMouseMidi)
            {
                releaseMouseKey();
                activeMouseMidi = midi;
                processor.postNoteOnFromUI(midi, 102, 1);
                repaint();
            }
        }

        void releaseMouseKey()
        {
            if (activeMouseMidi >= 0)
            {
                processor.postNoteOffFromUI(activeMouseMidi, 1);
                activeMouseMidi = -1;
                repaint();
            }
        }

        DonKeyAcousticProcessor& processor;
        std::array<juce::TextButton, 6> chordButtons;
        juce::Rectangle<int> keysBounds;
        int activeMouseMidi = -1;
        std::vector<StrumEvent> pendingStrum;
    };
}
