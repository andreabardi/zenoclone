#pragma once
#include "DSPUtils.h"
#include "DiodeFeedback.h"
#include "../parameters/ParameterIDs.h"
#include <juce_dsp/juce_dsp.h>

namespace zeno
{
class TubedreamerDSP
{
public:
    void prepare (double rate)
    {
        sampleRate = rate;
        latency = 0;
        // Reset stato che non ha prepare dedicato.
        for (auto& ring : align) ring = {};
        position = 0;
        hpf = {}; tone = {}; lfo = {};
        // Preparazione con cache coefficienti (oversampled rate per modalità).
        for (size_t i = 0; i < oversampling.size(); ++i)
        {
            oversampling[i] = std::make_unique<juce::dsp::Oversampling<float>>
                (2, i + 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
            oversampling[i]->initProcessing (1);
            delays[i] = (int) std::lround (oversampling[i]->getLatencyInSamples());
            latency = std::max (latency, delays[i]);
            const auto osRate = rate * (i + 1);
            for (size_t c = 0; c < 2; ++c)
            {
                post[i][c].prepare (analog::tdPostHz, osRate);
                clipping[i][c].prepare (osRate);
            }
        }
    }
    int getLatency() const noexcept { return latency; }
    std::array<float, 2> process (std::array<float, 2> input, const Values& p) noexcept
    {
        std::array<float, 2> voiced {};
        const auto high = p[td_high_gain];
        hpf[0].prepare (lerp (analog::tdFullHz, analog::tdTraditionalHz, p[td_voicing]), sampleRate);
        hpf[1].k = hpf[0].k;
        for (size_t c = 0; c < 2; ++c)
            voiced[c] = input[c] - hpf[c].low (input[c]);
        std::array<float, 2> wet {};
        const auto active = p[td_active] > 0.001f;
        const auto selected = (int) std::lround (p[global_oversampling]);
        if (active)
        {
            const auto gain = logMap (1, 100, p[td_gain]*0.01f) * lerp (1, 2, high);
            // Un solo percorso (quello selezionato): la latenza resta costante
            // (latency = max(delays)) e il wet e' allineato a quella latenza,
            // quindi il cambio di oversampling non altera la latenza riportata.
            float left = voiced[0], right = voiced[1];
            float* channels[] { &left, &right };
            juce::dsp::AudioBlock<float> block (channels, 2, 1);
            auto up = oversampling[selected]->processSamplesUp (block);
            const auto coefficients = DiodeFeedback::coefficients (gain, sampleRate * (double) up.getNumSamples());
            for (size_t c = 0; c < 2; ++c)
                for (size_t n = 0; n < up.getNumSamples(); ++n)
                {
                    const auto x = clipping[selected][c].process (up.getSample ((int) c, (int) n), coefficients);
                    up.setSample ((int) c, (int) n,
                        post[selected][c].low ((float) x));
                }
            oversampling[selected]->processSamplesDown (block);
            for (size_t c = 0; c < 2; ++c)
            {
                align[selected][c][position] = c == 0 ? left : right;
                const auto index = (position + ringSize - (size_t) (latency - delays[selected])) % ringSize;
                wet[c] = align[selected][c][index];
            }
        }
        else
        {
            // Bypass cheap: niente solver; mantieni caldo l'anello della
            // modalita' selezionata per evitare un click al riattivazione.
            for (size_t c = 0; c < 2; ++c) align[selected][c][position] = voiced[c];
        }
        lfo.advance (p[td_fmod_speed], sampleRate);
        const auto f = p[td_filter]*0.01f;
        const auto mod = p[td_fmod_active] == 0 ? 0.0f : std::clamp (logMap (250, 2200, f)
            * std::pow (2.0f, 3*p[td_fmod_depth]*0.01f*lfo.value (0)), 120.0f, 14000.0f);
        const auto cutoff = logMap (800, 12000, f);
        const auto toneCoefficients = SVFilter::coefficients (lerp (cutoff, mod, p[td_fmod_active]),
            lerp (0.707f, lerp (0.707f, 6, p[td_fmod_res]*0.01f), p[td_fmod_active]), sampleRate);
        const auto level = std::pow (2*p[td_level]*0.01f, 2.0f);
        std::array<float, 2> result {};
        for (size_t c = 0; c < 2; ++c)
        {
            align[3][c][position] = input[c];
            const auto dry = align[3][c][(position + ringSize - (size_t) latency) % ringSize];
            const auto filtered = tone[c].low (wet[c], toneCoefficients);
            const auto trim = db (high * p[c == 0 ? td_trim_hg_l : td_trim_hg_r]);
            const auto mixed = lerp (dry, filtered*trim, p[td_mix]*0.01f)
                             * level;
            result[c] = lerp (dry, mixed, p[td_active]);
        }
        position = (position + 1) % ringSize;
        return result;
    }
private:
    static constexpr size_t ringSize = 128;
    double sampleRate = 48000;
    int latency = 0;
    size_t position = 0;
    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 3> oversampling;
    std::array<int, 3> delays {};
    std::array<std::array<std::array<float, ringSize>, 2>, 4> align {};
    std::array<OnePole, 2> hpf {};
    std::array<std::array<DiodeFeedback, 2>, 3> clipping {};
    std::array<std::array<OnePole, 2>, 3> post {};
    std::array<SVFilter, 2> tone {};
    MultiWaveLFO lfo;
};
}
