#pragma once

#include "BinaryData.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace donkey::ui
{
    class CreditsOverlay : public juce::Component
    {
    public:
        CreditsOverlay()
        {
            iconImg = juce::ImageCache::getFromMemory(DonKeyAssets::donkeyicon256_png,
                                                      DonKeyAssets::donkeyicon256_pngSize);

            creditsEditor.setMultiLine(true);
            creditsEditor.setReadOnly(true);
            creditsEditor.setScrollbarsShown(true);
            creditsEditor.setCaretVisible(false);
            creditsEditor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xFF140D09));
            creditsEditor.setColour(juce::TextEditor::textColourId, juce::Colour(0xFFEBD7B2));
            creditsEditor.setColour(juce::TextEditor::outlineColourId, juce::Colour(0x779A7B47));
            creditsEditor.setFont(juce::FontOptions(12.5f));
            creditsEditor.setText(juce::String::fromUTF8(DonKeyAssets::CREDITS_txt,
                                                         DonKeyAssets::CREDITS_txtSize),
                                  false);
            addAndMakeVisible(creditsEditor);

            closeButton.setButtonText("CERRAR");
            closeButton.onClick = [this]() { setVisible(false); };
            addAndMakeVisible(closeButton);

            githubButton.setButtonText("GITHUB REPO");
            githubButton.onClick = []()
            {
                juce::URL("https://github.com/manueljcamargop/donkey-acoustic-vst3").launchInDefaultBrowser();
            };
            addAndMakeVisible(githubButton);
        }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(juce::Colour(0xCC070402));

            const auto card = getCardBounds().toFloat();
            juce::ColourGradient bg(juce::Colour(0xFF281911), card.getX(), card.getY(),
                                    juce::Colour(0xFF150C07), card.getX(), card.getBottom(), false);
            g.setGradientFill(bg);
            g.fillRoundedRectangle(card, 10.0f);

            g.setColour(juce::Colour(0xFFCBA258));
            g.drawRoundedRectangle(card, 10.0f, 1.8f);

            // Official Don Key icon
            if (iconImg.isValid())
            {
                const juce::Rectangle<float> iconRect(card.getX() + 22.0f, card.getY() + 18.0f, 76.0f, 76.0f);
                g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                g.drawImage(iconImg, iconRect, juce::RectanglePlacement::centred);
            }

            g.setFont(juce::FontOptions(22.0f).withStyle("Bold"));
            g.setColour(juce::Colour(0xFFFFDF9B));
            g.drawText("DON-KEY ACOUSTIC  v1.0.0",
                       static_cast<int>(card.getX() + 112.0f), static_cast<int>(card.getY() + 20.0f),
                       static_cast<int>(card.getWidth() - 140.0f), 28,
                       juce::Justification::centredLeft, false);

            g.setFont(juce::FontOptions(13.0f).withStyle("Bold"));
            g.setColour(juce::Colour(0xFFD69F45));
            g.drawText(juce::String::fromUTF8("\xC2\xA9 2026 Manuel Camargo  \xE2\x80\xA2  Don-Key Plugins  \xE2\x80\xA2  GPLv3 + CC0-1.0"),
                       static_cast<int>(card.getX() + 112.0f), static_cast<int>(card.getY() + 48.0f),
                       static_cast<int>(card.getWidth() - 140.0f), 20,
                       juce::Justification::centredLeft, false);

            g.setFont(juce::FontOptions(11.5f));
            g.setColour(juce::Colour(0xFFC6AE84));
            g.drawText("Creditos, Licencias Open-Source (CC0) y Atribuciones",
                       static_cast<int>(card.getX() + 112.0f), static_cast<int>(card.getY() + 70.0f),
                       static_cast<int>(card.getWidth() - 140.0f), 18,
                       juce::Justification::centredLeft, false);
        }

        void resized() override
        {
            const auto card = getCardBounds();
            creditsEditor.setBounds(card.getX() + 22, card.getY() + 108,
                                    card.getWidth() - 44, card.getHeight() - 166);
            githubButton.setBounds(card.getX() + 22, card.getBottom() - 46, 130, 30);
            closeButton.setBounds(card.getRight() - 132, card.getBottom() - 46, 110, 30);
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            if (!getCardBounds().contains(e.getPosition()))
                setVisible(false);
        }

    private:
        juce::Rectangle<int> getCardBounds() const noexcept
        {
            return getLocalBounds().withSizeKeepingCentre(
                juce::jmin(680, getWidth() - 60),
                juce::jmin(460, getHeight() - 60));
        }

        juce::Image iconImg;
        juce::TextEditor creditsEditor;
        juce::TextButton githubButton;
        juce::TextButton closeButton;
    };
}
