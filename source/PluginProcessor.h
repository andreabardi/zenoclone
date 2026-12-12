#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "parameters/ParameterLayout.h"
#include "dsp/Engine.h"

//==============================================================================
class ZenocloneAudioProcessor final : public juce::AudioProcessor, private juce::Timer,
                                     private juce::AudioProcessorParameter::Listener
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
    int mapping (size_t i) const noexcept { return midiCCMap[i].load(); }
    void setMapping (size_t i, int cc) noexcept;
    float parameterValue (size_t i) const noexcept;
    void dispatchMidiNotifications();

    // MIDI Learn legacy (solo EXP WF/DL) - mantenuto per compatibilità
    std::atomic<int> learnTarget { -1 }, learnedCC { -1 };
    std::array<std::atomic<int>, 2> expressionCC { -1, -1 };
    std::array<std::atomic<float>, 2> midiExpression { -1, -1 };

    std::atomic<float> inputPeak { 0 }, outputPeak { 0 }, wfPhase { 0 }, tapPhase { 0 };
    std::atomic<bool> stateRejected { false };

private:
    void timerCallback() override { dispatchMidiNotifications(); }
    void parameterValueChanged (int, float) override;
    void parameterGestureChanged (int, bool) override {}
    void rebuildMappings() noexcept;
    std::array<std::atomic<int>, zeno::parameterCount> midiCCMap {};
    std::atomic<unsigned> mappingRevision { 0 };
    unsigned seenMapping = 0;
    std::array<uint64_t, 128> destinations {};
    std::array<juce::RangedAudioParameter*, zeno::parameterCount> params {};
    std::array<std::array<float, 128>, zeno::parameterCount> ccValues {};
    // Parte alta: revisione host/preset. Parte bassa: sequenza + CC (zero = nessun evento).
    std::array<std::atomic<uint64_t>, zeno::parameterCount> pending {};
    struct Notification { size_t index; uint64_t token; };
    std::array<Notification, 2048> events {};
    juce::AbstractFifo notifications { (int) events.size() };
    uint32_t sequence = 0;
    std::atomic<uint64_t> overflow { 0 };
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
