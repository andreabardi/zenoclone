#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "parameters/ParameterLayout.h"
#include "dsp/Engine.h"

//==============================================================================
class ZenocloneAudioProcessor final : public juce::AudioProcessor
{
public:
    //==============================================================================
    ZenocloneAudioProcessor();
    ~ZenocloneAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;
    void applyFactoryPreset (size_t index);
    bool loadState (const void* data, int sizeInBytes);
    void requestTap() noexcept { tapRequests.fetch_add (1, std::memory_order_relaxed); }

    // MIDI Learn Globale: -1 = inattivo, altrimenti indice parametro (0..parameterCount-1)
    std::atomic<int> learnTargetParam { -1 };
    // Mapping CC -> parametro per tutti i 56 parametri
    std::array<std::atomic<int>, zeno::parameterCount> midiCCMap {};

    // MIDI Learn legacy (solo EXP WF/DL) - mantenuto per compatibilità
    std::atomic<int> learnTarget { -1 }, learnedCC { -1 };
    std::array<std::atomic<int>, 2> expressionCC { -1, -1 };
    std::array<std::atomic<float>, 2> midiExpression { -1, -1 };

    std::atomic<float> inputPeak { 0 }, outputPeak { 0 }, wfPhase { 0 }, tapPhase { 0 };
    std::atomic<bool> stateRejected { false };

private:
    void process (juce::AudioBuffer<float>&, juce::MidiBuffer&, bool bypassed) noexcept;
    zeno::Values readParameters() const noexcept;
    std::array<std::atomic<float>*, zeno::parameterCount> raw {};
    zeno::Engine engine;
    std::atomic<unsigned> tapRequests { 0 }, restoreRevision { 0 };
    unsigned seenRestore = 0;
    std::atomic<float> savedBeat { 500 };
    std::atomic<int> savedTapped { 0 };
    std::atomic<float> restoreBeat { 500 };
    std::atomic<int> restoreTapped { 0 };
    std::array<std::array<float, 128>, 2> bypassDelay {};
    size_t bypassPosition = 0;
    float bypassMix = 0;
    double rate = 48000, elapsed = 0;
    bool prepared = false;
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZenocloneAudioProcessor)
};
