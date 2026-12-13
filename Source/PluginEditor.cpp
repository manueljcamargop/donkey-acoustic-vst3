#include "PluginEditor.h"
#include "BinaryData.h"

DonKeyAcousticEditor::DonKeyAcousticEditor(DonKeyAcousticProcessor& proc)
    : AudioProcessorEditor(&proc),
      processor(proc),
      oledDisplay(proc),
      stringsOverlay(proc),
      auditionStrip(proc)
{
    setLookAndFeel(&lookAndFeel);

    bgImage = juce::ImageCache::getFromMemory(DonKeyAssets::guitarstudiobg_jpg,
                                              DonKeyAssets::guitarstudiobg_jpgSize);
    donKeyIcon = juce::ImageCache::getFromMemory(DonKeyAssets::donkeyicon256_png,
                                                 DonKeyAssets::donkeyicon256_pngSize);

    // Clickable Don Key Icon Badge (opens Credits & Open-Source CC0 Licenses)
    donKeyLogoBtn.setImages(false, true, true,
                            donKeyIcon, 1.0f, juce::Colours::transparentBlack,
                            donKeyIcon, 1.0f, juce::Colour(0x22FFD780),
                            donKeyIcon, 0.9f, juce::Colour(0x44000000));
    donKeyLogoBtn.setTooltip("Don-Key Plugins — Click para ver Creditos y Licencias CC0");
    donKeyLogoBtn.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    donKeyLogoBtn.onClick = [this]() { creditsOverlay.setVisible(true); creditsOverlay.toFront(true); };
    addAndMakeVisible(donKeyLogoBtn);

    // Guitar Model selectors
    auto setChoice = [this](const char* id, int idx)
    {
        if (auto* p = processor.getAPVTS().getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(idx)));
    };

    steelBtn.onClick = [setChoice]() { setChoice(donkey::params::guitarModel, 0); };
    nylonBtn.onClick = [setChoice]() { setChoice(donkey::params::guitarModel, 1); };
    addAndMakeVisible(steelBtn);
    addAndMakeVisible(nylonBtn);

    // Play Style selectors
    styleAutoBtn.onClick   = [setChoice]() { setChoice(donkey::params::playStyle, 0); };
    styleFingerBtn.onClick = [setChoice]() { setChoice(donkey::params::playStyle, 1); };
    stylePickBtn.onClick   = [setChoice]() { setChoice(donkey::params::playStyle, 2); };
    addAndMakeVisible(styleAutoBtn);
    addAndMakeVisible(styleFingerBtn);
    addAndMakeVisible(stylePickBtn);

    // 6-String physical choke toggle
    chokeBtn.setClickingTogglesState(true);
    chokeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), donkey::params::stringChoke, chokeBtn);
    addAndMakeVisible(chokeBtn);

    addAndMakeVisible(oledDisplay);

    // Top-right mini knobs (Stereo Width & Master Gain)
    setupKnob(widthKnob, donkey::params::stereoWidth, "WIDTH", widthAttach);
    setupKnob(gainKnob, donkey::params::masterGainDb, "GAIN", gainAttach);

    // Interactive vibrating strings over the soundboard
    addAndMakeVisible(stringsOverlay);

    // Strum & Rhythm Groove Bar (sits on upper Sitka spruce above rosette)
    strumModeBtn.setClickingTogglesState(true);
    strumModeBtn.setTooltip("Modo Rasgueo MIDI: C1=Abajo, D1=Arriba, E1=Apagado, F1=Suave, G1=Bajo, A1=Agudas | Acordes en C2+");
    strumModeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.getAPVTS(), donkey::params::strumMode, strumModeBtn);
    addAndMakeVisible(strumModeBtn);

    setupKnob(strumSpeedKnob, donkey::params::strumSpeedMs, "STRUM SPEED", strumSpeedAttach);
    strumSpeedKnob.setTooltip("Velocidad entre cuerdas al rasguear (ms)");

    {
        const auto& pats = donkey::midi::getGuitarPatterns();
        for (size_t i = 0; i < pats.size(); ++i)
            patternBox.addItem(pats[i].name, static_cast<int>(i) + 1);
        patternBox.setSelectedId(processor.getPatternIndex() + 1, juce::dontSendNotification);
        patternBox.onChange = [this]()
        {
            const int idx = juce::jmax(0, patternBox.getSelectedId() - 1);
            processor.setPatternIndex(idx);
            const auto& p = donkey::midi::getGuitarPatterns();
            if (idx < static_cast<int>(p.size()))
            {
                bpmSlider.setValue(p[static_cast<size_t>(idx)].defaultBpm, juce::dontSendNotification);
                oledDisplay.setTemporaryHint("RITMO", p[static_cast<size_t>(idx)].name);
            }
        };
        addAndMakeVisible(patternBox);
    }

    patternPlayBtn.setClickingTogglesState(true);
    patternPlayBtn.setToggleState(processor.isPatternPlaying(), juce::dontSendNotification);
    patternPlayBtn.setTooltip("Reproducir / detener el ritmo seleccionado (sigue tus acordes MIDI o los botones Em..F)");
    patternPlayBtn.onClick = [this]()
    {
        const bool play = patternPlayBtn.getToggleState();
        processor.setPatternPlaying(play);
        patternPlayBtn.setButtonText(play ? "STOP" : "PLAY");
    };
    patternPlayBtn.setButtonText(processor.isPatternPlaying() ? "STOP" : "PLAY");
    addAndMakeVisible(patternPlayBtn);

    syncHostBtn.setClickingTogglesState(true);
    syncHostBtn.setToggleState(processor.isPatternSyncToHost(), juce::dontSendNotification);
    syncHostBtn.setTooltip("Sincronizar tempo con el DAW (desactiva para usar BPM propio)");
    syncHostBtn.onClick = [this]()
    {
        const bool sync = syncHostBtn.getToggleState();
        processor.setPatternSyncToHost(sync);
        bpmSlider.setEnabled(!sync);
    };
    addAndMakeVisible(syncHostBtn);

    bpmSlider.setSliderStyle(juce::Slider::LinearBar);
    bpmSlider.setRange(40.0, 220.0, 1.0);
    bpmSlider.setValue(processor.getPatternInternalBpm(), juce::dontSendNotification);
    bpmSlider.setTextValueSuffix(" BPM");
    bpmSlider.setEnabled(!processor.isPatternSyncToHost());
    bpmSlider.onValueChange = [this]()
    {
        processor.setPatternInternalBpm(bpmSlider.getValue());
    };
    addAndMakeVisible(bpmSlider);

    addAndMakeVisible(dragMidiTile);

    saveMidiBtn.setTooltip("Guardar el patron actual como archivo .mid");
    saveMidiBtn.onClick = [this]() { savePatternMidiWithDialog(); };
    addAndMakeVisible(saveMidiBtn);

    // Lower spruce 6-knob boutique preamp
    struct Spec { const char* id; const char* label; };
    static constexpr std::array<Spec, 6> kKnobSpecs{{
        { donkey::params::pluckAttack,   "ATTACK" },
        { donkey::params::sustainMs,     "SUSTAIN" },
        { donkey::params::bodyResonance, "BODY RES" },
        { donkey::params::toneBright,    "TONE" },
        { donkey::params::chorusMix,     "CHORUS" },
        { donkey::params::reverbMix,     "REVERB" }
    }};

    for (size_t i = 0; i < 6; ++i)
    {
        preampKnobs[i].label = kKnobSpecs[i].label;
        setupKnob(preampKnobs[i].slider, kKnobSpecs[i].id, kKnobSpecs[i].label, preampKnobs[i].attachment);
    }

    // Bottom audition strip & preset / credits buttons
    addAndMakeVisible(auditionStrip);

    presetBtn.setButtonText("PRESET 1/4");
    presetBtn.onClick = [this]()
    {
        const int next = (processor.getCurrentProgram() + 1) % processor.getNumPrograms();
        processor.setCurrentProgram(next);
        presetBtn.setButtonText("PRESET " + juce::String(next + 1) + "/4");
        oledDisplay.setTemporaryHint("PRESET", processor.getProgramName(next));
    };
    addAndMakeVisible(presetBtn);

    creditsBtn.setButtonText("CREDITS");
    creditsBtn.onClick = [this]() { creditsOverlay.setVisible(true); creditsOverlay.toFront(true); };
    addAndMakeVisible(creditsBtn);

    addChildComponent(creditsOverlay);

    processor.getAPVTS().addParameterListener(donkey::params::guitarModel, this);
    processor.getAPVTS().addParameterListener(donkey::params::playStyle, this);
    syncModeButtonsFromState();

    // Fixed 3:2 aspect ratio matching guitar-studio-bg.jpg (1248x832)
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio(1.5);
    setResizeLimits(900, 600, 1500, 1000);
    setSize(1140, 760);

    startTimerHz(60);
}

