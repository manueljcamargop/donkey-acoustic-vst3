#pragma once

#include "../PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace donkey::ui
{
    class AmberOledDisplay : public juce::Component
    {
    public:
        explicit AmberOledDisplay(DonKeyAcousticProcessor& proc) : processor(proc) {}

        void setTemporaryHint(const juce::String& title, const juce::String& value)
        {
            hintTitle = title;
            hintValue = value;
            hintFramesRemaining = 90; // ~1.5 sec at 60Hz
            repaint();
        }

        void tick()
        {
            if (hintFramesRemaining > 0)
                --hintFramesRemaining;
            repaint();
        }

        void paint(juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat().reduced(1.0f);

            // Recessed dark smoked-glass OLED bezel
            g.setColour(juce::Colour(0xEE0B0806));
            g.fillRoundedRectangle(r, 5.0f);
            g.setColour(juce::Colour(0x998C6F3E));
            g.drawRoundedRectangle(r, 5.0f, 1.1f);

            // Subtle glass reflection
            juce::ColourGradient glass(juce::Colour(0x18FFFFFF), r.getX(), r.getY(),
                                       juce::Colour(0x00FFFFFF), r.getX(), r.getCentreY(), false);
            g.setGradientFill(glass);
            g.fillRoundedRectangle(r.reduced(1.5f), 4.0f);

            const auto inner = r.reduced(7.0f, 4.0f);

            // Top row: Model badge & Voices
            const auto* modelP = processor.getAPVTS().getRawParameterValue(donkey::params::guitarModel);
            const bool isNylon = (modelP != nullptr && modelP->load(std::memory_order_relaxed) >= 0.5f);
            const int voices   = processor.getEngine().getActiveVoiceCount();

            g.setFont(juce::FontOptions(10.0f).withStyle("Bold"));
            g.setColour(juce::Colour(0xFFD99A3B));
            g.drawText(isNylon ? "NYLON CLASSICAL" : "STEEL DREADNOUGHT",
                       inner.getX(), inner.getY(), inner.getWidth() * 0.72f, 13.0f,
                       juce::Justification::centredLeft, false);

            g.setColour(juce::Colour(0xFF9C7842));
            g.drawText("V:" + juce::String(voices),
                       inner.getX(), inner.getY(), inner.getWidth(), 13.0f,
                       juce::Justification::centredRight, false);

            // Middle row: Active Chord / Note or Parameter Hint
            juce::String mainText;
            if (hintFramesRemaining > 0)
            {
                mainText = hintTitle + ": " + hintValue;
            }
            else
            {
                const juce::String chord = detectChordName();
                if (chord.isNotEmpty())
                    mainText = chord;
                else
                {
                    const int lastNote = processor.getEngine().getLastMidiNote();
                    if (lastNote >= 0)
                        mainText = juce::MidiMessage::getMidiNoteName(lastNote, true, true, 4)
                                 + "  (Vel " + juce::String(processor.getEngine().getLastVelocity()) + ")";
                    else
                        mainText = juce::String::fromUTF8("READY  \xE2\x80\xA2  CC0 AUDIO");
                }
            }

            g.setFont(juce::FontOptions(13.5f).withStyle("Bold"));
            g.setColour(juce::Colour(0xFFFFCF73));
            g.drawText(mainText,
                       inner.getX(), inner.getY() + 14.0f, inner.getWidth(), 18.0f,
                       juce::Justification::centredLeft, true);

            // Bottom row: 6 String LED indicators (E A D G B e)
            static constexpr std::array<const char*, 6> kLabels{ "E", "A", "D", "G", "B", "e" };
            const float ledW = inner.getWidth() / 6.0f;
            const float ledY = inner.getBottom() - 12.0f;
            for (int i = 0; i < 6; ++i)
            {
                const float e = processor.getEngine().getStringEnergy(i);
                const float lx = inner.getX() + static_cast<float>(i) * ledW;

                g.setColour(e > 0.04f ? juce::Colour(0xFFFFB838).withAlpha(juce::jlimit(0.35f, 1.0f, e + 0.35f))
                                      : juce::Colour(0xFF332415));
                g.fillRoundedRectangle(lx + 2.0f, ledY, ledW - 4.0f, 3.0f, 1.5f);

                g.setFont(juce::FontOptions(9.0f).withStyle("Bold"));
                g.setColour(e > 0.04f ? juce::Colour(0xFFFFDF9B) : juce::Colour(0xFF7D623C));
                g.drawText(kLabels[static_cast<size_t>(i)],
                           lx, ledY + 3.0f, ledW, 10.0f,
                           juce::Justification::centred, false);
            }
        }

    private:
        juce::String detectChordName() const
        {
            uint64_t lo = 0, hi = 0;
            processor.getEngine().getActiveNoteMask(lo, hi);
            if (lo == 0 && hi == 0)
                processor.getEngine().getHeldChordMask(lo, hi);
            if (lo == 0 && hi == 0)
                return {};

            int lowestMidi = -1;
            uint16_t pcMask = 0;
            int count = 0;
            for (int n = 0; n < 128; ++n)
            {
                const bool on = (n < 64) ? ((lo >> n) & 1ULL) : ((hi >> (n - 64)) & 1ULL);
                if (on)
                {
                    if (lowestMidi < 0) lowestMidi = n;
                    pcMask |= static_cast<uint16_t>(1u << (n % 12));
                    ++count;
                }
            }

            if (count <= 1 && lowestMidi >= 0)
                return juce::MidiMessage::getMidiNoteName(lowestMidi, true, true, 4);

            static constexpr std::array<const char*, 12> kNames{
                "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
            };

            auto rot = [](uint16_t m, int root) -> uint16_t
            {
                uint16_t out = 0;
                for (int i = 0; i < 12; ++i)
                    if (m & (1u << ((root + i) % 12)))
                        out |= static_cast<uint16_t>(1u << i);
                return out;
            };

            struct Pattern { uint16_t mask; const char* suffix; };
            static constexpr std::array<Pattern, 8> kPatterns{{
                { 0x091, " maj" },   // 0,4,7
                { 0x089, "m" },      // 0,3,7
                { 0x491, "7" },      // 0,4,7,10
                { 0x891, "maj7" },   // 0,4,7,11
                { 0x489, "m7" },     // 0,3,7,10
                { 0x0A1, "sus4" },   // 0,5,7
                { 0x085, "sus2" },   // 0,2,7
                { 0x095, "add9" }    // 0,2,4,7
            }};

            // Prefer bass note as chord root if it matches a triad/7th
            const int bassPc = lowestMidi % 12;
            for (int pass = 0; pass < 2; ++pass)
            {
                for (int r = 0; r < 12; ++r)
                {
                    if (pass == 0 && r != bassPc) continue;
                    const uint16_t shifted = rot(pcMask, r);
                    for (const auto& pat : kPatterns)
                    {
                        if ((shifted & pat.mask) == pat.mask && (shifted & ~pat.mask) == 0)
                            return juce::String(kNames[static_cast<size_t>(r)]) + pat.suffix;
                    }
                }
            }

            return juce::MidiMessage::getMidiNoteName(lowestMidi, true, true, 4)
                 + " (" + juce::String(count) + " notes)";
        }

        DonKeyAcousticProcessor& processor;
        juce::String hintTitle;
        juce::String hintValue;
        int hintFramesRemaining = 0;
    };
}
