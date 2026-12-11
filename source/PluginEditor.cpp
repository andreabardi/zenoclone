#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
ZenocloneAudioProcessorEditor::ZenocloneAudioProcessorEditor (ZenocloneAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    // Dimensione target della GUI definita dalla specifica.
    setSize (1200, 720);
}

ZenocloneAudioProcessorEditor::~ZenocloneAudioProcessorEditor()
{
}

//==============================================================================
void ZenocloneAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Blu notte della palette del progetto.
    g.fillAll (juce::Colour::fromRGB (0x12, 0x1A, 0x2C));

    g.setColour (juce::Colours::white);
    g.setFont (24.0f);
    g.drawFittedText ("ABSoft Zenoclone", getLocalBounds().reduced (40),
                      juce::Justification::centred, 1);
}

void ZenocloneAudioProcessorEditor::resized()
{
    // Layout dei sotto-componenti: da implementare con la UI definitiva.
}
