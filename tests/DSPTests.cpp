#include "dsp/TubedreamerDSP.h"
#include "dsp/WaterfallDSP.h"
#include "dsp/DelayLlamaDSP.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "parameters/FactoryPresets.h"
#include <iostream>
#include <stdexcept>
#include <chrono>
#include <vector>
#include <cstring>
#ifdef _DEBUG
 #include <crtdbg.h>
 thread_local bool inCallback = false;
 thread_local unsigned allocations = 0;
 int allocationHook (int kind, void*, size_t, int, long, const unsigned char*, int)
 {
     if (inCallback && (kind == _HOOK_ALLOC || kind == _HOOK_REALLOC)) ++allocations;
     return 1;
 }
#endif

void check (bool ok, const char* message)
{
    if (! ok) throw std::runtime_error (message);
}
double bbdRms (double rate, float ms, float hz)
{
    zeno::BBDModel model;
    model.prepare (rate, 0.65, zeno::analog::dlStages, 6000, 5000, 2, 0x12345678);
    double energy = 0;
    const auto warmup = (int) (rate * 0.9), count = (int) (rate * 0.1);
    for (int n = 0; n < warmup+count; ++n)
    {
        const auto input = 0.05f * std::sin (2*zeno::pi*hz*(float) (n/rate));
        const auto out = model.process (input, ms);
        check (std::isfinite (out), "BBD non finito");
        if (n >= warmup) energy += out*out;
    }
    return std::sqrt (energy/count);
}

