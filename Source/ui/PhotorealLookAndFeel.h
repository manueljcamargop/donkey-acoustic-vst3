#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace donkey::ui
{
    class PhotorealLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        PhotorealLookAndFeel();

        void drawRotarySlider(juce::Graphics& g,
                              int x, int y, int width, int height,
                              float sliderPosProportional,
                              float rotaryStartAngle,
                              float rotaryEndAngle,
                              juce::Slider& slider) override;

        void drawButtonBackground(juce::Graphics& g,
                                  juce::Button& button,
                                  const juce::Colour& backgroundColour,
                                  bool shouldDrawButtonAsHighlighted,
                                  bool shouldDrawButtonAsDown) override;

        void drawButtonText(juce::Graphics& g,
                            juce::TextButton& button,
                            bool shouldDrawButtonAsHighlighted,
                            bool shouldDrawButtonAsDown) override;

        juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override;

    private:
        juce::Image knobCapImage;
    };
}
