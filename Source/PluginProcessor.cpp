#include "PluginProcessor.h"
#include "PluginEditor.h"

DonKeyAcousticProcessor::DonKeyAcousticProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      sampleBank(sharedBank->bank),
      apvts(*this, nullptr, "PARAMETERS", donkey::params::createLayout()),
      engine(sampleBank)
{
    pGuitarModel   = apvts.getRawParameterValue(donkey::params::guitarModel);
    pPlayStyle     = apvts.getRawParameterValue(donkey::params::playStyle);
    pStringChoke   = apvts.getRawParameterValue(donkey::params::stringChoke);
    pPluckAttack   = apvts.getRawParameterValue(donkey::params::pluckAttack);
    pSustainMs     = apvts.getRawParameterValue(donkey::params::sustainMs);
    pBodyResonance = apvts.getRawParameterValue(donkey::params::bodyResonance);
    pToneBright    = apvts.getRawParameterValue(donkey::params::toneBright);
    pChorusMix     = apvts.getRawParameterValue(donkey::params::chorusMix);
    pReverbMix     = apvts.getRawParameterValue(donkey::params::reverbMix);
    pStereoWidth   = apvts.getRawParameterValue(donkey::params::stereoWidth);
    pMasterGainDb  = apvts.getRawParameterValue(donkey::params::masterGainDb);
    pStrumMode     = apvts.getRawParameterValue(donkey::params::strumMode);
    pStrumSpeedMs  = apvts.getRawParameterValue(donkey::params::strumSpeedMs);

    patternChordScratch.reserve(16);
    setUiLatchedChord({ 40, 47, 52, 55, 59, 64 }); // Default Em voicing
}

void DonKeyAcousticProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    uiMidiCollector.reset(sampleRate);
    engine.prepare(sampleRate, samplesPerBlock);
    patternPlayer.prepare(sampleRate);
    patternMidiBuffer.ensureSize(512);
}

void DonKeyAcousticProcessor::releaseResources()
{
    engine.reset();
    patternPlayer.reset();
}

bool DonKeyAcousticProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

void DonKeyAcousticProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    uiMidiCollector.removeNextBlockOfMessages(midiMessages, buffer.getNumSamples());

    donkey::dsp::EngineParameters ep;
    ep.model         = (static_cast<int>(pGuitarModel->load(std::memory_order_relaxed)) == 1)
                           ? donkey::dsp::GuitarModel::Nylon
                           : donkey::dsp::GuitarModel::Steel;
    const int styleIdx = static_cast<int>(pPlayStyle->load(std::memory_order_relaxed));
    ep.style         = (styleIdx == 1) ? donkey::dsp::PlayStyle::Finger
                     : (styleIdx == 2) ? donkey::dsp::PlayStyle::Pick
                                       : donkey::dsp::PlayStyle::Auto;
    ep.stringChoke   = pStringChoke->load(std::memory_order_relaxed) >= 0.5f;
    ep.pluckAttackMs = pPluckAttack->load(std::memory_order_relaxed);
    ep.sustainMs     = pSustainMs->load(std::memory_order_relaxed);
    ep.bodyResonance = pBodyResonance->load(std::memory_order_relaxed) * 0.01f;
    ep.tone          = pToneBright->load(std::memory_order_relaxed) * 0.01f;
    ep.chorusMix     = pChorusMix->load(std::memory_order_relaxed) * 0.01f;
    ep.reverbMix     = pReverbMix->load(std::memory_order_relaxed) * 0.01f;
    ep.stereoWidth   = pStereoWidth->load(std::memory_order_relaxed) * 0.01f;
    ep.masterGainDb  = pMasterGainDb->load(std::memory_order_relaxed);
    ep.strumMode     = pStrumMode->load(std::memory_order_relaxed) >= 0.5f;
    ep.strumSpeedMs  = pStrumSpeedMs->load(std::memory_order_relaxed);

    // Sync pattern player settings from UI atomics
    const int desiredPat = reqPatternIndex.load(std::memory_order_relaxed);
    if (desiredPat != patternPlayer.getPatternIndex())
        patternPlayer.setPatternIndex(desiredPat);

    const bool desiredPlay = reqPatternPlaying.load(std::memory_order_relaxed);
    if (desiredPlay != patternPlayer.isPlaying())
    {
        patternPlayer.setPlaying(desiredPlay);
        if (desiredPlay)
            engine.clearChordInteractionFlag();
    }

    patternPlayer.setSyncToHost(reqSyncToHost.load(std::memory_order_relaxed));
    patternPlayer.setInternalBpm(reqInternalBpm.load(std::memory_order_relaxed));

    double hostBpm = 0.0;
    bool hostPlaying = false;
    double hostPpq = -1.0;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) hostBpm = *b;
            hostPlaying = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) hostPpq = *p;
        }
    }

    patternMidiBuffer.clear();
    const bool needPatternTick = patternPlayer.isPlaying();
    if (needPatternTick)
    {
        patternChordScratch.clear();
        const auto& held = engine.getHeldChordNotes();
        if (!held.empty())
        {
            patternChordScratch.assign(held.begin(), held.end());
        }
        else if (!engine.hadChordInteractionSinceReset())
        {
            // No MIDI chord played since Play pressed -> use UI latched chord (default Em or clicked pad)
            const uint64_t lo = uiLatchedMaskLow.load(std::memory_order_relaxed);
            const uint64_t hi = uiLatchedMaskHigh.load(std::memory_order_relaxed);
            for (int n = 0; n < 64; ++n)
                if ((lo >> n) & 1ULL) patternChordScratch.push_back(n);
            for (int n = 0; n < 64; ++n)
                if ((hi >> n) & 1ULL) patternChordScratch.push_back(64 + n);
        }

        patternPlayer.processBlock(patternMidiBuffer,
                                   buffer.getNumSamples(),
                                   hostBpm,
                                   hostPlaying,
                                   hostPpq,
                                   patternChordScratch,
                                   ep.strumSpeedMs);
        lastEffectiveBpm.store(patternPlayer.getLastEffectiveBpm(), std::memory_order_relaxed);
    }
    else
    {
        // Call once when stopped so any active pattern notes flush cleanly
        patternPlayer.processBlock(patternMidiBuffer, buffer.getNumSamples(), hostBpm, hostPlaying, hostPpq, patternChordScratch, ep.strumSpeedMs);
        const double fallbackBpm = (reqSyncToHost.load(std::memory_order_relaxed) && hostBpm > 20.0)
                                 ? hostBpm
                                 : reqInternalBpm.load(std::memory_order_relaxed);
        lastEffectiveBpm.store(fallbackBpm, std::memory_order_relaxed);
    }

    engine.process(buffer, midiMessages, ep, patternMidiBuffer.isEmpty() ? nullptr : &patternMidiBuffer);
}