void analogTests (double rate)
{
    // Sharing coefficients must not share filter state or change scalar arithmetic.
    zeno::SVFilter scalar, shared;
    for (int n = 0; n < 2048; ++n)
    {
        const auto hz = 100.0f + (float) n*7;
        const auto q = 0.707f + (float) (n % 11)*0.1f;
        const auto x = std::sin ((float) n*0.1f);
        const auto g = std::tan (zeno::pi * std::clamp (hz, 10.0f, (float) rate*0.43f)/(float) rate);
        const auto k = 1.0f/q, a = 1.0f/(1.0f+g*(g+k));
        const auto v1 = a*(scalar.s1+g*(x-scalar.s2));
        const auto v2 = scalar.s2+g*v1;
        scalar.s1 = zeno::safe (2*v1-scalar.s1); scalar.s2 = zeno::safe (2*v2-scalar.s2);
        check (shared.low (x, zeno::SVFilter::coefficients (hz, q, rate)) == v2,
               "SVF shared coefficients changed output");
    }
    check (std::abs (zeno::analog::clockHz (1024, 5.12f)-100000) < 0.1f, "MN3007 clock massimo");
    check (std::abs (zeno::analog::clockHz (1024, 51.2f)-10000) < 0.01f, "MN3007 clock minimo");
    check (zeno::analog::mn3101ClockHz (200000) == 100000, "MN3101 divisore 2");
    for (const float mode : { 0.0f, 1.0f })
        for (const float depth : { 0.0f, 0.5f, 1.0f })
            for (int step = -100; step <= 100; ++step)
            {
                const auto ms = zeno::lerp (zeno::analog::wfChorusMs, zeno::analog::wfVibratoMs, mode)
                    + zeno::lerp (zeno::analog::wfChorusDepthMs, zeno::analog::wfVibratoDepthMs, mode)
                      * depth * (float) step/100;
                const auto clock = zeno::analog::mn3101ClockHz (zeno::analog::mn3101OscillatorHz (ms));
                check (clock >= 10000 && clock <= 100000, "WF modulazione fuori specifica MN3007/MN3101");
            }
    zeno::Compander compressor, expander;
    compressor.prepare (rate); expander.prepare (rate);
    double compressed = 0, expanded = 0, inputEnergy = 0;
    for (int n = 0; n < (int) rate; ++n)
    {
        const auto x = 0.1f*std::sin (2*zeno::pi*440*(float) (n/rate));
        const auto y = compressor.compress (x), z = expander.expand (y);
        if (n > (int) (rate*0.5))
        {
            compressed += y*y; expanded += z*z; inputEnergy += x*x;
        }
    }
    check (compressed > inputEnergy*5 && compressed < inputEnergy*30, "Rapporto compressione");
    check (std::abs (expanded/inputEnergy-1) < 0.01, "Compander non complementare");
    const auto memory = compressor.envelope;
    compressor.compress (0);
    check (compressor.envelope > memory*0.99 && compressor.envelope < memory, "Compander privo di memoria");

    zeno::DiodeFeedback diode;
    const auto oversampledRate = rate*8;
    // KCL sulla soluzione, non confronto con il precedente waveshaper tanh.
    for (const double input : { -32., -1., -0.1, -0.001, 0., 0.001, 0.1, 1., 32. })
    {
        diode = {};
        const auto previous = diode.voltage;
        const auto out = diode.process (input, 100, oversampledRate);
        const auto gain = 100/(1+100/zeno::analog::openLoopGain);
        const auto d = diode.voltage;
        const auto residual = d/((gain-1)*zeno::analog::groundResistance)
            + zeno::analog::feedbackCapacitance*oversampledRate*(d-previous)
            + zeno::analog::diodeIs*(std::exp (d/zeno::analog::diodeNvt)
                                    -std::exp (-d/(2*zeno::analog::diodeNvt)))
            - input*zeno::analog::voltsPerFullScale/zeno::analog::groundResistance;
        check (std::isfinite (out) && std::abs (residual) < 1e-7, "Newton diodi residuo KCL");
    }
    zeno::DiodeFeedback positive, negative;
    positive.process (0.1, 100, oversampledRate); negative.process (-0.1, 100, oversampledRate);
    check (std::abs (negative.voltage) > positive.voltage*1.5, "Diodi non asimmetrici 1+2");
    const auto slow = bbdRms (rate, 600, 8000), fast = bbdRms (rate, 20, 8000);
    const auto low = bbdRms (rate, 600, 1000);
    check (slow < fast*0.8 && low > slow*5, "Banda BBD indipendente dal clock");
    std::cout << "Analog KCL/compander/clock PASS " << rate
              << " Hz; BBD rms 8kHz 20/600ms=" << fast << '/' << slow << '\n';
}
void editorTests (const juce::File& captureDirectory)
{
    for (const int width : { 100, 110, 130, 140 })
    {
        zenui::FootSwitch foot ("test");
        foot.setSize (width, 103);
        const auto before = foot.createComponentSnapshot (foot.getLocalBounds());
        foot.setLamp (1, zenui::purple);
        check (foot.lamp == 1 && foot.lampColour == zenui::purple, "Lamp update");
        const auto after = foot.createComponentSnapshot (foot.getLocalBounds());
        const juce::Rectangle<int> dirty (width/2-9, 2, 18, 18);
        for (int y = 0; y < 103; ++y)
            for (int x = 0; x < width; ++x)
                check (before.getPixelAt (x, y) == after.getPixelAt (x, y) || dirty.contains (x, y),
                       "Lamp draws outside repaint region");
    }
    ZenocloneAudioProcessor processor;
    ZenocloneAudioProcessorEditor editor (processor);
    auto visit = [] (juce::Component& root, auto&& fn, auto&& self) -> void {
        fn (root);
        for (auto* child : root.getChildren()) self (*child, fn, self);
    };
    int attached = 0;
    visit (editor, [&] (juce::Component& c) {
        if (dynamic_cast<juce::Slider*> (&c) || dynamic_cast<juce::ComboBox*> (&c)
            || dynamic_cast<juce::ToggleButton*> (&c))
        {
            for (const auto& spec : zeno::specs)
                if (c.getName() == spec.name)
                {
                    ++attached;
                    if (auto* s = dynamic_cast<juce::Slider*> (&c)) s->setValue (spec.max, juce::sendNotificationSync);
                    if (auto* s = dynamic_cast<juce::ComboBox*> (&c)) s->setSelectedId ((int) spec.max+1, juce::sendNotificationSync);
                    if (auto* s = dynamic_cast<juce::ToggleButton*> (&c)) s->setToggleState (true, juce::sendNotificationSync);
                    check (std::abs (processor.parameters.getRawParameterValue (spec.id)->load()-spec.max)
                           < std::max (0.001f, spec.max*1e-5f), "UI -> APVTS attachment");
                }
        }
    }, visit);
    check (attached == 52, "Numero controlli collegati");
    processor.applyFactoryPreset (0);
    visit (editor, [&] (juce::Component& c) {
        if (auto* f = dynamic_cast<zenui::FootSwitch*> (&c))
        {
            if (f->getName() == "DL") { f->shortPress(); check (processor.parameters.getRawParameterValue ("dl_active")->load() == 1, "Foot DL"); }
            if (f->getName() == "WF") { f->shortPress(); check (processor.parameters.getRawParameterValue ("wf_active")->load() == 1, "Foot WF"); }
            if (f->getName() == "TD") { f->shortPress(); check (processor.parameters.getRawParameterValue ("td_active")->load() == 1, "Foot TD"); }
            if (f->getName() == "HG / F")
            {
                f->shortPress(); f->holdStart();
                check (processor.parameters.getRawParameterValue ("td_high_gain")->load() == 1, "Foot HG");
                check (processor.parameters.getRawParameterValue ("td_fmod_active")->load() == 1, "Hold F");
            }
            if (f->getName() == "TAP")
            {
                f->shortPress(); f->holdStart();
                check (processor.parameters.getRawParameterValue ("dl_tap_hold_fb")->load() == 1, "Hold TAP");
                f->holdEnd();
                check (processor.parameters.getRawParameterValue ("dl_tap_hold_fb")->load() == 0, "Release TAP");
            }
        }
    }, visit);
    processor.applyFactoryPreset (0);
    // Test the actual canvas siblings, including z-order hit testing: bounds alone
    // would not catch a button covered by another component.
    for (const int width : { 900, 1200, 1500, 1800 })
        for (const bool rear : { false, true })
        {
            editor.setSize (width, width*3/5);
            editor.setRearVisible (rear);
            std::vector<juce::Component*> toolbar;
            visit (editor, [&] (juce::Component& c) {
                if (c.isVisible() && c.getY() == 18 && c.getHeight() == 28
                    && (dynamic_cast<juce::TextButton*> (&c) || dynamic_cast<juce::ComboBox*> (&c)))
                    toolbar.push_back (&c);
            }, visit);
            check (toolbar.size() == (rear ? 5u : 6u), "Toolbar: numero controlli visibili");
            for (auto* c : toolbar)
            {
                check (juce::Rectangle<int> (38, 18, 1124, 28).contains (c->getBounds()),
                       "Toolbar: controllo fuori barra");
                check (!c->getBounds().intersects (juce::Rectangle<int> (592, 18, 170, 28)),
                       "Toolbar: controllo sopra meter");
                const auto* hit = c->getParentComponent()->getComponentAt (c->getBounds().getCentre());
                check (hit == c || c->isParentOf (hit),
                       "Toolbar: controllo coperto");
                for (auto* other : toolbar)
                    if (c != other)
                        check (!c->getBounds().intersects (other->getBounds()), "Toolbar: sovrapposizione");
            }
        }
    editor.setSize (1200, 720);
    editor.setRearVisible (false);
    if (captureDirectory != juce::File())
    {
        check (captureDirectory.createDirectory().wasOk(), "Directory screenshot");
        auto capture = [&] (ZenocloneAudioProcessorEditor& target, const juce::String& name) {
            const auto image = target.createComponentSnapshot (target.getLocalBounds(), true);
            check (image.isValid(), "Snapshot UI");
            auto stream = captureDirectory.getChildFile (name+".png").createOutputStream();
            if (stream) { stream->setPosition (0); stream->truncate(); }
            check (stream != nullptr && juce::PNGImageFormat().writeImageToStream (image, *stream), "Scrittura PNG UI");
        };
        for (const int width : { 900, 1200, 1500, 1800 })
            for (const bool rear : { false, true })
            {
                visit (editor, [&] (juce::Component& c) {
                    if (c.getName() == "UI Scale")
                        if (auto* box = dynamic_cast<juce::ComboBox*> (&c))
                            box->setSelectedId (width/12, juce::sendNotificationSync);
                }, visit);
                check (editor.getWidth() == width && editor.getHeight() == width*3/5, "Scala UI");
                editor.setRearVisible (rear);
                capture (editor, juce::String (rear ? "rear-" : "front-")+juce::String (width));
            }
        for (const auto* id : { "td_active", "wf_active", "dl_active", "td_fmod_active",
                               "exp_wf_enable", "exp_dl_enable" })
            processor.parameters.getRawParameterValue (id)->store (1);
        ZenocloneAudioProcessorEditor activeEditor (processor);
        capture (activeEditor, "active-expression-1200");
        processor.learnTargetParam.store (-2);
        ZenocloneAudioProcessorEditor learnEditor (processor);
        capture (learnEditor, "learn-select-1200");
        processor.learnTargetParam.store (zeno::global_oversampling);
        ZenocloneAudioProcessorEditor learnCCEditor (processor);
        capture (learnCCEditor, "learn-cc-1200");
        processor.learnTargetParam.store (-1);
        processor.stateRejected.store (true);
        ZenocloneAudioProcessorEditor errorEditor (processor);
        errorEditor.setRearVisible (true);
        capture (errorEditor, "error-rear-1200");
    }
    std::cout << "Editor: 52 attachments, footswitch actions, rear and scaling PASS\n";
}