DonKeyAcousticEditor::~DonKeyAcousticEditor()
{
    stopTimer();
    processor.getAPVTS().removeParameterListener(donkey::params::guitarModel, this);
    processor.getAPVTS().removeParameterListener(donkey::params::playStyle, this);
    setLookAndFeel(nullptr);
}

void DonKeyAcousticEditor::setupKnob(juce::Slider& slider,
                                     const juce::String& paramId,
                                     const juce::String& displayName,
                                     std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& attachment)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f,
                               true);
    slider.onValueChange = [this, &slider, displayName, paramId]()
    {
        if (slider.isMouseOverOrDragging())
        {
            juce::String unit;
            if (auto* param = processor.getAPVTS().getParameter(paramId))
                unit = param->getLabel();
            const juce::String valStr = juce::String(slider.getValue(), 1) + (unit.isNotEmpty() ? (" " + unit) : "");
            oledDisplay.setTemporaryHint(displayName, valStr);
        }
    };
    addAndMakeVisible(slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.getAPVTS(), paramId, slider);
}

void DonKeyAcousticEditor::parameterChanged(const juce::String&, float)
{
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<DonKeyAcousticEditor>(this)]()
    {
        if (safeThis != nullptr)
            safeThis->syncModeButtonsFromState();
    });
}