void DonKeyAcousticProcessor::setPatternPlaying(bool play)
{
    reqPatternPlaying.store(play, std::memory_order_relaxed);
}

void DonKeyAcousticProcessor::setPatternIndex(int idx)
{
    const auto& pats = donkey::midi::getGuitarPatterns();
    const int clamped = juce::jlimit(0, juce::jmax(0, static_cast<int>(pats.size()) - 1), idx);
    reqPatternIndex.store(clamped, std::memory_order_relaxed);
    if (!pats.empty())
        reqInternalBpm.store(static_cast<double>(pats[static_cast<size_t>(clamped)].defaultBpm), std::memory_order_relaxed);
}

void DonKeyAcousticProcessor::setPatternInternalBpm(double bpm)
{
    reqInternalBpm.store(juce::jlimit(40.0, 220.0, bpm), std::memory_order_relaxed);
}

void DonKeyAcousticProcessor::setUiLatchedChord(const std::vector<int>& notes)
{
    uint64_t lo = 0, hi = 0;
    for (int n : notes)
    {
        if (n >= 0 && n < 64) lo |= (uint64_t{ 1 } << n);
        else if (n >= 64 && n < 128) hi |= (uint64_t{ 1 } << (n - 64));
    }
    uiLatchedMaskLow.store(lo, std::memory_order_relaxed);
    uiLatchedMaskHigh.store(hi, std::memory_order_relaxed);
    engine.clearChordInteractionFlag();
}

std::vector<int> DonKeyAcousticProcessor::getActiveOrLatchedChord() const
{
    uint64_t lo = 0, hi = 0;
    engine.getHeldChordMask(lo, hi);
    if (lo == 0 && hi == 0)
    {
        lo = uiLatchedMaskLow.load(std::memory_order_relaxed);
        hi = uiLatchedMaskHigh.load(std::memory_order_relaxed);
    }
    std::vector<int> out;
    for (int n = 0; n < 64; ++n)
        if ((lo >> n) & 1ULL) out.push_back(n);
    for (int n = 0; n < 64; ++n)
        if ((hi >> n) & 1ULL) out.push_back(64 + n);
    return out;
}