// Profila il costo del solo callback audio attraverso il processore completo.
// Ogni scenario viene prima riscaldato, poi misurato su piu' ripetizioni per
// ridurre il rumore. Il risultato e' espresso come % di un core alla frequenza
// di campionamento. NB: processBlock esegue sempre l'intera catena TD->WF->DL
// (i flag attivi agiscono internamente ai moduli), quindi "bypass" non e' un
// percorso cheap: confrontiamo l'effetto dei flag con l'oversampling del TD.
void profileProcessor (int iterations)
{
    ZenocloneAudioProcessor processor;
    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    double rate = 48000;
    const auto run = [&] (const char* label, int os, int activeMask)
    {
        // Applica lo scenario, riprepara il motore e riscalda una prima passata.
        auto* osP = processor.parameters.getRawParameterValue ("global_oversampling");
        osP->store ((float) os);
        processor.parameters.getRawParameterValue ("td_active")->store ((float) ((activeMask & 1) != 0));
        processor.parameters.getRawParameterValue ("wf_active")->store ((float) ((activeMask & 2) != 0));
        processor.parameters.getRawParameterValue ("dl_active")->store ((float) ((activeMask & 4) != 0));
        processor.prepareToPlay (rate, 512);
        processor.processBlock (buffer, midi);
        // Media su piu' ripetizioni per stabilizzare il risultato.
        constexpr int repeats = 5;
        double best = 1e30;
        for (int rep = 0; rep < repeats; ++rep)
        {
            buffer.clear();
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < iterations; ++i) processor.processBlock (buffer, midi);
            const auto t1 = std::chrono::steady_clock::now();
            const auto samples = (double) buffer.getNumSamples() * iterations;
            const auto secs = std::chrono::duration<double> (t1 - t0).count();
            const auto usPerSample = secs * 1e6 / samples;
            if (usPerSample < best) best = usPerSample;
        }
        std::cout << "  " << label << ": " << (best * 1e3) << " ns/sample, "
                  << (best * rate / 1e6 * 100.0) << " % core @ " << (int) rate << " Hz\n";
    };

    // Scenari pesanti (tutti i moduli con i parametri piu' onerosi) + floor idle.
    const auto heavy = [&] (int os)
    {
        processor.parameters.getRawParameterValue ("td_mix")->store (100);
        processor.parameters.getRawParameterValue ("td_gain")->store (100);
        processor.parameters.getRawParameterValue ("td_high_gain")->store (1);
        processor.parameters.getRawParameterValue ("td_fmod_active")->store (1);
        processor.parameters.getRawParameterValue ("wf_mode")->store (1);
        processor.parameters.getRawParameterValue ("wf_mix")->store (100);
        processor.parameters.getRawParameterValue ("wf_stereo_mode")->store (1);
        processor.parameters.getRawParameterValue ("dl_kill_dry")->store (2);
        processor.parameters.getRawParameterValue ("dl_level_l")->store (100);
        processor.parameters.getRawParameterValue ("dl_level_r")->store (100);
        processor.parameters.getRawParameterValue ("dl_repeats_l")->store (115);
        processor.parameters.getRawParameterValue ("dl_repeats_r")->store (115);
    };

    const double rates[] { 44100., 48000., 88200., 96000., 192000. };
    for (const double r : rates)
    {
        rate = r;
        std::cout << "=== " << (int) r << " Hz ===\n";
        // Floor: tutti i flag OFF (la catena gira ma i moduli passano in dry).
        run ("floor all-off   ", 0, 0);
        heavy (2);
        run ("TD8x+WF+DL115  ", 2, 0b111);
        run ("solo TD 8x      ", 2, 0b001);
        run ("solo TD 2x      ", 0, 0b001);
    }
    processor.releaseResources();
    std::cout << "PROFILING done; target specifica <5% single-core\n";
}

