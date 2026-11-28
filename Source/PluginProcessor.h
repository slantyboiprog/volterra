#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include "Params.h"
#include "Dsp.h"

class VolterraAudioProcessor : public juce::AudioProcessor
{
public:
    VolterraAudioProcessor();
    ~VolterraAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Volterra"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    std::atomic<float> bend { 0.5f }, modWheel { 0.f }, tapeLevel { 0.f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void readParams(dsp::P& p, int synth);

    std::array<std::array<std::atomic<float>*, NumRoles>, 3> rp {};
    std::atomic<float>* synthP = nullptr;
    std::atomic<float>* tapeAtt = nullptr;
    std::atomic<float>* tapeP[kNumTape] = {};

    dsp::Engine engine;
    dsp::Chorus chorus;
    dsp::Tape tape;
    std::vector<float> scratch;
    int lastSynth = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VolterraAudioProcessor)
};
