#include "GuitarStringsOverlay.h"
#include "../PluginProcessor.h"
#include <cmath>

namespace donkey::ui
{
    GuitarStringsOverlay::GuitarStringsOverlay(DonKeyAcousticProcessor& proc)
        : processor(proc)
    {
        setInterceptsMouseClicks(true, false);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        mouseHeldMidi.fill(-1);

        // Exact normalized coordinates measured from assets/branding/guitar-studio-bg.jpg
        static constexpr std::array<float, 6> kPinY    { 0.412f, 0.447f, 0.481f, 0.517f, 0.552f, 0.587f };
        static constexpr std::array<float, 6> kSaddleY { 0.415f, 0.449f, 0.483f, 0.517f, 0.550f, 0.584f };
        static constexpr std::array<float, 6> kNeckY   { 0.432f, 0.459f, 0.486f, 0.514f, 0.541f, 0.568f };
        static constexpr std::array<float, 6> kThick   { 3.3f,   2.8f,   2.35f,  1.9f,   1.45f,  1.15f };
        static constexpr std::array<bool, 6>  kWound   { true,   true,   true,   true,   false,  false };
        static constexpr std::array<int, 6>   kOpenMidi{ 40,     45,     50,     55,     59,     64 };
        static constexpr std::array<float, 6> kFreqHz  { 82.4f,  110.0f, 146.8f, 196.0f, 246.9f, 329.6f };

        for (size_t i = 0; i < 6; ++i)
        {
            strings[i].pinNormX    = 0.246f + static_cast<float>(i) * 0.0005f;
            strings[i].pinNormY    = kPinY[i];
            strings[i].saddleNormX = 0.272f;
            strings[i].saddleNormY = kSaddleY[i];
            strings[i].neckNormX   = 1.000f;
            strings[i].neckNormY   = kNeckY[i];
            strings[i].thicknessPx = kThick[i];
            strings[i].isWound     = kWound[i];
            strings[i].openMidi    = kOpenMidi[i];
            strings[i].freqHz      = kFreqHz[i];
        }
    }

    void GuitarStringsOverlay::updateAnimation(float dtSeconds)
    {
        bool anyActive = false;
        for (int i = 0; i < 6; ++i)
        {
            const float target = processor.getEngine().getStringEnergy(i);
            auto& s = strings[static_cast<size_t>(i)];
            if (target > s.visualEnergy)
                s.visualEnergy = target;
            else
                s.visualEnergy = s.visualEnergy * 0.86f + target * 0.14f;

            if (s.visualEnergy > 0.004f)
            {
                anyActive = true;
                // Visual standing-wave phase scaled to readable 60fps oscillation
                const float visualSpeed = 42.0f + static_cast<float>(i) * 11.0f;
                s.phase += visualSpeed * dtSeconds;
                if (s.phase > juce::MathConstants<float>::twoPi * 100.0f)
                    s.phase -= juce::MathConstants<float>::twoPi * 100.0f;
            }
            else
            {
                s.visualEnergy = 0.0f;
            }
        }
        if (anyActive)
            repaint();
    }