void DonKeyAcousticEditor::syncModeButtonsFromState()
{
    const auto* m = processor.getAPVTS().getRawParameterValue(donkey::params::guitarModel);
    const int modelIdx = (m != nullptr) ? static_cast<int>(m->load(std::memory_order_relaxed)) : 0;
    steelBtn.setToggleState(modelIdx == 0, juce::dontSendNotification);
    nylonBtn.setToggleState(modelIdx == 1, juce::dontSendNotification);

    const auto* s = processor.getAPVTS().getRawParameterValue(donkey::params::playStyle);
    const int styleIdx = (s != nullptr) ? static_cast<int>(s->load(std::memory_order_relaxed)) : 0;
    styleAutoBtn.setToggleState(styleIdx == 0, juce::dontSendNotification);
    styleFingerBtn.setToggleState(styleIdx == 1, juce::dontSendNotification);
    stylePickBtn.setToggleState(styleIdx == 2, juce::dontSendNotification);
}

void DonKeyAcousticEditor::timerCallback()
{
    stringsOverlay.updateAnimation(1.0f / 60.0f);
    oledDisplay.tick();

    const float pL = processor.getEngine().getPeakLeft();
    const float pR = processor.getEngine().getPeakRight();
    meterL = (pL > meterL) ? pL : (meterL * 0.88f);
    meterR = (pR > meterR) ? pR : (meterR * 0.88f);

    if (meterL > 0.002f || meterR > 0.002f)
        repaint(static_cast<int>(getWidth() * 0.94f), 0,
                static_cast<int>(getWidth() * 0.06f), static_cast<int>(getHeight() * 0.12f));

    if (processor.isPatternSyncToHost())
    {
        const double eff = std::round(processor.getEffectiveBpm());
        if (std::abs(bpmSlider.getValue() - eff) >= 0.5)
            bpmSlider.setValue(eff, juce::dontSendNotification);
    }
}

