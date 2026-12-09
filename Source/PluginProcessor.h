#pragma once

#include "Parameters.h"
#include "dsp/AcousticEngine.h"
#include "dsp/GuitarSampleBank.h"
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_processors/juce_audio_processors.h>

class DonKeyAcousticProcessor : public juce::AudioProcessor
{
public:
    DonKeyAcousticProcessor();
    ~DonKeyAcousticProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

#ifdef JucePlugin_Name
    const juce::String getName() const override { return JucePlugin_Name; }
#else
    const juce::String getName() const override { return "Don Key Acoustic"; }
#endif
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.5; }

    int getNumPrograms() override { return 4; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const donkey::dsp::AcousticEngine& getEngine() const noexcept { return engine; }
    const donkey::dsp::GuitarSampleBank& getSampleBank() const noexcept { return *sampleBank; }

    // UI -> Audio thread MIDI injection (strings, chords, audition keys)
    void postNoteOnFromUI(int midiNote, int velocity, int midiChannel = 1);
    void postNoteOffFromUI(int midiNote, int midiChannel = 1);

private:
    struct SharedSampleBank
    {
        SharedSampleBank() : bank(std::make_shared<donkey::dsp::GuitarSampleBank>()) {}
        std::shared_ptr<const donkey::dsp::GuitarSampleBank> bank;
    };

    juce::SharedResourcePointer<SharedSampleBank> sharedBank;
    std::shared_ptr<const donkey::dsp::GuitarSampleBank> sampleBank;

    juce::AudioProcessorValueTreeState apvts;
    donkey::dsp::AcousticEngine engine;
    juce::MidiMessageCollector uiMidiCollector;

    std::atomic<float>* pGuitarModel   = nullptr;
    std::atomic<float>* pPlayStyle     = nullptr;
    std::atomic<float>* pStringChoke   = nullptr;
    std::atomic<float>* pPluckAttack   = nullptr;
    std::atomic<float>* pSustainMs     = nullptr;
    std::atomic<float>* pBodyResonance = nullptr;
    std::atomic<float>* pToneBright    = nullptr;
    std::atomic<float>* pChorusMix     = nullptr;
    std::atomic<float>* pReverbMix     = nullptr;
    std::atomic<float>* pStereoWidth   = nullptr;
    std::atomic<float>* pMasterGainDb  = nullptr;

    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DonKeyAcousticProcessor)
};