// Deterministic non-silent input, automation and tails; file I/O stays outside
// the timed callback. Render before/after a DSP change for a bit-exact comparison.
void cpuReference (const juce::File& file, bool compare)
{
    juce::MemoryOutputStream rendered;
    for (const double rate : { 44100., 48000., 88200., 96000., 192000. })
        for (const int blockSize : { 64, 512 })
            for (int scenario = 0; scenario < 8; ++scenario)
            {
                if (scenario >= 6 && rate != 48000) continue;
                ZenocloneAudioProcessor processor;
                auto set = [&] (zeno::Param id, float v) {
                    processor.parameters.getRawParameterValue (zeno::specs[id].id)->store (v);
                };
                set (zeno::global_oversampling, scenario == 2 || scenario == 4 ? 2.0f : 1.0f);
                set (zeno::td_active, scenario != 0 ? 1.0f : 0.0f);
                set (zeno::wf_active, scenario >= 3 ? 1.0f : 0.0f);
                set (zeno::dl_active, scenario >= 3 ? 1.0f : 0.0f);
                if (scenario == 4)
                {
                    set (zeno::td_gain, 100); set (zeno::td_high_gain, 1);
                    set (zeno::td_fmod_active, 1);
                    set (zeno::dl_repeats_l, 115); set (zeno::dl_repeats_r, 115);
                }
                processor.prepareToPlay (rate, blockSize);
                rendered.writeInt (processor.getLatencySamples());
                juce::AudioBuffer<float> buffer (2, blockSize);
                juce::MidiBuffer midi;
                const int blocks = (int) std::ceil (rate * (scenario >= 6 ? 14.0 : 0.8) / blockSize);
                std::vector<double> times;
                times.reserve ((size_t) blocks);
                for (int b = 0; b < blocks; ++b)
                {
                    midi.clear();
                    if (scenario == 6)
                    {
                        if (b == 0) set (zeno::dl_active, 0);
                        if (b == blocks*11/14) set (zeno::dl_active, 1);
                        if (b == blocks*12/14) set (zeno::dl_active, 0);
                        if (b > blocks*13/14 && b % 17 == 0) processor.applyFactoryPreset ((size_t) b % 32);
                    }
                    if (scenario == 7 && b == 0)
                    {
                        set (zeno::dl_repeats_l, 98); set (zeno::dl_repeats_r, 98);
                        set (zeno::dl_time_l, 600); set (zeno::dl_time_r, 530);
                    }
                    if (scenario == 7 && b == blocks/14) set (zeno::dl_active, 0);
                    if (scenario == 5 && b % 13 == 0)
                    {
                        const float t = (float) (b % 101) / 100;
                        set (zeno::td_gain, t*100); set (zeno::td_filter, (1-t)*100);
                        set (zeno::td_high_gain, (float) (b % 2));
                        set (zeno::td_fmod_active, 1); set (zeno::td_voicing, (float) (b % 2));
                        set (zeno::global_oversampling, (float) (b % 3));
                        set (zeno::wf_wave, (float) (b % 3));
                        set (zeno::dl_mod_type, (float) (b % 3));
                        set (zeno::dl_time_l, 20 + 580*t);
                        set (zeno::dl_trails, (float) (b % 2));
                        midi.addEvent (juce::MidiMessage::controllerEvent (1, 11, b % 128), 0);
                    }
                    if (scenario == 5 && b == blocks*3/4)
                        set (zeno::dl_active, 0);
                    for (int c = 0; c < 2; ++c)
                        for (int n = 0; n < blockSize; ++n)
                        {
                            const auto sample = b*blockSize+n;
                            const auto t = sample/rate;
                            buffer.setSample (c, n, t < 0.4 || (scenario == 6 && t >= 11 && t < 11.6)
                                ? 0.18f * (float) std::sin (t*(c == 0 ? 1382.3 : 2173.1))
                                  + (sample % 997 == 0 ? 0.3f : 0.0f) : 0.0f);
                        }
                    const auto start = std::chrono::steady_clock::now();
                    if (scenario == 5 && b > blocks/2 && b < blocks*3/4)
                        processor.processBlockBypassed (buffer, midi);
                    else
                        processor.processBlock (buffer, midi);
                    const auto end = std::chrono::steady_clock::now();
                    if (b >= 8)
                        times.push_back (std::chrono::duration<double, std::nano> (end-start).count()/blockSize);
                    for (int c = 0; c < 2; ++c)
                        rendered.write (buffer.getReadPointer (c), (size_t) blockSize*sizeof (float));
                }
                std::sort (times.begin(), times.end());
                std::cout << (int) rate << '/' << blockSize << " scenario " << scenario
                          << ": median " << times[times.size()/2]
                          << ", p99 " << times[(times.size()-1)*99/100] << " ns/sample\n";
            }
    if (compare)
    {
        juce::MemoryBlock reference;
        check (file.loadFileAsData (reference), "Cannot read audio reference");
        check (reference.getSize() == rendered.getDataSize(), "Audio reference size changed");
        check (std::memcmp (reference.getData(), rendered.getData(), reference.getSize()) == 0,
               "Audio/latency reference differs (not bit-exact)");
        std::cout << "Audio and latency BIT-EXACT PASS (" << reference.getSize() << " bytes)\n";
    }
    else
        check (file.replaceWithData (rendered.getData(), rendered.getDataSize()), "Cannot save audio reference");
}

