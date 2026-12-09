#include "../Source/PluginProcessor.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

#define REQUIRE(cond)                                                               \
    do {                                                                            \
        if (!(cond)) {                                                              \
            std::cerr << "FAILED: " << #cond << " at line " << __LINE__ << "\n";   \
            return 1;                                                               \
        }                                                                           \
    } while (false)

static bool isBufferFiniteAndNonZero(const juce::AudioBuffer<float>& buf)
{
    double sumSq = 0.0;
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
        const float* ptr = buf.getReadPointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            if (!std::isfinite(ptr[i]))
                return false;
            sumSq += static_cast<double>(ptr[i]) * static_cast<double>(ptr[i]);
        }
    }
    return sumSq > 1e-6;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    DonKeyAcousticProcessor proc;
    const auto& bank = proc.getSampleBank();

    std::cout << "[Test] Loaded Steel samples: " << bank.getSteelSampleCount()
              << ", Nylon samples: " << bank.getNylonSampleCount() << "\n";

    REQUIRE(bank.isLoaded());
    REQUIRE(bank.getSteelSampleCount() == 135);
    REQUIRE(bank.getNylonSampleCount() == 132);

    // Velocity layers & exact note matches
    auto mSoft = bank.findSample(donkey::dsp::GuitarModel::Steel, donkey::dsp::PlayStyle::Auto, 40, 25);
    auto mHard = bank.findSample(donkey::dsp::GuitarModel::Steel, donkey::dsp::PlayStyle::Auto, 40, 120);
    REQUIRE(mSoft.sample != nullptr && mHard.sample != nullptr);
    REQUIRE(mSoft.sample != mHard.sample);
    REQUIRE(mSoft.stringIndex == 0);
    REQUIRE(std::abs(mSoft.pitchRatio - 1.0f) < 1e-5f);

    proc.prepareToPlay(48000.0, 512);

    // Test 1: Render Steel chord (Em)
    {
        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 40, (juce::uint8)100), 0);
        midi.addEvent(juce::MidiMessage::noteOn(1, 47, (juce::uint8)96), 64);
        midi.addEvent(juce::MidiMessage::noteOn(1, 52, (juce::uint8)110), 128);

        for (int blk = 0; blk < 10; ++blk)
        {
            proc.processBlock(buf, midi);
            midi.clear();
            REQUIRE(isBufferFiniteAndNonZero(buf));
        }
        REQUIRE(proc.getEngine().getActiveVoiceCount() >= 3);
    }

    // Test 2: Switch to Nylon Classical & render fingerstyle
    {
        if (auto* p = proc.getAPVTS().getParameter(donkey::params::guitarModel))
            p->setValueNotifyingHost(1.0f);
        if (auto* p = proc.getAPVTS().getParameter(donkey::params::playStyle))
            p->setValueNotifyingHost(0.5f);

        juce::AudioBuffer<float> buf(2, 512);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 64, (juce::uint8)75), 0);

        proc.processBlock(buf, midi);
        REQUIRE(isBufferFiniteAndNonZero(buf));
    }

    // Test 3: State save/restore round-trip
    {
        juce::MemoryBlock state;
        proc.getStateInformation(state);
        REQUIRE(state.getSize() > 0);

        DonKeyAcousticProcessor proc2;
        proc2.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        const auto* m = proc2.getAPVTS().getRawParameterValue(donkey::params::guitarModel);
        REQUIRE(m != nullptr && static_cast<int>(m->load()) == 1);
    }

    // Test 4: Editor construction & headless snapshot render check
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor(proc.createEditor());
        REQUIRE(editor != nullptr);
        REQUIRE(editor->getWidth() == 1140 && editor->getHeight() == 760);

        if (const char* snapPath = std::getenv("DONKEY_UI_SNAPSHOT"))
        {
            auto snap = editor->createComponentSnapshot(editor->getLocalBounds());
            juce::File outFile(snapPath);
            outFile.deleteFile();
            if (auto stream = outFile.createOutputStream())
            {
                juce::PNGImageFormat png;
                png.writeImageToStream(snap, *stream);
                std::cout << "[Test] Wrote UI snapshot to " << snapPath << "\n";
            }
        }
    }

    std::cout << "[Test] All Don-Key Acoustic unit tests PASSED!\n";
    return 0;
}