    void GuitarStringsOverlay::paint(juce::Graphics& g)
    {
        const float w = static_cast<float>(getWidth());
        const float h = static_cast<float>(getHeight());

        const auto* modelParam = processor.getAPVTS().getRawParameterValue(donkey::params::guitarModel);
        const bool isNylon = (modelParam != nullptr && modelParam->load(std::memory_order_relaxed) >= 0.5f);

        for (size_t i = 0; i < 6; ++i)
        {
            const auto& s = strings[i];
            const float px = s.pinNormX * w;
            const float py = s.pinNormY * h;
            const float sx = s.saddleNormX * w;
            const float sy = s.saddleNormY * h;
            const float nx = s.neckNormX * w;
            const float ny = s.neckNormY * h;

            // Choose realistic string colors: Phosphor-Bronze Steel vs Classical Nylon
            juce::Colour baseCol, coreHi, shadowCol(0x70000000);
            if (!isNylon)
            {
                if (s.isWound)
                {
                    baseCol = juce::Colour(0xFFB57B45);
                    coreHi  = juce::Colour(0xFFF3CA8D);
                }
                else
                {
                    baseCol = juce::Colour(0xFFA9B1B8);
                    coreHi  = juce::Colour(0xFFF4F7FA);
                }
            }
            else
            {
                if (i < 3) // Silver-plated copper bass strings
                {
                    baseCol = juce::Colour(0xFFBDB9B0);
                    coreHi  = juce::Colour(0xFFF6F4EE);
                }
                else // Rectified translucent nylon trebles
                {
                    baseCol = juce::Colour(0xCCE2D8C4);
                    coreHi  = juce::Colour(0xEEFFFDF7);
                }
            }

            // 1. Short segment from bridge pin to saddle
            g.setColour(shadowCol);
            g.drawLine(px, py + 2.0f, sx, sy + 2.0f, s.thicknessPx + 0.6f);
            g.setColour(baseCol);
            g.drawLine(px, py, sx, sy, s.thicknessPx);

            // 2. Main vibrating segment from saddle (sx, sy) to right edge (nx, ny)
            const float amp = s.visualEnergy * (2.6f - static_cast<float>(i) * 0.25f);
            constexpr int kSegs = 44;

            if (amp < 0.08f)
            {
                // Static razor-sharp studio string with drop shadow + metallic highlight
                g.setColour(shadowCol);
                g.drawLine(sx, sy + 3.2f, nx, ny + 3.2f, s.thicknessPx + 0.8f);

                g.setColour(baseCol);
                g.drawLine(sx, sy, nx, ny, s.thicknessPx);

                g.setColour(coreHi.withAlpha(0.75f));
                g.drawLine(sx, sy - s.thicknessPx * 0.22f, nx, ny - s.thicknessPx * 0.22f,
                           juce::jmax(0.7f, s.thicknessPx * 0.38f));
            }
            else
            {
                // Vibrating standing wave + double-exposure motion blur envelope
                juce::Path upperEnv, lowerEnv, wavePath, shadowPath;
                const float vibSin = std::sin(s.phase);

                for (int k = 0; k <= kSegs; ++k)
                {
                    const float u = static_cast<float>(k) / static_cast<float>(kSegs);
                    const float xPos = sx + (nx - sx) * u;
                    const float yBase = sy + (ny - sy) * u;

                    // Fundamental + 2nd harmonic standing wave envelope anchored at saddle (u=0)
                    const float env = std::sin(u * juce::MathConstants<float>::pi * 0.92f) * amp;
                    const float disp = env * vibSin
                                     + 0.28f * env * std::sin(u * juce::MathConstants<float>::twoPi * 0.9f) * std::cos(s.phase * 1.9f);

                    if (k == 0)
                    {
                        upperEnv.startNewSubPath(xPos, yBase - env);
                        lowerEnv.startNewSubPath(xPos, yBase + env);
                        wavePath.startNewSubPath(xPos, yBase + disp);
                        shadowPath.startNewSubPath(xPos, yBase + 3.4f + disp * 0.5f);
                    }
                    else
                    {
                        upperEnv.lineTo(xPos, yBase - env);
                        lowerEnv.lineTo(xPos, yBase + env);
                        wavePath.lineTo(xPos, yBase + disp);
                        shadowPath.lineTo(xPos, yBase + 3.4f + disp * 0.5f);
                    }
                }

                // Soft acoustic motion blur ghost
                g.setColour(coreHi.withAlpha(0.24f * s.visualEnergy));
                g.strokePath(upperEnv, juce::PathStrokeType(s.thicknessPx * 1.1f));
                g.strokePath(lowerEnv, juce::PathStrokeType(s.thicknessPx * 1.1f));

                // Cast shadow
                g.setColour(shadowCol.withAlpha(0.45f));
                g.strokePath(shadowPath, juce::PathStrokeType(s.thicknessPx + 0.6f));

                // Active vibrating metallic core
                g.setColour(baseCol);
                g.strokePath(wavePath, juce::PathStrokeType(s.thicknessPx));
                g.setColour(coreHi.withAlpha(0.88f));
                g.strokePath(wavePath, juce::PathStrokeType(juce::jmax(0.8f, s.thicknessPx * 0.42f)));
            }
        }
    }