void DonKeyAcousticProcessor::postNoteOnFromUI(int midiNote, int velocity, int midiChannel)
{
    auto msg = juce::MidiMessage::noteOn(juce::jlimit(1, 16, midiChannel),
                                         juce::jlimit(0, 127, midiNote),
                                         static_cast<juce::uint8>(juce::jlimit(1, 127, velocity)));
    msg.setTimeStamp(juce::Time::getMillisecondCounterHiRes() * 0.001);
    uiMidiCollector.addMessageToQueue(msg);
}

void DonKeyAcousticProcessor::postNoteOffFromUI(int midiNote, int midiChannel)
{
    auto msg = juce::MidiMessage::noteOff(juce::jlimit(1, 16, midiChannel),
                                          juce::jlimit(0, 127, midiNote));
    msg.setTimeStamp(juce::Time::getMillisecondCounterHiRes() * 0.001);
    uiMidiCollector.addMessageToQueue(msg);
}

void DonKeyAcousticProcessor::setCurrentProgram(int index)
{
    currentProgram = juce::jlimit(0, getNumPrograms() - 1, index);
    auto setParam = [this](const char* id, float rawValue)
    {
        if (auto* p = apvts.getParameter(id))
            p->setValueNotifyingHost(p->convertTo0to1(rawValue));
    };

    switch (currentProgram)
    {
        case 0: // Natural Dreadnought
            setParam(donkey::params::guitarModel, 0.0f);
            setParam(donkey::params::playStyle, 0.0f);
            setParam(donkey::params::pluckAttack, 1.5f);
            setParam(donkey::params::sustainMs, 1450.0f);
            setParam(donkey::params::bodyResonance, 35.0f);
            setParam(donkey::params::toneBright, 8.0f);
            setParam(donkey::params::chorusMix, 10.0f);
            setParam(donkey::params::reverbMix, 22.0f);
            break;
        case 1: // Intimate Nylon Fingerstyle
            setParam(donkey::params::guitarModel, 1.0f);
            setParam(donkey::params::playStyle, 1.0f);
            setParam(donkey::params::pluckAttack, 2.5f);
            setParam(donkey::params::sustainMs, 1850.0f);
            setParam(donkey::params::bodyResonance, 45.0f);
            setParam(donkey::params::toneBright, -8.0f);
            setParam(donkey::params::chorusMix, 6.0f);
            setParam(donkey::params::reverbMix, 30.0f);
            break;
        case 2: // Studio Strummer (Bright Pick)
            setParam(donkey::params::guitarModel, 0.0f);
            setParam(donkey::params::playStyle, 2.0f);
            setParam(donkey::params::pluckAttack, 0.4f);
            setParam(donkey::params::sustainMs, 1150.0f);
            setParam(donkey::params::bodyResonance, 24.0f);
            setParam(donkey::params::toneBright, 28.0f);
            setParam(donkey::params::chorusMix, 18.0f);
            setParam(donkey::params::reverbMix, 24.0f);
            break;
        case 3: // Concert Hall Classical
            setParam(donkey::params::guitarModel, 1.0f);
            setParam(donkey::params::playStyle, 0.0f);
            setParam(donkey::params::pluckAttack, 3.0f);
            setParam(donkey::params::sustainMs, 2400.0f);
            setParam(donkey::params::bodyResonance, 52.0f);
            setParam(donkey::params::toneBright, 5.0f);
            setParam(donkey::params::chorusMix, 15.0f);
            setParam(donkey::params::reverbMix, 44.0f);
            break;
        default: break;
    }
}

const juce::String DonKeyAcousticProcessor::getProgramName(int index)
{
    switch (index)
    {
        case 0: return "Natural Dreadnought";
        case 1: return "Intimate Nylon Finger";
        case 2: return "Studio Strummer";
        case 3: return "Concert Hall Classical";
        default: return "Default";
    }
}

void DonKeyAcousticProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("patternIndex", reqPatternIndex.load(std::memory_order_relaxed), nullptr);
    state.setProperty("syncToHost", reqSyncToHost.load(std::memory_order_relaxed), nullptr);
    state.setProperty("internalBpm", reqInternalBpm.load(std::memory_order_relaxed), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void DonKeyAcousticProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xml);
        if (tree.hasProperty("patternIndex"))
            setPatternIndex(static_cast<int>(tree.getProperty("patternIndex")));
        if (tree.hasProperty("syncToHost"))
            setPatternSyncToHost(static_cast<bool>(tree.getProperty("syncToHost")));
        if (tree.hasProperty("internalBpm"))
            setPatternInternalBpm(static_cast<double>(tree.getProperty("internalBpm")));
        apvts.replaceState(tree);
    }
}

juce::AudioProcessorEditor* DonKeyAcousticProcessor::createEditor()
{
    return new DonKeyAcousticEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DonKeyAcousticProcessor();
}