void profileEditor()
{
    ZenocloneAudioProcessor processor;
    ZenocloneAudioProcessorEditor editor (processor);
    for (const int width : { 900, 1200, 1500, 1800 })
        for (const bool rear : { false, true })
        {
            editor.setSize (width, width*3/5);
            editor.setRearVisible (rear);
            juce::Image image (juce::Image::ARGB, width, editor.getHeight(), true);
            for (const bool full : { true, false })
            {
                std::vector<double> times;
                for (int n = 0; n < 31; ++n)
                {
                    juce::Graphics g (image);
                    if (!full)
                    {
                        const auto scale = (float) width/1200;
                        juce::RectangleList<int> dirty;
                        const auto transform = juce::AffineTransform::scale (scale);
                        dirty.add (juce::Rectangle<float> (618, 26, 146, 12).transformedBy (transform).getSmallestIntegerContainer());
                        for (const int cx : { 120, 357, 609, 872, 1088 })
                            dirty.add (juce::Rectangle<float> ((float) cx-9, 596, 18, 18).transformedBy (transform).getSmallestIntegerContainer());
                        g.reduceClipRegion (dirty);
                    }
                    const auto start = std::chrono::steady_clock::now();
                    editor.paintEntireComponent (g, true);
                    const auto end = std::chrono::steady_clock::now();
                    if (n > 0) times.push_back (std::chrono::duration<double, std::micro> (end-start).count());
                }
                std::sort (times.begin(), times.end());
                std::cout << "UI software paint " << width << (rear ? " rear " : " front ")
                          << (full ? "full" : "meters+LEDs") << ": median "
                          << times[times.size()/2] << " us\n";
            }
        }
}

