#pragma once
#include "ParameterIDs.h"
#include <juce_audio_processors/juce_audio_processors.h>
namespace zeno
{
juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
}
