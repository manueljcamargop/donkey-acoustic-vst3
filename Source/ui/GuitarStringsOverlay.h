#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

class DonKeyAcousticProcessor;

namespace donkey::ui
{
    // Renders the 6 photorealistic guitar strings anchored at the bridge pins,
    // vibrating in real time from audio telemetry, and allows mouse plucking/strumming.
    class GuitarStringsOverlay : public juce::Component
    {
    public:
        explicit GuitarStringsOverlay(DonKeyAcousticProcessor& proc);

        void paint(juce::Graphics& g) override;
        void updateAnimation(float dtSeconds);

        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;
        bool hitTest(int x, int y) override;

    private:
        int findStringAt(juce::Point<float> pos) const noexcept;
        int computeMidiNoteAt(int stringIdx, float normX) const noexcept;
        void pluckString(int stringIdx, float normX, int velocity);
        void releaseActiveMouseStrings();

        DonKeyAcousticProcessor& processor;

        struct VisualString
        {
            float pinNormX = 0.247f;
            float pinNormY = 0.5f;
            float saddleNormX = 0.272f;
            float saddleNormY = 0.5f;
            float neckNormX = 1.0f;
            float neckNormY = 0.5f;
            float thicknessPx = 2.0f;
            bool isWound = true;
            int openMidi = 40;
            float phase = 0.0f;
            float freqHz = 110.0f;
            float visualEnergy = 0.0f;
        };

        std::array<VisualString, 6> strings;
        int lastDraggedString = -1;
        std::array<int, 6> mouseHeldMidi{};
    };
}
