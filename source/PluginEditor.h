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
    void showCCClearMenu (zeno::Param, const juce::MouseEvent&);
private:
    struct LearnClickHandler;
    void attachLearn (juce::Component&, zeno::Param);
    std::vector<std::unique_ptr<LearnClickHandler>> handlers;
    juce::Image panel;
    std::array<int, 3> previousCC { -2, -2, -2 };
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
    juce::TextButton learnGlobal { "LEARN" }, learnWF { "Learn WF" }, learnDL { "Learn DL" };
    zenui::FootSwitch tap { "TAP" }, delay { "DL" }, waterfall { "WF" },
        gain { "HG / F" }, drive { "TD" };
    juce::Label status;
    juce::TooltipWindow tooltips { this, 700 };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String fileError;
    bool rearOpen = false;
    std::array<float, 2> previousPeaks { -1, -1 };
    int previousLearnParam = -3;
    // Helper per gestire click su controlli in learn mode (accede a membri private)
    struct LearnClickHandler : public juce::MouseListener
    {
        ZenocloneAudioProcessorEditor& editor;
        zeno::Param paramId;
        LearnClickHandler (ZenocloneAudioProcessorEditor& e, zeno::Param id) : editor (e), paramId (id) {}
        void mouseDown (const juce::MouseEvent& event) override
        {
            if (event.mods.isRightButtonDown())
                editor.showCCClearMenu (paramId, event);
            else if (editor.processorRef.learnTargetParam.load() == -2)
                editor.processorRef.learnTargetParam.store ((int) paramId);
        }
        void mouseUp (const juce::MouseEvent&) override {}
        void mouseDrag (const juce::MouseEvent&) override {}
        void mouseDoubleClick (const juce::MouseEvent&) override {}
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
        void mouseEnter (const juce::MouseEvent&) override {}
        void mouseExit (const juce::MouseEvent&) override {}
        void mouseMove (const juce::MouseEvent&) override {}
    };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZenocloneAudioProcessorEditor)
};
