#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace zenui
{
inline const juce::Colour ink { 0xff121a2c }, cream { 0xfff3eed5 },
    purple { 0xff9a3d8a }, turquoise { 0xff45b8c8 };

class Look final : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour (juce::Slider::textBoxTextColourId, cream);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::thumbColourId, turquoise);
        setColour (juce::Slider::trackColourId, turquoise.darker (0.25f));
        setColour (juce::Slider::backgroundColourId, ink);
        setColour (juce::ComboBox::backgroundColourId, ink);
        setColour (juce::ComboBox::textColourId, cream);
        setColour (juce::ComboBox::outlineColourId, cream.withAlpha (0.35f));
        setColour (juce::PopupMenu::backgroundColourId, ink);
        setColour (juce::PopupMenu::textColourId, cream);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, purple);
        setColour (juce::TextButton::buttonColourId, ink);
        setColour (juce::TextButton::buttonOnColourId, purple);
        setColour (juce::TextButton::textColourOffId, cream);
        setColour (juce::TextButton::textColourOnId, cream);
        setColour (juce::ToggleButton::textColourId, cream);
        setColour (juce::ToggleButton::tickColourId, turquoise);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float position, float start, float end, juce::Slider& slider) override
    {
        const auto cx = (float) x+w*0.5f, cy = (float) y+h*0.5f;
        const auto r = juce::jmin ((float) w, (float) h)*0.36f;
        g.beginTransparencyLayer (slider.isEnabled() ? 1.0f : 0.4f);
        for (int i = 0; i <= 10; ++i)
        {
            const auto a = start+(end-start)*(float) i/10;
            g.setColour (cream.withAlpha (0.6f));
            g.fillEllipse (cx+std::sin (a)*(r+7)-1, cy-std::cos (a)*(r+7)-1, 2, 2);
        }
        juce::Path shape;
        for (int i = 0; i < 160; ++i)
        {
            const auto a = juce::MathConstants<float>::twoPi*(float) i/160;
            const auto radius = r*(0.95f+0.05f*std::cos (a*10));
            const auto px = cx+std::sin (a)*radius, py = cy-std::cos (a)*radius;
            if (i == 0) shape.startNewSubPath (px, py); else shape.lineTo (px, py);
        }
        shape.closeSubPath();
        juce::DropShadow (juce::Colours::black.withAlpha (0.35f), 5, { 2, 3 }).drawForPath (g, shape);
        g.setGradientFill (juce::ColourGradient (cream.brighter (0.16f), cx-r, cy-r,
                                               cream.darker (0.15f), cx+r, cy+r, false));
        g.fillPath (shape);
        g.setColour (ink.withAlpha (0.5f)); g.strokePath (shape, juce::PathStrokeType (0.7f));
        const auto a = start+position*(end-start);
        g.setColour (ink);
        g.drawLine (cx+std::sin (a)*r*0.38f, cy-std::cos (a)*r*0.38f,
                    cx+std::sin (a)*r*0.82f, cy-std::cos (a)*r*0.82f, 3);
        if (slider.hasKeyboardFocus (true))
        {
            g.setColour (cream); g.drawEllipse (cx-r-11, cy-r-11, 2*r+22, 2*r+22, 2);
        }
        g.endTransparencyLayer();
    }
};

class FootSwitch final : public juce::Button, private juce::Timer
{
public:
    explicit FootSwitch (const juce::String& name) : Button (name) { setWantsKeyboardFocus (true); }
    std::function<void()> shortPress, holdStart, holdEnd;
    float lamp = 0;
    juce::Colour lampColour = turquoise;
    void setLamp (float brightness, juce::Colour colour = turquoise)
    {
        if (lamp == brightness && lampColour == colour) return;
        lamp = brightness; lampColour = colour;
        repaint (getWidth()/2-9, 2, 18, 18);
    }
    void paintButton (juce::Graphics& g, bool hover, bool down) override
    {
        const auto cx = getWidth()*0.5f;
        g.setColour (ink.darker()); g.fillEllipse (cx-8, 3, 16, 16);
        g.setColour (lampColour.interpolatedWith (ink, 1-juce::jlimit (0.12f, 1.0f, lamp)));
        g.fillEllipse (cx-5, 6, 10, 10);
        g.setColour (cream); g.setFont (juce::FontOptions (13).withStyle ("Bold"));
        const auto caption = getButtonText() + (isToggleable() ? (getToggleState() ? "  ON" : "  OFF") : "");
        g.drawText (caption, 0, 24, getWidth(), 20, juce::Justification::centred);
        const auto y = down ? 53.0f : 50.0f;
        g.setGradientFill (juce::ColourGradient (juce::Colours::white, cx-20, y,
                                               juce::Colour (0xff777d86), cx+20, y+43, false));
        g.fillEllipse (cx-24, y, 48, 48);
        g.setColour (ink); g.drawEllipse (cx-24, y, 48, 48, 2);
        g.setColour (cream); g.drawEllipse (cx-19, y+5, 38, 38, 1);
        g.setColour (hover ? juce::Colours::white : juce::Colour (0xffc7c9c7));
        g.fillEllipse (cx-15, y+9, 30, 30);
        if (hasKeyboardFocus (false))
        {
            g.setColour (turquoise); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (2), 5, 2);
        }
    }
private:
    void clicked() override { if (! held && shortPress) shortPress(); }
    void buttonStateChanged() override
    {
        if (isDown() && ! wasDown)
        {
            held = false;
            if (holdStart) startTimer (500);
        }
        if (! isDown() && wasDown)
        {
            stopTimer();
            if (held && holdEnd) holdEnd();
        }
        wasDown = isDown();
    }
    void timerCallback() override
    {
        stopTimer();
        if (isDown()) { held = true; if (holdStart) holdStart(); }
    }
    bool wasDown = false, held = false;
};
}