void DonKeyAcousticEditor::paint(juce::Graphics& g)
{
    const float w = static_cast<float>(getWidth());
    const float h = static_cast<float>(getHeight());

    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);

    if (bgImage.isValid())
        g.drawImage(bgImage, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    else
        g.fillAll(juce::Colour(0xFF2B1C12));

    // Top-left Don Key title next to Don Key icon
    {
        const float tx = w * 0.072f;
        const float ty = h * 0.022f;
        g.setFont(juce::FontOptions(juce::jmax(13.0f, h * 0.023f)).withStyle("Bold"));
        g.setColour(juce::Colour(0xFFFFDF9B));
        g.drawText("DON-KEY ACOUSTIC",
                   static_cast<int>(tx), static_cast<int>(ty),
                   static_cast<int>(w * 0.22f), static_cast<int>(h * 0.036f),
                   juce::Justification::centredLeft, false);

        g.setFont(juce::FontOptions(juce::jmax(9.5f, h * 0.014f)).withStyle("Bold"));
        g.setColour(juce::Colour(0xFFD2A459));
        g.drawText(juce::String::fromUTF8("CC0 LUTHIER SERIES  \xE2\x80\xA2  MANUEL CAMARGO"),
                   static_cast<int>(tx), static_cast<int>(ty + h * 0.033f),
                   static_cast<int>(w * 0.24f), static_cast<int>(h * 0.024f),
                   juce::Justification::centredLeft, false);
    }

    // Subtle labels for top-right mini knobs (WIDTH / GAIN)
    {
        g.setFont(juce::FontOptions(juce::jmax(8.5f, h * 0.0115f)).withStyle("Bold"));
        g.setColour(juce::Colour(0xFFD7BA82));
        g.drawText("WIDTH",
                   static_cast<int>(w * 0.866f), static_cast<int>(h * 0.071f),
                   static_cast<int>(w * 0.044f), static_cast<int>(h * 0.018f),
                   juce::Justification::centred, false);
        g.drawText("GAIN",
                   static_cast<int>(w * 0.914f), static_cast<int>(h * 0.071f),
                   static_cast<int>(w * 0.044f), static_cast<int>(h * 0.018f),
                   juce::Justification::centred, false);
    }

    // Top-right studio stereo peak meter inside walnut bezel
    {
        const float mx = w * 0.963f;
        const float my = h * 0.022f;
        const float mw = w * 0.017f;
        const float mh = h * 0.072f;
        const float barW = (mw - 3.0f) * 0.5f;

        g.setColour(juce::Colour(0xCC0A0705));
        g.fillRoundedRectangle(mx - 2.0f, my - 2.0f, mw + 4.0f, mh + 4.0f, 3.0f);
        g.setColour(juce::Colour(0x779A7B47));
        g.drawRoundedRectangle(mx - 2.0f, my - 2.0f, mw + 4.0f, mh + 4.0f, 3.0f, 1.0f);

        auto drawBar = [&](float bx, float level)
        {
            const float norm = juce::jlimit(0.0f, 1.0f, level);
            const float fillH = norm * mh;
            if (fillH > 0.5f)
            {
                juce::ColourGradient grad(juce::Colour(0xFFE05230), bx, my,
                                          juce::Colour(0xFFFFC145), bx, my + mh, false);
                grad.addColour(0.35, juce::Colour(0xFFFFC84B));
                g.setGradientFill(grad);
                g.fillRoundedRectangle(bx, my + mh - fillH, barW, fillH, 1.2f);
            }
        };

        drawBar(mx, meterL);
        drawBar(mx + barW + 3.0f, meterR);
    }

    // Upper Sitka spruce smoked-walnut Strum & Rhythm Groove Bar
    {
        const auto bar = juce::Rectangle<float>(w * 0.075f, h * 0.120f, w * 0.850f, h * 0.064f);
        g.setColour(juce::Colour(0xCC160D08));
        g.fillRoundedRectangle(bar, 8.0f);
        g.setColour(juce::Colour(0x779A7B47));
        g.drawRoundedRectangle(bar, 8.0f, 1.0f);

        g.setFont(juce::FontOptions(juce::jmax(8.5f, h * 0.0115f)).withStyle("Bold"));
        g.setColour(juce::Colour(0xFFD7BA82));
        g.drawText("MS",
                   static_cast<int>(w * 0.172f), static_cast<int>(h * 0.163f),
                   static_cast<int>(w * 0.036f), static_cast<int>(h * 0.018f),
                   juce::Justification::centred, false);
    }

    // Lower spruce preamp subtle smoked-walnut rail & engraved brass knob nameplates
    {
        const auto rail = juce::Rectangle<float>(w * 0.075f, h * 0.697f, w * 0.850f, h * 0.173f);
        g.setColour(juce::Colour(0x28120905));
        g.fillRoundedRectangle(rail, 12.0f);
        g.setColour(juce::Colour(0x40543419));
        g.drawRoundedRectangle(rail, 12.0f, 1.0f);

        const float slotW = rail.getWidth() / 6.0f;
        for (size_t i = 0; i < 6; ++i)
        {
            const float cx = rail.getX() + (static_cast<float>(i) + 0.5f) * slotW;
            const juce::Rectangle<float> plate(cx - slotW * 0.36f, h * 0.830f, slotW * 0.72f, h * 0.028f);

            g.setColour(juce::Colour(0xDC1B110B));
            g.fillRoundedRectangle(plate, 3.5f);
            g.setColour(juce::Colour(0x88B18B4D));
            g.drawRoundedRectangle(plate, 3.5f, 1.0f);

            g.setFont(juce::FontOptions(juce::jmax(10.0f, h * 0.015f)).withStyle("Bold"));
            g.setColour(juce::Colour(0xFFF3D598));
            g.drawText(preampKnobs[i].label, plate, juce::Justification::centred, false);
        }
    }
}

void DonKeyAcousticEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();

    // Top-left Don Key Logo Badge
    const int iconSize = juce::roundToInt(h * 0.068f);
    donKeyLogoBtn.setBounds(juce::roundToInt(w * 0.018f),
                            juce::roundToInt(h * 0.025f),
                            iconSize, iconSize);

    // Center-left Guitar Model / Style / Choke buttons inside top walnut frame
    const int topY = juce::roundToInt(h * 0.024f);
    const int btnH = juce::roundToInt(h * 0.033f);
    const int row2Y = topY + btnH + juce::roundToInt(h * 0.006f);

    const int modX = juce::roundToInt(w * 0.315f);
    const int modW = juce::roundToInt(w * 0.160f);
    steelBtn.setBounds(modX, topY, modW / 2 - 2, btnH);
    nylonBtn.setBounds(modX + modW / 2 + 2, topY, modW / 2 - 2, btnH);

    chokeBtn.setBounds(modX, row2Y, modW, btnH);

    const int styX = juce::roundToInt(w * 0.490f);
    const int styW = juce::roundToInt(w * 0.180f);
    const int sw = (styW - 6) / 3;
    styleAutoBtn.setBounds(styX, topY, sw, btnH * 2 + juce::roundToInt(h * 0.006f));
    styleFingerBtn.setBounds(styX + sw + 3, topY, sw, btnH * 2 + juce::roundToInt(h * 0.006f));
    stylePickBtn.setBounds(styX + (sw + 3) * 2, topY, sw, btnH * 2 + juce::roundToInt(h * 0.006f));

    // Top-right-center Amber OLED Display
    oledDisplay.setBounds(juce::roundToInt(w * 0.686f),
                          juce::roundToInt(h * 0.018f),
                          juce::roundToInt(w * 0.172f),
                          juce::roundToInt(h * 0.080f));

    // Top-right Width & Gain mini knobs
    const int miniKnobSize = juce::roundToInt(h * 0.052f);
    widthKnob.setBounds(juce::roundToInt(w * 0.869f), juce::roundToInt(h * 0.017f), miniKnobSize, miniKnobSize);
    gainKnob.setBounds(juce::roundToInt(w * 0.917f), juce::roundToInt(h * 0.017f), miniKnobSize, miniKnobSize);

    // Center vibrating strings overlay
    stringsOverlay.setBounds(getLocalBounds());

    // Upper Strum & Rhythm Groove Bar
    {
        const int barY = juce::roundToInt(h * 0.128f);
        const int barH = juce::roundToInt(h * 0.048f);

        strumModeBtn.setBounds(juce::roundToInt(w * 0.088f), barY, juce::roundToInt(w * 0.076f), barH);

        const int spdSize = juce::roundToInt(h * 0.044f);
        strumSpeedKnob.setBounds(juce::roundToInt(w * 0.172f), juce::roundToInt(h * 0.123f), spdSize, spdSize);

        patternBox.setBounds(juce::roundToInt(w * 0.218f), barY, juce::roundToInt(w * 0.235f), barH);
        patternPlayBtn.setBounds(juce::roundToInt(w * 0.463f), barY, juce::roundToInt(w * 0.080f), barH);
        syncHostBtn.setBounds(juce::roundToInt(w * 0.553f), barY, juce::roundToInt(w * 0.068f), barH);
        bpmSlider.setBounds(juce::roundToInt(w * 0.630f), barY, juce::roundToInt(w * 0.095f), barH);
        dragMidiTile.setBounds(juce::roundToInt(w * 0.736f), barY, juce::roundToInt(w * 0.112f), barH);
        saveMidiBtn.setBounds(juce::roundToInt(w * 0.856f), barY, juce::roundToInt(w * 0.056f), barH);
    }

    // Lower spruce 6-knob boutique preamp
    const float railX = w * 0.075f;
    const float slotW = (w * 0.850f) / 6.0f;
    const int knobSize = juce::roundToInt(h * 0.112f);
    const int knobY = juce::roundToInt(h * 0.715f);

    for (size_t i = 0; i < 6; ++i)
    {
        const int cx = juce::roundToInt(railX + (static_cast<float>(i) + 0.5f) * slotW);
        preampKnobs[i].slider.setBounds(cx - knobSize / 2, knobY, knobSize, knobSize);
    }

    // Bottom walnut console strip
    auditionStrip.setBounds(juce::roundToInt(w * 0.018f),
                            juce::roundToInt(h * 0.900f),
                            juce::roundToInt(w * 0.815f),
                            juce::roundToInt(h * 0.078f));

    presetBtn.setBounds(juce::roundToInt(w * 0.844f),
                        juce::roundToInt(h * 0.908f),
                        juce::roundToInt(w * 0.068f),
                        juce::roundToInt(h * 0.062f));

    creditsBtn.setBounds(juce::roundToInt(w * 0.918f),
                         juce::roundToInt(h * 0.908f),
                         juce::roundToInt(w * 0.066f),
                         juce::roundToInt(h * 0.062f));

    creditsOverlay.setBounds(getLocalBounds());
}

