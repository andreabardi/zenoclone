#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "parameters/FactoryPresets.h"
#include <bit>

static_assert (zeno::parameterCount <= 64 && std::atomic<uint64_t>::is_always_lock_free);
static thread_local juce::AudioProcessorParameter* notifying = nullptr;
static constexpr uint64_t generationMask = 0xffffffff00000000ULL;

static_assert (std::atomic<float>::is_always_lock_free);
static_assert (std::atomic<int>::is_always_lock_free);
static_assert (std::atomic<unsigned>::is_always_lock_free);

ZenocloneAudioProcessor::ZenocloneAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "ZenocloneState", zeno::makeLayout())
{
    for (size_t i = 0; i < zeno::parameterCount; ++i)
    {
        raw[i] = parameters.getRawParameterValue (zeno::specs[i].id);
        auto* p = params[i] = parameters.getParameter (zeno::specs[i].id);
        jassert (p->getParameterIndex() == (int) i);
        const auto& spec = zeno::specs[i];
        for (size_t v = 0; v < 128; ++v)
        {
            const auto value = spec.min + ((float) v * (1.0f / 127.0f)) * (spec.max - spec.min);
            ccValues[i][v] = p->convertFrom0to1 (p->convertTo0to1 (value));
        }
        p->addListener (this);
        midiCCMap[i].store (-1, std::memory_order_relaxed);
    }
    startTimerHz (100);
}
ZenocloneAudioProcessor::~ZenocloneAudioProcessor()
{
    stopTimer();
    for (auto* p : params) p->removeListener (this);
}

void ZenocloneAudioProcessor::setMapping (size_t i, int cc) noexcept
{
    if (i >= params.size() || cc < -1 || cc > 127) return;
    midiCCMap[i].store (cc, std::memory_order_relaxed);
    mappingRevision.fetch_add (1, std::memory_order_release);
}

void ZenocloneAudioProcessor::rebuildMappings() noexcept
{
    seenMapping = mappingRevision.load (std::memory_order_acquire);
    destinations.fill (0);
    for (size_t i = 0; i < params.size(); ++i)
        if (const int cc = mapping (i); cc >= 0) destinations[(size_t) cc] |= uint64_t{1} << i;
}

void ZenocloneAudioProcessor::parameterValueChanged (int index, float)
{
    const auto i = (size_t) index;
    if (notifying != params[i])
        pending[i].store ((pending[i].load() & generationMask) + (uint64_t{1} << 32));
}

float ZenocloneAudioProcessor::parameterValue (size_t i) const noexcept
{
    const auto token = pending[i].load();
    return (uint32_t) token != 0 ? ccValues[i][token & 127] : raw[i]->load (std::memory_order_relaxed);
}

void ZenocloneAudioProcessor::dispatchMidiNotifications()
{
    jassert (juce::MessageManager::getInstance()->isThisTheMessageThread());
    auto publish = [this] (Notification event)
    {
        const auto i = event.index;
        const auto current = pending[i].load();
        if ((uint32_t) current == 0 || ((current ^ event.token) & generationMask) != 0) return;
        auto* p = params[i];
        const juce::ScopedValueSetter<juce::AudioProcessorParameter*> guard (notifying, p);
        p->setValueNotifyingHost (p->convertTo0to1 (ccValues[i][event.token & 127]));
        pending[i].compare_exchange_strong (event.token, current & generationMask);
    };
    auto lost = overflow.exchange (0);
    const auto batch = notifications.read (notifications.getNumReady());
    batch.forEach ([&] (int n) { publish (events[(size_t) n]); });
    // Host fermo o coda satura: recupera almeno l'ultimo valore per controllo.
    for (; lost; lost &= lost - 1)
    {
        const auto i = (size_t) std::countr_zero (lost);
        publish ({ i, pending[i].load() });
    }
}
const juce::String ZenocloneAudioProcessor::getName() const { return JucePlugin_Name; }
bool ZenocloneAudioProcessor::acceptsMidi() const { return true; }
bool ZenocloneAudioProcessor::producesMidi() const { return false; }
bool ZenocloneAudioProcessor::isMidiEffect() const { return false; }
double ZenocloneAudioProcessor::getTailLengthSeconds() const { return 120.0; }
int ZenocloneAudioProcessor::getNumPrograms() { return 1; }
int ZenocloneAudioProcessor::getCurrentProgram() { return 0; }
void ZenocloneAudioProcessor::setCurrentProgram (int) {}
const juce::String ZenocloneAudioProcessor::getProgramName (int) { return "Current"; }
void ZenocloneAudioProcessor::changeProgramName (int, const juce::String&) {}

