#pragma once

#include "Parameters.h"
#include "dsp/AcousticEngine.h"
#include "dsp/GuitarSampleBank.h"
#include "midi/GuitarPatternLibrary.h"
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

    // Rhythm Pattern Player controls (thread-safe UI <-> Audio)
    void setPatternPlaying(bool play);
    bool isPatternPlaying() const noexcept { return reqPatternPlaying.load(std::memory_order_relaxed); }

    void setPatternIndex(int idx);
    int getPatternIndex() const noexcept { return reqPatternIndex.load(std::memory_order_relaxed); }

    void setPatternSyncToHost(bool sync) noexcept { reqSyncToHost.store(sync, std::memory_order_relaxed); }
    bool isPatternSyncToHost() const noexcept { return reqSyncToHost.load(std::memory_order_relaxed); }

    void setPatternInternalBpm(double bpm);
    double getPatternInternalBpm() const noexcept { return reqInternalBpm.load(std::memory_order_relaxed); }
    double getEffectiveBpm() const noexcept { return lastEffectiveBpm.load(std::memory_order_relaxed); }

    void setUiLatchedChord(const std::vector<int>& notes);
    std::vector<int> getActiveOrLatchedChord() const;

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
    std::atomic<float>* pStrumMode     = nullptr;
    std::atomic<float>* pStrumSpeedMs  = nullptr;

    donkey::midi::GuitarPatternPlayer patternPlayer;
    juce::MidiBuffer patternMidiBuffer;
    std::vector<int> patternChordScratch;

    std::atomic<bool> reqPatternPlaying{ false };
    std::atomic<int> reqPatternIndex{ 0 };
    std::atomic<bool> reqSyncToHost{ true };
    std::atomic<double> reqInternalBpm{ 76.0 };
    std::atomic<double> lastEffectiveBpm{ 76.0 };
    std::atomic<uint64_t> uiLatchedMaskLow{ 0 };
    std::atomic<uint64_t> uiLatchedMaskHigh{ 0 };

    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DonKeyAcousticProcessor)
};