void DonKeyAcousticEditor::MidiDragTile::paint(juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(dragging ? juce::Colour(0xFF4D3219) : juce::Colour(0xFF231710));
    g.fillRoundedRectangle(r, 4.5f);
    g.setColour(dragging ? juce::Colour(0xFFE2AE54) : juce::Colour(0x999C7A46));
    g.drawRoundedRectangle(r, 4.5f, 1.1f);

    g.setFont(juce::FontOptions(juce::jlimit(9.5f, 12.5f, static_cast<float>(getHeight()) * 0.38f)).withStyle("Bold"));
    g.setColour(juce::Colour(0xFFFFDF9B));
    g.drawFittedText("DRAG MIDI", getLocalBounds().reduced(4, 2), juce::Justification::centred, 1);
}

void DonKeyAcousticEditor::MidiDragTile::mouseDrag(const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6)
        return;

    dragging = true;
    repaint();

    const auto f = owner.exportPatternToTempMidiFile();
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this);
}

juce::File DonKeyAcousticEditor::exportPatternToTempMidiFile() const
{
    const int idx = processor.getPatternIndex();
    const auto& pats = donkey::midi::getGuitarPatterns();
    juce::String safeName = (idx >= 0 && idx < static_cast<int>(pats.size()))
                                ? juce::File::createLegalFileName(pats[static_cast<size_t>(idx)].name)
                                : "DonKey-Acoustic-Pattern";
    safeName = safeName.replaceCharacter(' ', '_');

    auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("DonKeyAcousticMIDI");
    tempDir.createDirectory();
    auto file = tempDir.getChildFile("DonKey_" + safeName + ".mid");

    const float spread = processor.getAPVTS().getRawParameterValue(donkey::params::strumSpeedMs)->load(std::memory_order_relaxed);
    donkey::midi::exportPatternToMidiFile(idx, processor.getActiveOrLatchedChord(), processor.getEffectiveBpm(), file, spread);
    return file;
}

void DonKeyAcousticEditor::savePatternMidiWithDialog()
{
    const int idx = processor.getPatternIndex();
    const auto& pats = donkey::midi::getGuitarPatterns();
    const juce::String defaultName = (idx >= 0 && idx < static_cast<int>(pats.size()))
        ? ("DonKey_" + juce::File::createLegalFileName(pats[static_cast<size_t>(idx)].name).replaceCharacter(' ', '_') + ".mid")
        : "DonKey_Acoustic_Pattern.mid";

    midiFileChooser = std::make_unique<juce::FileChooser>(
        "Guardar patron MIDI de Don-Key Acoustic",
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile(defaultName),
        "*.mid");

    midiFileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, idx](const juce::FileChooser& fc)
        {
            auto target = fc.getResult();
            if (target != juce::File{})
            {
                if (!target.hasFileExtension(".mid"))
                    target = target.withFileExtension(".mid");
                const float spread = processor.getAPVTS().getRawParameterValue(donkey::params::strumSpeedMs)->load(std::memory_order_relaxed);
                donkey::midi::exportPatternToMidiFile(idx, processor.getActiveOrLatchedChord(), processor.getEffectiveBpm(), target, spread);
                oledDisplay.setTemporaryHint("MIDI SAVED", target.getFileName());
            }
        });
}
