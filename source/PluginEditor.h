#pragma once

#include "PluginProcessor.h"

//==============================================================================
// Editor provvisorio: tela 1200x720 (dimensione target della GUI definitiva)
// con solo il nome del plugin. La UI vera verrà implementata in un incarico
// successivo.
class ZenocloneAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ZenocloneAudioProcessorEditor (ZenocloneAudioProcessor&);
    ~ZenocloneAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    ZenocloneAudioProcessor& processorRef;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZenocloneAudioProcessorEditor)
};