zeno::Values ZenocloneAudioProcessor::readParameters() const noexcept
{
    zeno::Values values {};
    for (size_t i = 0; i < zeno::parameterCount; ++i)
    {
        const auto v = parameterValue (i);
        const auto& spec = zeno::specs[i];
        values[i] = std::isfinite (v) ? std::clamp (v, spec.min, spec.max) : spec.initial;
    }
    for (size_t c = 0; c < 2; ++c)
    {
        const auto value = midiExpression[c].load (std::memory_order_relaxed);
        if (value >= 0) values[c == 0 ? zeno::exp_wf_value : zeno::exp_dl_value] = value;
    }
    return values;
}
void ZenocloneAudioProcessor::prepareToPlay (double sampleRate, int)
{
    prepared = false;
    rate = sampleRate > 0 && std::isfinite (sampleRate) ? sampleRate : 48000;
    engine.prepare (rate, readParameters());
    setLatencySamples (engine.latency());
    bypassDelay = {}; bypassPosition = 0; bypassMix = 0; elapsed = 0;
    const auto flags = restoreTapped.load();
    engine.dl.restoreTempo (restoreBeat.load(), (flags & 1) != 0, (flags & 2) != 0);
    seenRestore = restoreRevision.load();
    prepared = true;
}
void ZenocloneAudioProcessor::releaseResources() { prepared = false; }
bool ZenocloneAudioProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto in = layout.getMainInputChannelSet(), out = layout.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && (out == in || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo()));
}
void ZenocloneAudioProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) { process (b, m, false); }
void ZenocloneAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) { process (b, m, true); }

