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
}

void DonKeyAcousticProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    uiMidiCollector.reset(sampleRate);
    engine.prepare(sampleRate, samplesPerBlock);
}

void DonKeyAcousticProcessor::releaseResources()
{
    engine.reset();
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

    engine.process(buffer, midiMessages, ep);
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
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void DonKeyAcousticProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* DonKeyAcousticProcessor::createEditor()
{
    return new DonKeyAcousticEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DonKeyAcousticProcessor();
}