void mappedMidiTests()
{
    ZenocloneAudioProcessor processor, reference;
    for (auto* p : { &processor, &reference }) p->prepareToPlay (48000, 512);
    juce::AudioBuffer<float> audio (2, 512), dry (2, 512);
    for (int c = 0; c < 2; ++c)
        for (int n = 0; n < 512; ++n)
            audio.setSample (c, n, 0.1f);
    dry.makeCopyOf (audio);
    juce::MidiBuffer midi, empty;
    processor.learnTargetParam.store (zeno::global_out_trim);
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, 127), 256);
    processor.processBlock (audio, midi);
    reference.processBlock (dry, empty);
    check (std::memcmp (audio.getReadPointer (0), dry.getReadPointer (0), 256*sizeof (float)) == 0
           && audio.getSample (0, 256) != dry.getSample (0, 256), "CC offset");
    processor.setMapping (zeno::global_oversampling, 74);
    for (int n = 0; n < 2048; ++n)
        midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, n % 128), n/4);
   #ifdef _DEBUG
    allocations = 0;
    inCallback = true;
   #endif
    processor.processBlock (audio, midi);
   #ifdef _DEBUG
    inCallback = false;
    check (allocations == 0, "Mapped MIDI allocations");
   #endif
    juce::MemoryBlock state;
    processor.getStateInformation (state);
    check (reference.loadState (state.getData(), (int) state.getSize())
           && reference.parameterValue (zeno::global_oversampling) == 2, "Pending CC save");
    processor.dispatchMidiNotifications();
    check (*processor.parameters.getRawParameterValue ("global_out_trim") == 12
           && *processor.parameters.getRawParameterValue ("global_oversampling") == 2, "CC overflow");
    processor.setMapping (zeno::global_oversampling, -1);
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, 0), 0);
    processor.processBlock (audio, midi);
    check (processor.parameterValue (zeno::global_oversampling) == 2, "CC clear");
    processor.applyFactoryPreset (0);
    processor.dispatchMidiNotifications();
    check (processor.parameterValue (zeno::global_out_trim) == zeno::factoryPreset (0)[zeno::global_out_trim],
           "Pending CC overwrote preset");
    for (int i = 0; i < 8; ++i) { ZenocloneAudioProcessorEditor editor (processor); }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juce;
#ifdef _DEBUG
    _CrtSetAllocHook (allocationHook);
