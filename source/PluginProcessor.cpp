#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
ZenocloneAudioProcessor::ZenocloneAudioProcessor()
     : AudioProcessor (BusesProperties()
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                       )
{
}

ZenocloneAudioProcessor::~ZenocloneAudioProcessor()
{
}

//==============================================================================
const juce::String ZenocloneAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool ZenocloneAudioProcessor::acceptsMidi() const
{
    return false;
}

bool ZenocloneAudioProcessor::producesMidi() const
{
    return false;
}

bool ZenocloneAudioProcessor::isMidiEffect() const
{
    return false;
}

double ZenocloneAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int ZenocloneAudioProcessor::getNumPrograms()
{
    return 1;
}

int ZenocloneAudioProcessor::getCurrentProgram()
{
    return 0;
}

void ZenocloneAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String ZenocloneAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void ZenocloneAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void ZenocloneAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Punto di preallocazione della catena DSP (LEVEL MATCH -> TUBEDREAMER ->
    // WATERFALL -> DELAY LLAMA -> Output). Ancora da implementare: nessun
    // DSP in questo scaffolding.
    juce::ignoreUnused (sampleRate, samplesPerBlock);
}

void ZenocloneAudioProcessor::releaseResources()
{
}

bool ZenocloneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Il plugin è true-stereo: accetta mono e stereo in ingresso, ma il
    // layout di uscita deve coincidere con quello di ingresso.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void ZenocloneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midiMessages)
{
    // Scaffolding: passthrough senza DSP.
    // Quando verrà implementata la catena, rispettare il vincolo real-time:
    // zero allocazioni qui, preallocazione in prepareToPlay.
    juce::ignoreUnused (midiMessages);

    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());
}

//==============================================================================
bool ZenocloneAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* ZenocloneAudioProcessor::createEditor()
{
    return new ZenocloneAudioProcessorEditor (*this);
}

//==============================================================================
void ZenocloneAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ignoreUnused (destData);
}

void ZenocloneAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::ignoreUnused (data, sizeInBytes);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ZenocloneAudioProcessor();
}