    int GuitarStringsOverlay::findStringAt(juce::Point<float> pos) const noexcept
    {
        const float w = static_cast<float>(getWidth());
        const float h = static_cast<float>(getHeight());
        const float normX = pos.x / juce::jmax(1.0f, w);
        const float normY = pos.y / juce::jmax(1.0f, h);

        if (normX < 0.25f || normX > 1.0f)
            return -1;

        int bestIdx = -1;
        float bestDist = 0.024f; // ~18px tolerance at 760px height
        for (int i = 0; i < 6; ++i)
        {
            const auto& s = strings[static_cast<size_t>(i)];
            const float t = juce::jlimit(0.0f, 1.0f, (normX - s.saddleNormX) / (s.neckNormX - s.saddleNormX));
            const float expectedY = s.saddleNormY + (s.neckNormY - s.saddleNormY) * t;
            const float d = std::abs(normY - expectedY);
            if (d < bestDist)
            {
                bestDist = d;
                bestIdx = i;
            }
        }
        return bestIdx;
    }

    int GuitarStringsOverlay::computeMidiNoteAt(int stringIdx, float normX) const noexcept
    {
        const int base = strings[static_cast<size_t>(juce::jlimit(0, 5, stringIdx))].openMidi;
        // Over bridge & soundhole (x < 0.66) -> open string
        if (normX < 0.665f)
            return base;
        // On visible high fretboard (0.665 .. 1.000) -> frets 12..19
        const float t = juce::jlimit(0.0f, 1.0f, (normX - 0.665f) / 0.335f);
        const int fretOffset = 19 - static_cast<int>(std::round(t * 7.0f));
        return base + fretOffset;
    }

    void GuitarStringsOverlay::pluckString(int stringIdx, float normX, int velocity)
    {
        if (stringIdx < 0 || stringIdx >= 6)
            return;

        if (mouseHeldMidi[static_cast<size_t>(stringIdx)] >= 0)
            processor.postNoteOffFromUI(mouseHeldMidi[static_cast<size_t>(stringIdx)], 1);

        const int midiNote = computeMidiNoteAt(stringIdx, normX);
        mouseHeldMidi[static_cast<size_t>(stringIdx)] = midiNote;
        processor.postNoteOnFromUI(midiNote, velocity, 1);

        strings[static_cast<size_t>(stringIdx)].visualEnergy = 1.0f;
        repaint();
    }

    void GuitarStringsOverlay::releaseActiveMouseStrings()
    {
        for (size_t i = 0; i < 6; ++i)
        {
            if (mouseHeldMidi[i] >= 0)
            {
                processor.postNoteOffFromUI(mouseHeldMidi[i], 1);
                mouseHeldMidi[i] = -1;
            }
        }
        lastDraggedString = -1;
    }

    void GuitarStringsOverlay::mouseDown(const juce::MouseEvent& e)
    {
        const int strIdx = findStringAt(e.position);
        if (strIdx >= 0)
        {
            const float normX = e.position.x / juce::jmax(1.0f, static_cast<float>(getWidth()));
            pluckString(strIdx, normX, 108);
            lastDraggedString = strIdx;
        }
    }

    void GuitarStringsOverlay::mouseDrag(const juce::MouseEvent& e)
    {
        const int strIdx = findStringAt(e.position);
        if (strIdx >= 0 && strIdx != lastDraggedString)
        {
            const float normX = e.position.x / juce::jmax(1.0f, static_cast<float>(getWidth()));
            if (lastDraggedString >= 0)
            {
                // Strum across intermediate strings if mouse moved fast
                const int step = (strIdx > lastDraggedString) ? 1 : -1;
                for (int s = lastDraggedString + step; s != strIdx + step; s += step)
                    pluckString(s, normX, 96);
            }
            else
            {
                pluckString(strIdx, normX, 96);
            }
            lastDraggedString = strIdx;
        }
    }

    void GuitarStringsOverlay::mouseUp(const juce::MouseEvent&)
    {
        releaseActiveMouseStrings();
    }

    bool GuitarStringsOverlay::hitTest(int x, int y)
    {
        const float nx = static_cast<float>(x) / static_cast<float>(juce::jmax(1, getWidth()));
        const float ny = static_cast<float>(y) / static_cast<float>(juce::jmax(1, getHeight()));
        return nx >= 0.24f && ny >= 0.37f && ny <= 0.62f;
    }
}