#endif
    try
    {
        if (argc == 2 && juce::String (argv[1]) == "--profile-ui")
        {
            profileEditor();
            return 0;
        }
        if (argc == 3 && (juce::String (argv[1]) == "--render-reference"
                         || juce::String (argv[1]) == "--compare-reference"))
        {
            cpuReference (juce::File (juce::String (argv[2])),
                          juce::String (argv[1]) == "--compare-reference");
            return 0;
        }
        if (argc >= 2 && juce::String (argv[1]) == "--profile")
        {
            int iterations = 200;
            if (argc >= 3) iterations = std::max (1, juce::String (argv[2]).getIntValue());
            profileProcessor (iterations);
            return 0;
        }
        mappedMidiTests();
        editorTests (argc == 3 && juce::String (argv[1]) == "--ui-snapshots"
                     ? juce::File (juce::String (argv[2])) : juce::File());
        for (const double rate : { 44100., 48000., 88200., 96000., 192000. })
        {
            analogTests (rate);
            zeno::TubedreamerDSP td;
            zeno::WaterfallDSP wf;
            td.prepare (rate); wf.prepare (rate);
            auto p = zeno::defaults();
            p[zeno::td_active] = 1; p[zeno::td_mix] = 0;
            for (int n = 0; n < 1000; ++n)
            {
                const auto out = td.process ({ n == 0 ? 0.25f : 0.0f, 0 }, p);
                check (std::abs (out[0] - (n == td.getLatency() ? 0.25f : 0.0f)) < 1e-6f,
                       "TD dry non integro/latency");
                check (out[1] == 0, "TD crosstalk");
            }
            p[zeno::td_mix] = 100; p[zeno::td_gain] = 100;
            p[zeno::td_high_gain] = 1; p[zeno::td_fmod_active] = 1;
            p[zeno::td_fmod_res] = 100; p[zeno::wf_active] = 1;
            p[zeno::wf_mode] = 1; p[zeno::wf_mix] = 100;
            for (int n = 0; n < 10000; ++n)
            {
                const auto input = 0.5f * std::sin (zeno::pi * 2 * 220 * (float) n / (float) rate);
                const auto out = wf.process (td.process ({ input, input }, p), p);
                check (std::isfinite (out[0]) && std::abs (out[0]) < 32, "TD/WF instabile");
            }
            wf.prepare (rate);
            p[zeno::wf_stereo_mode] = 1;
            for (int n = 0; n < (int) rate / 4; ++n)
            {
                const auto out = wf.process ({ 0.2f, -0.3f }, p);
                if (n > (int) rate / 5)
                    check (std::abs (out[1] + 0.3f) < 1e-5f, "WF DW right non dry");
            }
            std::cout << "TD/WF PASS " << rate << " Hz\n";
            zeno::DelayLlamaDSP dl;
            p = zeno::defaults();
            p[zeno::dl_active]=1; p[zeno::dl_kill_dry]=2;
            p[zeno::dl_time_l]=p[zeno::dl_time_r]=20;
            p[zeno::dl_repeats_l]=p[zeno::dl_repeats_r]=0;
            p[zeno::dl_level_l]=p[zeno::dl_level_r]=100;
            dl.prepare (rate, p); dl.beginBlock (p, 120);
            float leftEnergy = 0, rightEnergy = 0;
            for (int n = 0; n < (int) rate / 10; ++n)
            {
                const auto out = dl.process ({ n == 0 ? 0.3f : 0, 0 }, p);
                if (n < (int) (rate*0.019))
                    check (std::abs (out[0]) < 0.001f, "DL kill dry/primo echo anticipato");
                leftEnergy += std::abs (out[0]); rightEnergy += std::abs (out[1]);
            }
            std::cout << "DL impulso: L=" << leftEnergy << " R=" << rightEnergy << '\n';
            check (leftEnergy > 0.001f && rightEnergy < 0.000001f, "DL indipendenza linee");
            p[zeno::dl_left_routing]=1;
            dl.prepare (rate, p); dl.beginBlock (p, 120);
            leftEnergy = rightEnergy = 0;
            for (int n = 0; n < (int) rate / 10; ++n)
            {
                const auto out = dl.process ({ 0, n == 0 ? 0.3f : 0 }, p);
                leftEnergy += std::abs (out[0]); rightEnergy += std::abs (out[1]);
            }
            check (std::abs (leftEnergy-rightEnergy) < 1e-5f && leftEnergy > 0.001f, "DL L+R routing");
            // Tap tre pressioni; la terza riaggancia entrambe le linee.
            dl.prepare (rate, p); dl.beginBlock (p, 120); dl.tap();
            for (int tap = 0; tap < 2; ++tap)
            {
                for (int n = 0; n < (int) (rate*0.4); ++n) dl.process ({0,0}, p);
                dl.tap();
            }
            check (std::abs (dl.getBeatMs()-400) < 0.1f && dl.isTapped (0) && dl.isTapped (1), "3 TAP");
            p[zeno::dl_time_l]=30; dl.beginBlock (p, 120);
            check (! dl.isTapped (0) && dl.isTapped (1), "TIME sgancia entrambe le linee");
            p[zeno::exp_dl_enable]=1; p[zeno::dl_time_r]=45; dl.beginBlock (p, 120);
            check (dl.isTapped (1), "TIME non disabilitato con EXP");
            p[zeno::dl_sync_host]=1; dl.beginBlock (p, 1);
            check (dl.getBeatMs() == 2400, "Tempo host lento non serializzabile");
            dl.beginBlock (p, 10000);
            check (dl.getBeatMs() == 80, "Tempo host veloce non serializzabile");
            p[zeno::dl_sync_host]=0;
            // Feedback estremo e bypass: sempre finito; Trails OFF smette, dry ritorna.
            p[zeno::exp_dl_enable]=0; p[zeno::dl_repeats_l]=p[zeno::dl_repeats_r]=115;
            p[zeno::dl_trim_rep_l]=p[zeno::dl_trim_rep_r]=1.2f; p[zeno::dl_tap_hold_fb]=1;
            p[zeno::dl_time_l]=p[zeno::dl_time_r]=20;
            dl.prepare (rate, p); dl.beginBlock (p, 120);
            for (int n = 0; n < (int) rate; ++n)
            {
                const auto out = dl.process ({0.2f,-0.2f}, p);
                check (std::isfinite(out[0]) && std::abs(out[0]) < 4, "DL feedback instabile");
            }
            p[zeno::dl_active]=0; p[zeno::dl_tap_hold_fb]=0; dl.beginBlock (p,120);
            const auto tail = dl.process ({0,0}, p);
            check (std::abs (tail[0])+std::abs(tail[1]) > 0.001f, "Trails ON senza coda");
            p[zeno::dl_trails]=0;
            for (int n = 0; n < (int) rate / 2; ++n) dl.process ({0,0}, p);
            const auto dry = dl.process ({0.123f,-0.234f}, p);
            check (std::abs(dry[0]-0.123f)<1e-5f && std::abs(dry[1]+0.234f)<1e-5f, "Bypass Kill Dry/Trails OFF");
            std::cout << "DL routing/tap/feedback/trails PASS " << rate << " Hz\n";
        }
        ZenocloneAudioProcessor processor;
        check (processor.parameters.getParameter ("td_fmod_on") == nullptr, "ID v1 aggiunto");
        check (processor.getParameters().size() == (int) zeno::parameterCount, "Numero parametri");
        for (size_t i = 0; i < zeno::parameterCount; ++i)
            check (std::abs (processor.parameters.getRawParameterValue (zeno::specs[i].id)->load()
                          - zeno::specs[i].initial) <= std::max (1e-5f, (zeno::specs[i].max-zeno::specs[i].min)*1e-6f),
                   "Default APVTS");
        processor.applyFactoryPreset (4);
        juce::MemoryBlock state;
        processor.getStateInformation (state);
        processor.applyFactoryPreset (0);
        check (processor.loadState (state.getData(), (int) state.getSize()), "Stato non ripristinato");
        check (processor.parameters.getRawParameterValue ("wf_active")->load() == 1, "Roundtrip stato");
        const char invalid[] = "old v1 preset";
        check (! processor.loadState (invalid, sizeof invalid), "Stato invalido accettato");
        check (processor.parameters.getRawParameterValue ("wf_active")->load() == 1, "Stato alterato dopo rifiuto");
        check (processor.stateRejected.load(), "Errore stato non segnalato");
        for (size_t index = 0; index < zeno::presetNames.size(); ++index)
        {
            processor.applyFactoryPreset (index);
            check (! processor.stateRejected.load(), "Errore non cancellato dopo factory preset");
            for (size_t i = 0; i < zeno::parameterCount; ++i)
            {
                const auto v = processor.parameters.getRawParameterValue (zeno::specs[i].id)->load();
                check (v >= zeno::specs[i].min && v <= zeno::specs[i].max, "Preset fuori range");
            }
        }
        processor.applyFactoryPreset (4);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> buffer (2, 4097);
        for (const double rate : { 44100., 48000., 88200., 96000., 192000. })
        {
            processor.prepareToPlay (rate, 64);
            for (int block = 0; block < 16; ++block)
            {
                const int sizes[] { 0, 1, 17, 64, 511, 4097 };
                buffer.setSize (2, sizes[block % 6], false, false, true);
                buffer.clear();
                if (buffer.getNumSamples() > 0) buffer.setSample (0, 0, 0.2f);
                processor.parameters.getRawParameterValue ("global_oversampling")->store ((float) (block % 3));
                processor.parameters.getRawParameterValue ("dl_kill_dry")->store ((float) (block % 4));
                if (block == 8) { midi.addEvent (juce::MidiMessage::controllerEvent (1, 11, 64), 0); processor.learnTarget.store (0); }
#ifdef _DEBUG
                inCallback = true;
#endif
                if (block % 2) processor.processBlock (buffer, midi);
                else processor.processBlockBypassed (buffer, midi);
#ifdef _DEBUG
                inCallback = false;
                check (allocations == 0, "Allocazione nel callback");
#endif
                for (int c = 0; c < 2; ++c)
                    for (int n = 0; n < buffer.getNumSamples(); ++n)
                        check (std::isfinite (buffer.getSample (c,n)), "Processor NaN");
            }
            processor.releaseResources();
            std::cout << "Processor variable blocks/OS/bypass/MIDI/RT PASS " << rate << " Hz\n";
        }
        check (processor.expressionCC[0].load() == 11, "MIDI learn");
        std::cout << "APVTS/state/32 presets PASS; params=" << zeno::parameterCount << '\n';
        return 0;
    }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
