#pragma once

#include "PluginProcessor.h"
#include "ui/PhotorealLookAndFeel.h"
#include "ui/GuitarStringsOverlay.h"
#include "ui/AmberOledDisplay.h"
#include "ui/AuditionStrip.h"
#include "ui/CreditsOverlay.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

class DonKeyAcousticEditor : public juce::AudioProcessorEditor,
                             private juce::Timer,
                             private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit DonKeyAcousticEditor(DonKeyAcousticProcessor& proc);
    ~DonKeyAcousticEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void syncModeButtonsFromState();
    void setupKnob(juce::Slider& slider,
                   const juce::String& paramId,
                   const juce::String& displayName,
                   std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& attachment);
    juce::File exportPatternToTempMidiFile() const;
    void savePatternMidiWithDialog();

    class MidiDragTile : public juce::Component,
                         public juce::SettableTooltipClient
    {
    public:
        explicit MidiDragTile(DonKeyAcousticEditor& ed) : owner(ed)
        {
            setMouseCursor(juce::MouseCursor::DraggingHandCursor);
            setTooltip("Arrastra este bloque al DAW para copiar el patron MIDI rasgueado");
        }
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent&) override { dragging = false; }
        void mouseUp(const juce::MouseEvent&) override { if (dragging) { dragging = false; repaint(); } }
        void mouseDrag(const juce::MouseEvent& e) override;

    private:
        DonKeyAcousticEditor& owner;
        bool dragging = false;
    };

    DonKeyAcousticProcessor& processor;
    donkey::ui::PhotorealLookAndFeel lookAndFeel;

    juce::Image bgImage;
    juce::Image donKeyIcon;

    // Top console controls
    juce::ImageButton donKeyLogoBtn;
    juce::TextButton steelBtn{ "STEEL" };
    juce::TextButton nylonBtn{ "NYLON" };

    juce::TextButton styleAutoBtn{ "AUTO" };
    juce::TextButton styleFingerBtn{ "FINGER" };
    juce::TextButton stylePickBtn{ "PICK" };

    juce::TextButton chokeBtn{ "6-STR" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chokeAttach;

    donkey::ui::AmberOledDisplay oledDisplay;

    juce::Slider widthKnob;
    juce::Slider gainKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> widthAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttach;

    // Center interactive vibrating strings
    donkey::ui::GuitarStringsOverlay stringsOverlay;

    // Lower spruce preamp 6-knob bank
    struct KnobSlot
    {
        juce::Slider slider;
        juce::String label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    std::array<KnobSlot, 6> preampKnobs;

    // Bottom console strip
    donkey::ui::AuditionStrip auditionStrip;
    juce::TextButton presetBtn{ "PRESET" };
    juce::TextButton creditsBtn{ "CREDITS" };

    // Strum & Rhythm Groove Bar
    juce::TextButton strumModeBtn{ "STRUM" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> strumModeAttach;
    juce::Slider strumSpeedKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> strumSpeedAttach;
    juce::ComboBox patternBox;
    juce::TextButton patternPlayBtn{ "PLAY" };
    juce::TextButton syncHostBtn{ "SYNC" };
    juce::Slider bpmSlider;
    MidiDragTile dragMidiTile{ *this };
    juce::TextButton saveMidiBtn{ ".MID" };
    std::unique_ptr<juce::FileChooser> midiFileChooser;

    // Modal credits overlay
    donkey::ui::CreditsOverlay creditsOverlay;

    float meterL = 0.0f;
    float meterR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DonKeyAcousticEditor)
};
