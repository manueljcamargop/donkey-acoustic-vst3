#include "PhotorealLookAndFeel.h"
#include "BinaryData.h"
#include <cmath>

namespace donkey::ui
{
    PhotorealLookAndFeel::PhotorealLookAndFeel()
    {
        knobCapImage = juce::ImageCache::getFromMemory(DonKeyAssets::knobcap_png,
                                                       DonKeyAssets::knobcap_pngSize);

        setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF231710));
        setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xFF4D3219));
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xFFD5BE93));
        setColour(juce::TextButton::textColourOnId, juce::Colour(0xFFFFD88A));
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xFFF3DDA9));
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xAA170E09));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0x55A88852));
        setColour(juce::Slider::trackColourId, juce::Colour(0xFF5A3B1B));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xFF21150E));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xFFFFDF9B));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0x889C7A46));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(0xFFE2AE54));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xFF1D130D));
        setColour(juce::PopupMenu::textColourId, juce::Colour(0xFFE8D2A4));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xFF4D3219));
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colour(0xFFFFE6B0));
    }

    void PhotorealLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                                int x, int y, int width, int height,
                                                float sliderPos,
                                                float rotaryStartAngle,
                                                float rotaryEndAngle,
                                                juce::Slider& slider)
    {
        const float boundsSize = static_cast<float>(juce::jmin(width, height));
        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float outerR = boundsSize * 0.47f;
        const float knobR  = boundsSize * 0.37f;
        const float angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);

        // Engraved scale ticks around the knob on the spruce/walnut faceplate
        constexpr int kNumTicks = 11;
        for (int i = 0; i < kNumTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(kNumTicks - 1);
            const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const bool active = (t <= sliderPos + 0.01f);

            const float r0 = knobR + 3.5f;
            const float r1 = outerR + (i % 5 == 0 ? 2.0f : 0.0f);
            const float sx = cx + std::sin(a) * r0;
            const float sy = cy - std::cos(a) * r0;
            const float ex = cx + std::sin(a) * r1;
            const float ey = cy - std::cos(a) * r1;

            g.setColour(active ? juce::Colour(0xFFE8A43C) : juce::Colour(0x883A2616));
            g.drawLine(sx, sy, ex, ey, (i % 5 == 0) ? 1.8f : 1.1f);
        }

        // Subtle glowing amber arc under active range
        {
            juce::Path arcPath;
            arcPath.addCentredArc(cx, cy, knobR + 2.0f, knobR + 2.0f, 0.0f,
                                  rotaryStartAngle, angle, true);
            g.setColour(juce::Colour(0x99F2A93B));
            g.strokePath(arcPath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }

        // Studio cast shadow onto wood surface
        {
            juce::ColourGradient shadow(juce::Colour(0xC8070402), cx + 2.5f, cy + 4.5f,
                                        juce::Colour(0x00070402), cx + 2.5f + knobR * 1.32f, cy + 4.5f + knobR * 1.32f,
                                        true);
            g.setGradientFill(shadow);
            g.fillEllipse(cx - knobR * 1.25f + 2.5f, cy - knobR * 1.25f + 4.5f,
                          knobR * 2.5f, knobR * 2.5f);
        }

        // Photorealistic machined brass & ebony knob cap texture
        const juce::Rectangle<float> knobRect(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
        if (knobCapImage.isValid())
        {
            // Keep studio top-left highlight realistic while subtly rotating grain
            g.drawImage(knobCapImage, knobRect, juce::RectanglePlacement::stretchToFit);
        }
        else
        {
            g.setColour(juce::Colour(0xFF2B221B));
            g.fillEllipse(knobRect);
            g.setColour(juce::Colour(0xFFB5945B));
            g.drawEllipse(knobRect, 2.2f);
        }

        // Machined antique-brass & luminous amber pointer line inside ebony cap
        const float pInner = knobR * 0.22f;
        const float pOuter = knobR * 0.72f;
        const float px0 = cx + std::sin(angle) * pInner;
        const float py0 = cy - std::cos(angle) * pInner;
        const float px1 = cx + std::sin(angle) * pOuter;
        const float py1 = cy - std::cos(angle) * pOuter;

        // Pointer shadow
        g.setColour(juce::Colour(0xAA000000));
        g.drawLine(px0 + 0.8f, py0 + 1.0f, px1 + 0.8f, py1 + 1.0f, 3.0f);

        // Warm ivory/brass pointer
        g.setColour(slider.isMouseOverOrDragging() ? juce::Colour(0xFFFFDF94) : juce::Colour(0xFFE7C784));
        g.drawLine(px0, py0, px1, py1, 2.4f);

        // Glowing tip dot
        g.setColour(juce::Colour(0xFFFFB948));
        g.fillEllipse(px1 - 1.8f, py1 - 1.8f, 3.6f, 3.6f);
    }

    void PhotorealLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                                    juce::Button& button,
                                                    const juce::Colour&,
                                                    bool isHighlighted,
                                                    bool isDown)
    {
        const auto r = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool isOn = button.getToggleState();

        // Dark recessed walnut plate
        juce::Colour topCol = isOn ? juce::Colour(0xFF5A3B1B) : juce::Colour(0xFF261810);
        juce::Colour botCol = isOn ? juce::Colour(0xFF39230E) : juce::Colour(0xFF170E09);
        if (isHighlighted)
        {
            topCol = topCol.brighter(0.16f);
            botCol = botCol.brighter(0.12f);
        }
        if (isDown)
        {
            topCol = topCol.darker(0.18f);
            botCol = botCol.darker(0.10f);
        }

        juce::ColourGradient grad(topCol, r.getX(), r.getY(), botCol, r.getX(), r.getBottom(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(r, 4.5f);

        // Brushed antique-brass border
        g.setColour(isOn ? juce::Colour(0xFFE2AE54) : juce::Colour(0x888F7343));
        g.drawRoundedRectangle(r, 4.5f, isOn ? 1.4f : 1.0f);

        // Subtle warm LED indicator bar on top edge when toggled ON
        if (isOn)
        {
            g.setColour(juce::Colour(0xCCF7B84B));
            g.fillRoundedRectangle(r.getCentreX() - r.getWidth() * 0.22f, r.getY() + 2.0f,
                                   r.getWidth() * 0.44f, 2.0f, 1.0f);
        }
    }

    void PhotorealLookAndFeel::drawButtonText(juce::Graphics& g,
                                              juce::TextButton& button,
                                              bool,
                                              bool)
    {
        const bool isOn = button.getToggleState();
        g.setFont(getTextButtonFont(button, button.getHeight()));
        g.setColour(isOn ? juce::Colour(0xFFFFE6B0) : juce::Colour(0xFFD0B88C));
        g.drawFittedText(button.getButtonText(),
                         button.getLocalBounds().reduced(4, 2),
                         juce::Justification::centred, 1);
    }

    juce::Font PhotorealLookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight)
    {
        return juce::FontOptions(juce::jlimit(10.0f, 13.5f, static_cast<float>(buttonHeight) * 0.44f))
            .withStyle("Bold");
    }
}