void ZenocloneAudioProcessor::process (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi, bool bypassed) noexcept
{
    juce::ScopedNoDenormals noDenormals;
    if (! prepared || buffer.getNumChannels() == 0) { buffer.clear(); midi.clear(); return; }
    double bpm = 120;
    if (auto* host = getPlayHead())
        if (const auto position = host->getPosition())
            if (const auto tempo = position->getBpm()) bpm = *tempo;
    const auto revision = restoreRevision.load (std::memory_order_acquire);
    if (revision != seenRestore)
    {
        const auto flags = restoreTapped.load (std::memory_order_relaxed);
        engine.dl.restoreTempo (restoreBeat.load (std::memory_order_relaxed), (flags & 1) != 0, (flags & 2) != 0);
        seenRestore = revision;
    }
    auto values = readParameters();
    engine.beginBlock (values, bpm, tapRequests.exchange (0, std::memory_order_relaxed));
    auto event = midi.cbegin();
    float peakIn = 0, peakOut = 0;
    const auto channels = buffer.getNumChannels();
    const auto monoInput = getTotalNumInputChannels() == 1;
    const auto fade = 1.0f - std::exp (-1.0f / (0.015f * (float) rate));
    for (int n = 0; n < buffer.getNumSamples(); ++n)
    {
        bool midiChanged = false;
        for (; event != midi.cend() && (*event).samplePosition <= n; ++event)
        {
            const auto metadata = *event;
            // Nessun MidiMessage con storage dinamico: ignora anche SysEx senza copiarli.
            if (metadata.numBytes != 3 || (metadata.data[0] & 0xf0) != 0xb0) continue;
            const int cc = metadata.data[1];
            const int midiVal = metadata.data[2];
            if (cc > 127 || midiVal > 127) continue;

            // --- MIDI Learn Globale ---
            const auto learnParam = learnTargetParam.load (std::memory_order_relaxed);
            if (learnParam >= 0 && learnParam < (int) zeno::parameterCount)
            {
                setMapping ((size_t) learnParam, cc);
                learnTargetParam.store (-1, std::memory_order_relaxed);
            }

            if (seenMapping != mappingRevision.load (std::memory_order_acquire)) rebuildMappings();
            for (auto mask = destinations[(size_t) cc]; mask; mask &= mask - 1)
            {
                const auto i = (size_t) std::countr_zero (mask);
                if (++sequence >= (1u << 25)) sequence = 1;
                auto previous = pending[i].load();
                const auto token = (previous & generationMask) | (sequence << 7) | (unsigned) midiVal;
                if (! pending[i].compare_exchange_strong (previous, token))
                {
                    if ((previous & generationMask) != (token & generationMask)) continue;
                    if (! pending[i].compare_exchange_strong (previous, token)) continue;
                }
                values[i] = ccValues[i][(size_t) midiVal];
                midiChanged = true;
                const auto slot = notifications.write (1);
                if (slot.blockSize1) events[(size_t) slot.startIndex1] = { i, token };
                else overflow.fetch_or (uint64_t{1} << i);
            }

            // --- MIDI Learn Legacy (EXP WF/DL) ---
            const auto learn = learnTarget.load (std::memory_order_relaxed);
            if (learn >= 0 && learn < 2)
            {
                expressionCC[(size_t) learn].store (cc, std::memory_order_relaxed);
                learnedCC.store (cc, std::memory_order_relaxed);
                learnTarget.store (-1, std::memory_order_relaxed);
            }
            for (size_t c = 0; c < 2; ++c)
                if (expressionCC[c].load (std::memory_order_relaxed) == cc)
                {
                    const auto value = (float) midiVal * (100.0f / 127.0f);
                    midiExpression[c].store (value, std::memory_order_relaxed);
                    values[c == 0 ? zeno::exp_wf_value : zeno::exp_dl_value] = value;
                    midiChanged = true;
                }
        }
        if (midiChanged) engine.beginBlock (values, bpm);
        std::array<float, 2> input { zeno::safe (buffer.getSample (0, n)),
            zeno::safe (buffer.getSample (monoInput || channels == 1 ? 0 : 1, n)) };
        peakIn = std::max ({ peakIn, std::abs (input[0]), std::abs (input[1]) });
        auto output = engine.process (input);
        bypassMix += fade * ((bypassed ? 1.0f : 0.0f) - bypassMix);
        for (size_t c = 0; c < 2; ++c)
        {
            bypassDelay[c][bypassPosition] = input[c];
            const auto dry = bypassDelay[c][(bypassPosition + 128 - (size_t) engine.latency()) % 128];
            output[c] = zeno::lerp (output[c], dry, bypassMix);
            peakOut = std::max (peakOut, std::abs (output[c]));
        }
        buffer.setSample (0, n, channels == 1 ? (output[0]+output[1])*0.5f : output[0]);
        if (channels > 1) buffer.setSample (1, n, output[1]);
        for (int c = 2; c < channels; ++c) buffer.setSample (c, n, 0);
        bypassPosition = (bypassPosition + 1) % 128;
    }
    midi.clear();
    elapsed += buffer.getNumSamples() / rate;
    savedBeat.store (engine.dl.getBeatMs(), std::memory_order_relaxed);
    savedTapped.store ((engine.dl.isTapped (0) ? 1 : 0) | (engine.dl.isTapped (1) ? 2 : 0), std::memory_order_relaxed);
    wfPhase.store (engine.waterfallPhase(), std::memory_order_relaxed);
    tapPhase.store ((float) std::fmod (elapsed * 1000 / engine.dl.getBeatMs(), 1), std::memory_order_relaxed);
    inputPeak.store (std::max (peakIn, inputPeak.load() * 0.92f));
    outputPeak.store (std::max (peakOut, outputPeak.load() * 0.92f));
}
bool ZenocloneAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* ZenocloneAudioProcessor::createEditor() { return new ZenocloneAudioProcessorEditor (*this); }

void ZenocloneAudioProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    for (size_t i = 0; i < params.size(); ++i)
        if (const auto token = pending[i].load(); (uint32_t) token != 0)
            state.getChildWithProperty ("id", zeno::specs[i].id).setProperty ("value", ccValues[i][token & 127], nullptr);
    state.setProperty ("schemaVersion", 2, nullptr);
    state.setProperty ("beatMs", savedBeat.load(), nullptr);
    state.setProperty ("tapped", savedTapped.load(), nullptr);
    state.setProperty ("midiWF", expressionCC[0].load(), nullptr);
    state.setProperty ("midiDL", expressionCC[1].load(), nullptr);
    // Salva midiCCMap come array
    for (size_t i = 0; i < zeno::parameterCount; ++i)
        state.setProperty ("midiCC_" + juce::String (i), midiCCMap[i].load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destination);
}
bool ZenocloneAudioProcessor::loadState (const void* data, int bytes)
{
    auto reject = [this] { stateRejected.store (true); return false; };
    if (data == nullptr || bytes <= 0 || bytes > 1024*1024) return reject();
    auto xml = getXmlFromBinary (data, bytes);
    if (! xml || ! xml->hasTagName ("ZenocloneState")) return reject();
    auto state = juce::ValueTree::fromXml (*xml);
    if ((int) state.getProperty ("schemaVersion", 0) != 2 || state.getNumChildren() != (int) zeno::parameterCount)
        return reject();
    std::array<bool, zeno::parameterCount> found {};
    for (auto child : state)
    {
        const auto id = child.getProperty ("id").toString();
        bool known = false;
        for (size_t i = 0; i < zeno::parameterCount; ++i)
            if (id == zeno::specs[i].id)
            {
                const auto v = (float) child.getProperty ("value", std::numeric_limits<float>::quiet_NaN());
                const auto& spec = zeno::specs[i];
                if (found[i] || ! std::isfinite (v) || v < spec.min || v > spec.max
                    || (spec.kind != zeno::Kind::continuous && v != std::round (v))) return reject();
                found[i] = known = true;
            }
        if (! known) return reject();
    }
    const auto beat = (float) state.getProperty ("beatMs", 500);
    const auto flags = (int) state.getProperty ("tapped", 0);
    const int ccWF = state.getProperty ("midiWF", -1), ccDL = state.getProperty ("midiDL", -1);
    if (! std::isfinite (beat) || beat < 80 || beat > 2400 || flags < 0 || flags > 3
        || ccWF < -1 || ccWF > 127 || ccDL < -1 || ccDL > 127) return reject();
    // Ripristina midiCCMap
    std::array<int, zeno::parameterCount> restored {};
    for (size_t i = 0; i < restored.size(); ++i)
    {
        restored[i] = (int) state.getProperty ("midiCC_" + juce::String (i), -1);
        if (restored[i] < -1 || restored[i] > 127) return reject();
    }
    for (size_t i = 0; i < restored.size(); ++i)
    {
        setMapping (i, restored[i]);
        parameterValueChanged ((int) i, 0);
    }
    // TAP è un evento, non uno stato da riattivare al richiamo.
    for (auto child : state)
        if (child.getProperty ("id").toString() == "dl_tap_trigger") child.setProperty ("value", 0, nullptr);
    parameters.replaceState (state);
    expressionCC[0].store (ccWF); expressionCC[1].store (ccDL);
    midiExpression[0].store (-1); midiExpression[1].store (-1);
    restoreBeat.store (beat); restoreTapped.store (flags);
    restoreRevision.fetch_add (1, std::memory_order_release);
    stateRejected.store (false);
    return true;
}
void ZenocloneAudioProcessor::setStateInformation (const void* data, int bytes) { loadState (data, bytes); }
void ZenocloneAudioProcessor::applyFactoryPreset (size_t index)
{
    if (index >= zeno::presetNames.size()) return;
    const auto values = zeno::factoryPreset (index);
    for (size_t i = 0; i < zeno::parameterCount; ++i)
    {
        parameterValueChanged ((int) i, 0);
        auto* p = params[i];
        p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (values[i])); p->endChangeGesture();
    }
    midiExpression[0].store (-1); midiExpression[1].store (-1);
    restoreBeat.store (500); restoreTapped.store (0);
    restoreRevision.fetch_add (1, std::memory_order_release);
    stateRejected.store (false);
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ZenocloneAudioProcessor(); }
