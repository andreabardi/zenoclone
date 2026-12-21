#include "PluginEditor.h"
#include "parameters/FactoryPresets.h"

using namespace zenui;
using namespace zeno;
namespace
{
void text (juce::Graphics& g, juce::String s, juce::Rectangle<float> r, float size,
           juce::Colour colour, int align = juce::Justification::centred)
{
    g.setColour (colour); g.setFont (juce::FontOptions (size).withStyle ("Bold"));
    g.drawText (s, r, align);
}
}

ZenocloneAudioProcessorEditor::ZenocloneAudioProcessorEditor (ZenocloneAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);
    canvas.setInterceptsMouseClicks (false, true);
    for (auto* component : std::initializer_list<juce::Component*> {
             &presets, &scale, &rearButton, &saveButton, &loadButton, &learnGlobal, &learnWF, &learnDL,
             &tap, &delay, &waterfall, &gain, &drive, &status })
        canvas.addAndMakeVisible (component);
    for (size_t i = 0; i < presetNames.size(); ++i) presets.addItem (presetNames[i], (int) i+1);
    presets.setTextWhenNothingSelected ("Factory presets");
    presets.setTooltip ("Preset di progetto, non preset originali JAM. Il richiamo sostituisce tutti i parametri.");
    presets.onChange = [this] {
        processorRef.applyFactoryPreset ((size_t) (presets.getSelectedId()-1));
        fileError.clear();
    };
    scale.addItem ("75%", 75); scale.addItem ("100%", 100); scale.addItem ("125%", 125); scale.addItem ("150%", 150);
    scale.setSelectedId (100, juce::dontSendNotification);
    scale.setName ("UI Scale");
    scale.onChange = [this] {
        const auto factor = scale.getSelectedId()/100.0;
        setSize (juce::roundToInt (1200*factor), juce::roundToInt (720*factor));
    };
    rearButton.setClickingTogglesState (true);
    rearButton.onClick = [this] { setRearVisible (rearButton.getToggleState()); };
    saveButton.onClick = [this] { chooseStateFile (true); };
    loadButton.onClick = [this] { chooseStateFile (false); };
    learnGlobal.onClick = [this] {
        const auto current = processorRef.learnTargetParam.load();
        processorRef.learnTargetParam.store (current >= 0 ? -1 : -2); // -2 = waiting for param selection
    };
    learnGlobal.setTooltip ("MIDI Learn Globale: clicca, poi muovi un controllo, poi invia CC dal controller");
    learnWF.onClick = [this] { processorRef.learnTarget.store (processorRef.learnTarget.load() == 0 ? -1 : 0); };
    learnDL.onClick = [this] { processorRef.learnTarget.store (processorRef.learnTarget.load() == 1 ? -1 : 1); };
    tap.shortPress = [this] { processorRef.requestTap(); };
    tap.holdStart = [this] { setParameter (dl_tap_hold_fb, 1); };
    tap.holdEnd = [this] { setParameter (dl_tap_hold_fb, 0); };
    tap.setTooltip ("Tre tap impostano il tempo. Tenere premuto aumenta il feedback; rilasciare per tornare al valore normale.");
    delay.shortPress = [this] { setParameter (dl_active, 1-value (dl_active)); };
    waterfall.shortPress = [this] { setParameter (wf_active, 1-value (wf_active)); };
    drive.shortPress = [this] { setParameter (td_active, 1-value (td_active)); };
    gain.shortPress = [this] { setParameter (td_high_gain, 1-value (td_high_gain)); };
    gain.holdStart = [this] { setParameter (td_fmod_active, 1-value (td_fmod_active)); };
    gain.setTooltip ("Clic: High Gain. Premere per 500 ms: Filter Mod. Viola = Filter Mod attivo.");
    delay.setToggleable (true); waterfall.setToggleable (true); drive.setToggleable (true);
    delay.setTooltip ("Bypass Delay Llama. Trails e Kill Dry sono nel pannello Rear & Trimmers.");
    waterfall.setTooltip ("Attiva o esclude Waterfall.");
    drive.setTooltip ("Attiva o esclude TubeDreamer.");
    // MIDI Learn sui footswitch toggle
    attachLearn (delay, zeno::dl_active);
    attachLearn (waterfall, zeno::wf_active);
    attachLearn (drive, zeno::td_active);
    attachLearn (gain, zeno::td_high_gain);
    attachLearn (gain, zeno::td_fmod_active);
    attachLearn (tap, zeno::dl_tap_hold_fb);
    status.setFont (juce::FontOptions (12));
    status.setColour (juce::Label::textColourId, cream);
    status.setJustificationType (juce::Justification::centred);

    // Pannello principale: stesse famiglie di controlli e ordine dell'outboard.
    addControl (dl_sub_l, "SUB L", { 52, 126, 91, 48 });
    addControl (dl_sub_r, "SUB R", { 151, 126, 91, 48 });
    addControl (dl_mod_type, "MOD", { 276, 126, 88, 48 });
    addControl (dl_mod_routing, "TO", { 372, 126, 88, 48 });
    addControl (dl_filter, "FILTER", { 50, 191, 110, 108 });
    addControl (dl_mod_depth, "DEPTH", { 257, 191, 96, 108 });
    addControl (dl_mod_speed, "SPEED", { 365, 191, 96, 108 });
    addControl (dl_time_l, "TIME", { 65, 328, 101, 105 });
    addControl (dl_repeats_l, "REPEATS", { 208, 328, 101, 105 });
    addControl (dl_level_l, "LEVEL", { 351, 328, 101, 105 });
    addControl (dl_time_r, "TIME", { 65, 459, 101, 105 });
    addControl (dl_repeats_r, "REPEATS", { 208, 459, 101, 105 });
    addControl (dl_level_r, "LEVEL", { 351, 459, 101, 105 });
    addControl (wf_wave, "WAVE", { 508, 126, 94, 48 });
    addControl (wf_mode, "MODE", { 610, 126, 94, 48 });
    addControl (wf_stereo_mode, "STEREO", { 712, 126, 94, 48 });
    addControl (wf_depth, "DEPTH", { 522, 216, 112, 121 });
    addControl (wf_speed, "SPEED", { 683, 216, 112, 121 });
    addControl (wf_filter, "FILTER", { 522, 366, 112, 121 });
    addControl (wf_mix, "MIX", { 683, 366, 112, 121 });
    addControl (td_level, "LEVEL", { 855, 204, 112, 112 });
    addControl (td_gain, "GAIN", { 1010, 204, 112, 112 });
    addControl (td_filter, "FILTER", { 855, 331, 112, 112 });
    addControl (td_mix, "MIX", { 1010, 331, 112, 112 });
    addControl (td_fmod_depth, "DEPTH", { 855, 458, 112, 106 });
    addControl (td_fmod_speed, "SPEED", { 1010, 458, 112, 106 });

    const std::array<Param, 26> rearParams { global_in_pad, global_in_mode, global_out_trim,
        global_oversampling, td_voicing, td_fmod_res, td_trim_hg_l, td_trim_hg_r, wf_out_level,
        exp_wf_enable, exp_wf_assign, exp_wf_value, exp_dl_enable, exp_dl_mode, exp_dl_value,
        dl_sync_host, dl_left_routing, dl_trails, dl_kill_dry, dl_trim_rep_l, dl_trim_rep_r,
        dl_trim_trails_l, dl_trim_trails_r, td_high_gain, td_fmod_active, dl_tap_hold_fb };
    for (size_t i = 0; i < rearParams.size(); ++i)
        addControl (rearParams[i], specs[rearParams[i]].name,
                    { 65+(int) (i/7)*278, 161+(int) (i%7)*52, 254, 48 }, true);

    setResizable (false, false);
    setSize (1200, 720);
    setRearVisible (false);
    timerCallback();
    startTimerHz (30);
}

ZenocloneAudioProcessorEditor::~ZenocloneAudioProcessorEditor()
{
    stopTimer();
    if (value (dl_tap_hold_fb) > 0) setParameter (dl_tap_hold_fb, 0);
    chooser.reset();
    setLookAndFeel (nullptr);
}

void ZenocloneAudioProcessorEditor::addControl (Param id, const juce::String& title,
                                               juce::Rectangle<int> bounds, bool rear)
{
    auto c = std::make_unique<Control>();
    c->rear = rear; c->bounds = bounds;
    c->label.setText (title, juce::dontSendNotification);
    c->label.setFont (juce::FontOptions (rear ? 12.0f : 11.5f).withStyle ("Bold"));
    c->label.setJustificationType (rear ? juce::Justification::centredLeft : juce::Justification::centred);
    c->label.setColour (juce::Label::textColourId,
                       rear || id == dl_sub_l || id == dl_sub_r || id == dl_filter
                                || (id >= wf_wave && id <= wf_mix) ? cream : ink);
    canvas.addChildComponent (c->label);
    const auto& spec = specs[id];
    if (spec.kind == Kind::choice)
    {
        c->choice = std::make_unique<juce::ComboBox>();
        c->choice->addItemList (juce::StringArray::fromTokens (spec.choices, "|", ""), 1);
        c->choice->setName (spec.name); c->choice->setTooltip (spec.name);
        canvas.addChildComponent (*c->choice);
        c->choiceLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
            (processorRef.parameters, spec.id, *c->choice);
        attachLearn (*c->choice, id);
    }
    else if (spec.kind == Kind::boolean || spec.kind == Kind::trigger)
    {
        c->toggle = std::make_unique<juce::ToggleButton>();
        c->toggle->setName (spec.name); c->toggle->setTooltip (spec.name);
        canvas.addChildComponent (*c->toggle);
        c->toggleLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>
            (processorRef.parameters, spec.id, *c->toggle);
        attachLearn (*c->toggle, id);
    }
    else
    {
        c->slider = std::make_unique<juce::Slider>();
        auto& slider = *c->slider;
        slider.setSliderStyle (rear ? juce::Slider::LinearHorizontal : juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (rear ? juce::Slider::TextBoxRight : juce::Slider::TextBoxBelow, false, rear ? 65 : 90, 20);
        slider.setName (spec.name); slider.setTooltip (juce::String (spec.name)+" / doppio clic: default / click: learn");
        slider.setDoubleClickReturnValue (true, spec.initial);
        slider.setNumDecimalPlacesToDisplay (spec.max > 1000 ? 0 : (spec.exponential || spec.max < 20 ? 2 : 1));
        if (id == dl_time_l || id == dl_time_r) slider.setTextValueSuffix (" ms");
        else if (id == wf_filter || id == dl_filter || id == wf_speed || id == td_fmod_speed)
            slider.setTextValueSuffix (" Hz");
        else if (id == global_out_trim || id == td_trim_hg_l || id == td_trim_hg_r || id == wf_out_level)
            slider.setTextValueSuffix (" dB");
        else if (spec.max == 100 || spec.max == 115) slider.setTextValueSuffix (" %");
        slider.setWantsKeyboardFocus (true);
        if (! rear) slider.setColour (juce::Slider::textBoxTextColourId,
                                     id >= wf_depth && id <= wf_mix ? cream : ink);
        canvas.addChildComponent (slider);
        c->sliderLink = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (processorRef.parameters, spec.id, slider);
        // APVTS installa un formatter generico: qui si evitano 7 decimali e testo troncato.
        const auto decimals = spec.max > 1000 ? 0 : (spec.exponential || spec.max < 20 ? 2 : 1);
        slider.textFromValueFunction = [decimals] (double v) { return juce::String (v, decimals); };
        slider.valueFromTextFunction = [] (const juce::String& s) { return s.getDoubleValue(); };
        slider.updateText();
        if (id == dl_filter) slider.setColour (juce::Slider::textBoxTextColourId, cream);
        if (id == exp_wf_value || id == exp_dl_value)
        {
            const size_t index = id == exp_wf_value ? 0 : 1;
            slider.onDragStart = [this, index] { processorRef.midiExpression[index].store (-1); };
        }
        attachLearn (slider, id);
    }
    attachLearn (c->label, id);
    controls[id] = std::move (c);
}

void ZenocloneAudioProcessorEditor::setParameter (Param id, float v)
{
    auto* p = processorRef.parameters.getParameter (specs[id].id);
    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture();
}
float ZenocloneAudioProcessorEditor::value (Param id) const
{
    return processorRef.parameterValue (id);
}
void ZenocloneAudioProcessorEditor::setRearVisible (bool show)
{
    if (rearOpen != show) panel = {};
    rearOpen = show;
    rearButton.setToggleState (show, juce::dontSendNotification);
    for (auto& c : controls)
        if (c)
        {
            c->label.setVisible (c->rear == show);
            if (c->slider) c->slider->setVisible (c->rear == show);
            if (c->choice) c->choice->setVisible (c->rear == show);
            if (c->toggle) c->toggle->setVisible (c->rear == show);
        }
    learnWF.setVisible (show); learnDL.setVisible (show);
    learnGlobal.setVisible (!show); // LEARN globale solo nel pannello principale
    repaint();
}
void ZenocloneAudioProcessorEditor::resized()
{
    canvas.setBounds (0, 0, 1200, 720);
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth()/1200));
    // One row in canvas coordinates: 8-unit gaps within groups, 12-16 between groups.
    // Keep x=592..762 clear for the painted IN/OUT meters.
    presets.setBounds (232, 18, 224, 28);
    loadButton.setBounds (464, 18, 52, 28); saveButton.setBounds (524, 18, 52, 28);
    learnGlobal.setBounds (778, 18, 152, 28);
    scale.setBounds (942, 18, 68, 28); rearButton.setBounds (1022, 18, 140, 28);
    learnWF.setBounds (366, 126, 115, 27); learnDL.setBounds (489, 126, 115, 27);
    for (auto& c : controls)
        if (c)
        {
            const auto b = c->bounds;
            if (c->rear)
            {
                c->label.setBounds (b.withHeight (18));
                const auto widget = b.withTrimmedTop (18);
                if (c->slider) c->slider->setBounds (widget);
                if (c->choice) c->choice->setBounds (widget);
                if (c->toggle) c->toggle->setBounds (widget);
            }
            else
            {
                c->label.setBounds (b.withHeight (17));
                if (c->slider) c->slider->setBounds (b.withTrimmedTop (17));
                if (c->choice) c->choice->setBounds (b.withTrimmedTop (19));
            }
        }
    tap.setBounds (65, 594, 110, 103); delay.setBounds (292, 594, 130, 103);
    waterfall.setBounds (539, 594, 140, 103); gain.setBounds (822, 594, 100, 103);
    drive.setBounds (1018, 594, 140, 103);
    status.setBounds (176, 698, 850, 19);
}

void ZenocloneAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto transform = juce::AffineTransform::scale ((float) getWidth()/1200);
    if (g.getInternalContext().getPhysicalPixelScaleFactor() != 1.0f)
    {
        g.addTransform (transform);
        drawPanel (g);
    }
    else
    {
        if (panel.getBounds() != getLocalBounds())
        {
            panel = juce::Image (juce::Image::ARGB, getWidth(), getHeight(), true);
            juce::Graphics background (panel);
            background.addTransform (transform);
            drawPanel (background);
        }
        g.drawImageAt (panel, 0, 0);
        g.addTransform (transform);
    }
    const float peaks[] { processorRef.inputPeak.load(), processorRef.outputPeak.load() };
    for (int i = 0; i < 2; ++i)
    {
        const auto x = 620.0f+97*i;
        g.setColour (cream.withAlpha (0.15f)); g.fillRect (x, 28.0f, 45.0f, 8.0f);
        g.setColour (peaks[i] >= 1 ? juce::Colour (0xffffad6e) : turquoise);
        g.fillRect (x, 28.0f, 45*juce::jlimit (0.0f, 1.0f, peaks[i]), 8.0f);
    }
}

void ZenocloneAudioProcessorEditor::drawPanel (juce::Graphics& g)
{
    g.fillAll (ink);
    // Helper: pannello con effetto metallo spazzolato/anodizzato
    auto drawMetalPanel = [&] (juce::Rectangle<float> r, juce::Colour base, float corner)
    {
        // Base scura
        g.setColour (base.darker (0.18f));
        g.fillRoundedRectangle (r, corner);
        // Gradiente verticale per "metallo spazzolato"
        juce::ColourGradient grad (base.brighter (0.12f), r.getCentreX(), r.getY(),
                                   base.darker (0.25f), r.getCentreX(), r.getBottom(), false);
        grad.addColour (0.35, base.brighter (0.05f));
        grad.addColour (0.5, base);
        grad.addColour (0.65, base.darker (0.08f));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r.reduced (1), corner - 1);
        // Highlight superiore sottile
        g.setColour (base.brighter (0.35f).withAlpha (0.18f));
        g.fillRoundedRectangle (r.reduced (1).withTrimmedBottom (r.getHeight() * 0.65f), corner - 1);
        // Bordo scuro
        g.setColour (ink.withAlpha (0.45f));
        g.drawRoundedRectangle (r, corner, 1.2f);
    };

    for (const int x : { 0, 1176 })
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb88a55), (float) x, 0,
                                                juce::Colour (0xffebc68c), (float) x+24, 0, false));
        g.fillRoundedRectangle ((float) x+2, 4, 20, 712, 5);
        g.setColour (juce::Colour (0xff7d542d).withAlpha (0.18f));
        for (int line = 0; line < 5; ++line) g.drawLine ((float) x+5+line*3, 16, (float) x+7+line*3, 702, 0.6f);
    }
    text (g, JucePlugin_Manufacturer, { 45, 12, 171, 18 }, 14, turquoise, juce::Justification::centredLeft);
    text (g, "Zenoclone", { 45, 30, 171, 26 }, 25, cream, juce::Justification::centredLeft);
    text (g, "IN", { 592, 22, 22, 20 }, 10, cream);
    text (g, "OUT", { 681, 22, 28, 20 }, 10, cream);
    if (rearOpen)
    {
        drawMetalPanel ({ 38, 74, 1124, 507 }, ink.brighter (0.12f), 12);
        g.setColour (turquoise); g.drawRoundedRectangle (38, 74, 1124, 507, 12, 1.5f);
        text (g, "Rear & Trimmers", { 65, 89, 400, 30 }, 22, cream, juce::Justification::centredLeft);
        text (g, "Routing  /  Expression  /  Calibration", { 657, 92, 475, 24 }, 13, turquoise,
              juce::Justification::centredRight);
    }
    else
    {
        drawMetalPanel ({ 38, 74, 440, 235 }, purple, 12);       // Delay upper
        drawMetalPanel ({ 251, 118, 227, 191 }, cream.darker (0.15f), 10); // Delay insert (metallo chiaro)
        drawMetalPanel ({ 38, 314, 440, 126 }, turquoise, 10);  // Delay lower left
        drawMetalPanel ({ 38, 445, 440, 135 }, turquoise, 10);  // Delay lower right
        drawMetalPanel ({ 484, 74, 337, 506 }, purple, 12);     // Waterfall
        drawMetalPanel ({ 827, 74, 335, 506 }, turquoise, 12);  // TubeDreamer
        text (g, "DELAY LLAMA", { 54, 87, 330, 27 }, 23, cream, juce::Justification::centredLeft);
        text (g, "WATERFALL", { 505, 87, 290, 27 }, 23, cream);
        text (g, "TUBEDREAMER", { 847, 87, 293, 27 }, 23, ink);
        text (g, "LEFT", { 51, 316, 95, 17 }, 11, ink, juce::Justification::centredLeft);
        text (g, "RIGHT", { 51, 447, 95, 17 }, 11, ink, juce::Justification::centredLeft);
        text (g, "FILTER MOD", { 853, 442, 280, 17 }, 10, ink);
        drawRobot (g);
    }
    drawMetalPanel ({ 38, 587, 1124, 111 }, ink.brighter (0.1f), 14); // Footswitch strip
    g.setColour (turquoise.withAlpha (0.65f)); g.drawRoundedRectangle (38, 587, 1124, 111, 14, 1.5f);
    // Pianeta serigrafato, separato dalle superfici interattive.
    g.setColour (cream.withAlpha (0.85f)); g.fillEllipse (220, 612, 40, 40);
    g.setColour (purple); g.fillEllipse (232, 618, 8, 8); g.fillEllipse (245, 637, 5, 5);
    g.saveState(); g.addTransform (juce::AffineTransform::rotation (0.4f, 240, 632));
    g.setColour (turquoise); g.drawEllipse (208, 625, 64, 15, 3); g.restoreState();
    text (g, "TD  >  WF  >  DL", { 658, 631, 145, 24 }, 11, cream.withAlpha (0.8f));
    for (const auto pt : { juce::Point<float> { 42, 63 }, { 1158, 63 }, { 42, 706 }, { 1158, 706 } })
    {
        g.setColour (juce::Colour (0xff7c8289)); g.fillEllipse (pt.x-3, pt.y-3, 6, 6);
        g.setColour (ink); g.drawLine (pt.x-2, pt.y, pt.x+2, pt.y, 1);
    }
}

void ZenocloneAudioProcessorEditor::drawRobot (juce::Graphics& g)
{
    // Disegno vettoriale originale, non un ritaglio della fotografia JAM.
    g.saveState();
    g.addTransform (juce::AffineTransform::scale (0.62f).translated (751, 493));
    g.addTransform (juce::AffineTransform::rotation (-0.13f, 45, 65));
    auto box = [&g] (float x, float y, float w, float h, juce::Colour c) {
        g.setColour (c); g.fillRoundedRectangle (x, y, w, h, 5);
        g.setColour (ink); g.drawRoundedRectangle (x, y, w, h, 5, 3);
    };
    box (12, 43, 61, 58, cream);
    box (21, 54, 43, 30, turquoise);
    box (-1, 47, 13, 46, purple); box (73, 47, 13, 46, purple);
    box (18, 99, 18, 34, cream); box (49, 99, 18, 34, cream);
    box (15, 125, 23, 8, turquoise); box (47, 125, 23, 8, turquoise);
    g.setColour (cream); g.fillEllipse (14, -2, 57, 55);
    g.setColour (ink); g.drawEllipse (14, -2, 57, 55, 3); g.fillEllipse (22, 7, 41, 36);
    g.setColour (turquoise); g.drawEllipse (22, 7, 41, 36, 3);
    g.setColour (cream);
    for (const float x : { 34.0f, 51.0f }) { g.drawLine (x-3, 24, x+3, 24, 2); g.drawLine (x, 20, x, 28, 2); }
    g.setColour (purple); g.fillEllipse (36, 62, 14, 14);
    g.setColour (ink); g.drawLine (17, 4, 10, -13, 3); g.drawLine (68, 4, 75, -13, 3);
    g.setColour (purple); g.fillEllipse (6, -18, 9, 9); g.fillEllipse (71, -18, 9, 9);
    g.restoreState();
}

void ZenocloneAudioProcessorEditor::timerCallback()
{
    for (size_t c = 0; c < 2; ++c)
    {
        // CAS conserva un nuovo evento MIDI arrivato mentre si aggiorna APVTS.
        auto v = processorRef.midiExpression[c].load();
        if (v >= 0)
        {
            setParameter (c == 0 ? exp_wf_value : exp_dl_value, v);
            processorRef.midiExpression[c].compare_exchange_strong (v, -1.0f);
        }
    }
    tap.setLamp (processorRef.tapPhase.load() < 0.16f ? 1.0f : 0.12f);
    delay.setLamp (value (dl_active));
    delay.setToggleState (value (dl_active) > 0.5f, juce::dontSendNotification);
    waterfall.setToggleState (value (wf_active) > 0.5f, juce::dontSendNotification);
    drive.setToggleState (value (td_active) > 0.5f, juce::dontSendNotification);
    waterfall.setLamp (value (wf_active) * (0.65f+0.35f*std::sin (processorRef.wfPhase.load()*juce::MathConstants<float>::twoPi)));
    drive.setLamp (value (td_active));
    gain.setLamp (std::max (value (td_high_gain), value (td_fmod_active)),
                  value (td_fmod_active) > 0.5f ? purple.brighter (0.6f) : turquoise);
    gain.setButtonText (value (td_fmod_active) > 0.5f ? (value (td_high_gain) > 0.5f ? "HG + F" : "F ON")
                                                   : (value (td_high_gain) > 0.5f ? "HG ON" : "HG / F"));
    const auto wfCC = processorRef.expressionCC[0].load(), dlCC = processorRef.expressionCC[1].load();
    const std::array<int, 3> ccState { wfCC, dlCC, processorRef.learnTarget.load() };
    if (ccState != previousCC)
    {
        previousCC = ccState;
        learnWF.setButtonText (ccState[2] == 0 ? "WF: invia CC..."
            : wfCC < 0 ? "Learn WF" : "WF CC " + juce::String (wfCC));
        learnDL.setButtonText (ccState[2] == 1 ? "DL: invia CC..."
            : dlCC < 0 ? "Learn DL" : "DL CC " + juce::String (dlCC));
    }

    // --- MIDI Learn Globale UI ---
    const auto learnParam = processorRef.learnTargetParam.load();
    if (learnParam != previousLearnParam)
    {
        previousLearnParam = learnParam;
        if (learnParam == -2)
        {
            learnGlobal.setButtonText ("LEARN...");
            learnGlobal.setColour (juce::TextButton::buttonColourId, juce::Colours::orange.withAlpha (0.3f));
        }
        else if (learnParam >= 0)
        {
            const auto& spec = zeno::specs[(size_t) learnParam];
            learnGlobal.setButtonText ("CC? " + juce::String (spec.name).substring (0, 12));
            learnGlobal.setColour (juce::TextButton::buttonColourId, juce::Colours::orange.withAlpha (0.5f));
        }
        else
        {
            learnGlobal.setButtonText ("LEARN");
            learnGlobal.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        }
    }

    const auto expActive = value (exp_wf_enable) > 0.5f;
    const auto assignment = (int) value (exp_wf_assign);
    for (const auto id : { wf_depth, wf_speed, wf_mix })
        controls[id]->slider->setEnabled (! expActive || (id == wf_depth ? 0 : id == wf_speed ? 1 : 2) != assignment);
    for (const auto id : { dl_time_l, dl_time_r }) controls[id]->slider->setEnabled (value (exp_dl_enable) < 0.5f);
    controls[dl_mod_speed]->slider->setEnabled (value (dl_mod_type) < 1.5f);
    const juce::String message = fileError.isNotEmpty() ? fileError : processorRef.stateRejected.load()
        ? "Stato non valido: nessun parametro modificato. Caricare un file Zenoclone v2."
        : "TAP: 3 pressioni / hold feedback     |     HG/F: clic High Gain / hold Filter Mod";
    if (status.getText() != message) status.setText (message, juce::dontSendNotification);
    const std::array<float, 2> peaks { processorRef.inputPeak.load(), processorRef.outputPeak.load() };
    if (peaks != previousPeaks)
    {
        previousPeaks = peaks;
        // Meters are painted by the editor; their bounds live in the scaled canvas.
        repaint (getLocalArea (&canvas, juce::Rectangle<int> (618, 26, 146, 12)));
    }
}

void ZenocloneAudioProcessorEditor::chooseStateFile (bool save)
{
    chooser = std::make_unique<juce::FileChooser> (save ? "Salva preset Zenoclone" : "Carica preset Zenoclone",
        save ? juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Untitled.zenoclone")
             : juce::File(), "*.zenoclone");
    juce::Component::SafePointer<ZenocloneAudioProcessorEditor> safe (this);
    const auto fileFlags = save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                            : juce::FileBrowserComponent::openMode;
    chooser->launchAsync (fileFlags | juce::FileBrowserComponent::canSelectFiles,
        [safe, save] (const juce::FileChooser& fc) {
            if (! safe) return;
            const auto file = fc.getResult();
            if (file == juce::File()) return;
            safe->fileError.clear();
            if (save)
            {
                juce::MemoryBlock data;
                safe->processorRef.getStateInformation (data);
                // Usa esattamente il percorso confermato dal dialogo, inclusa la conferma overwrite.
                if (! file.replaceWithData (data.getData(), data.getSize()))
                    safe->fileError = "Salvataggio fallito: controllare percorso e permessi.";
            }
            else
            {
                juce::MemoryBlock data;
                if (file.getSize() > 1024*1024 || ! file.loadFileAsData (data)
                    || ! safe->processorRef.loadState (data.getData(), (int) data.getSize()))
                    safe->fileError = "Caricamento fallito: file non valido o non leggibile.";
                safe->presets.setSelectedId (0, juce::dontSendNotification);
            }
        });
}

void ZenocloneAudioProcessorEditor::showCCClearMenu (zeno::Param id, const juce::MouseEvent&)
{
    const auto cc = processorRef.mapping (id);
    if (cc < 0) return; // Nessun CC mappato
    
    juce::PopupMenu menu;
    menu.addItem (1, "Rimuovi CC " + juce::String (cc) + " da " + specs[id].name);
    menu.addItem (2, "Rimuovi tutti i CC mapping");
    
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                        [self = juce::Component::SafePointer<ZenocloneAudioProcessorEditor> (this), id] (int result) {
        if (! self) return;
        if (result == 1)
        {
            self->processorRef.setMapping (id, -1);
            self->repaint();
        }
        else if (result == 2)
        {
            for (size_t i = 0; i < zeno::parameterCount; ++i)
                self->processorRef.setMapping (i, -1);
            self->repaint();
        }
    });
}

void ZenocloneAudioProcessorEditor::attachLearn (juce::Component& component, zeno::Param id)
{
    handlers.push_back (std::make_unique<LearnClickHandler> (*this, id));
    component.addMouseListener (handlers.back().get(), true);
}
