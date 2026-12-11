#include "ParameterLayout.h"

juce::AudioProcessorValueTreeState::ParameterLayout zeno::makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : specs)
    {
        const juce::ParameterID id { s.id, 1 };
        if (s.kind == Kind::choice)
            layout.add (std::make_unique<juce::AudioParameterChoice>
                (id, s.name, juce::StringArray::fromTokens (s.choices, "|", ""), (int) s.initial));
        else if (s.kind == Kind::boolean || s.kind == Kind::trigger)
            layout.add (std::make_unique<juce::AudioParameterBool> (id, s.name, s.initial != 0));
        else
        {
            juce::NormalisableRange<float> range (s.min, s.max);
            if (s.exponential) range.setSkewForCentre (std::sqrt (s.min * s.max));
            layout.add (std::make_unique<juce::AudioParameterFloat> (id, s.name, range, s.initial));
        }
    }
    return layout;
}
