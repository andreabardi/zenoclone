#pragma once
#include "PluginProcessor.h"
#include "ui/ZenLookAndFeel.h"

class ZenocloneAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ZenocloneAudioProcessorEditor (ZenocloneAudioProcessor&);
    ~ZenocloneAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void setRearVisible (bool);
private:
    struct Control
    {
        juce::Label label;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> choice;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderLink;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> choiceLink;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> toggleLink;
        juce::Rectangle<int> bounds;
        bool rear = false;
    };
    void addControl (zeno::Param, const juce::String&, juce::Rectangle<int>, bool rear = false);
    void setParameter (zeno::Param, float);
    float value (zeno::Param) const;
    void timerCallback() override;
    void drawPanel (juce::Graphics&);
    void drawRobot (juce::Graphics&);
    void chooseStateFile (bool save);
    ZenocloneAudioProcessor& processorRef;
    zenui::Look look;
    juce::Component canvas;
    std::array<std::unique_ptr<Control>, zeno::parameterCount> controls;
    juce::ComboBox presets, scale;
    juce::TextButton rearButton { "Rear & Trimmers" }, saveButton { "Save" }, loadButton { "Load" };
    juce::TextButton learnWF { "Learn WF" }, learnDL { "Learn DL" };
    zenui::FootSwitch tap { "TAP" }, delay { "DL" }, waterfall { "WF" },
        gain { "HG / F" }, drive { "TD" };
    juce::Label status;
    juce::TooltipWindow tooltips { this, 700 };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String fileError;
    bool rearOpen = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZenocloneAudioProcessorEditor)
};
