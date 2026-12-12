#pragma once
#include "BBDModel.h"
#include "../parameters/ParameterIDs.h"

namespace zeno
{
class WaterfallDSP
{
public:
    void prepare (double rate)
    {
        sampleRate = rate;
        stereoK = 1.0f - std::exp (-1.0f / (0.015f * (float) rate));
        for (size_t c = 0; c < 2; ++c)
            lines[c].prepare (rate, 0.055, analog::wfStages, analog::wfPreHz, analog::wfPostHz,
                              1, c == 0 ? 0x13572468u : 0x87654321u);
        tone = {}; lfo = {};
        stereoWeights = { 1, 0, 0 };
    }
    std::array<float, 2> process (std::array<float, 2> input, const Values& p) noexcept
    {
        const auto active = p[wf_active] > 0.001f;
        auto depth = p[wf_depth]*0.01f, speed = p[wf_speed], mix = p[wf_mix]*0.01f;
        const auto expression = p[exp_wf_value]*0.01f, enabled = p[exp_wf_enable];
        if (enabled != 0) switch ((int) std::lround (p[exp_wf_assign]))
        {
            case 0: depth = lerp (depth, expression, enabled); break;
            case 1: speed = lerp (speed, logMap (0.08f, 14, expression), enabled); break;
            default: mix = lerp (mix, expression, enabled); break;
        }
        lfo.advance (speed, sampleRate);
        const auto mode = (int) std::lround (p[wf_stereo_mode]);
        for (size_t i = 0; i < 3; ++i)
            stereoWeights[i] += stereoK * ((mode == (int) i ? 1.0f : 0.0f) - stereoWeights[i]);
        if (! active)
        {
            // Bypass cheap: niente BBD, mantieni LFO e pesi caldi per riattivazione pulita.
            return input;
        }
        std::array<float, 2> output {};
        const auto normal = lfo.value ((int) std::lround (p[wf_wave]));
        const auto coefficients = SVFilter::coefficients (p[wf_filter], 0.707f, sampleRate);
        const auto level = db (p[wf_out_level]);
        for (size_t c = 0; c < 2; ++c)
        {
            const auto modulation = c == 0 ? normal : normal * (1 - 2*stereoWeights[0]);
            const auto desiredMs = lerp (analog::wfChorusMs, analog::wfVibratoMs, p[wf_mode])
                + lerp (analog::wfChorusDepthMs, analog::wfVibratoDepthMs, p[wf_mode]) * depth * modulation;
            const auto clock = std::clamp (analog::mn3101ClockHz (analog::mn3101OscillatorHz (desiredMs)),
                                           analog::wfClockMin, analog::wfClockMax);
            const auto ms = 1000*analog::wfStages/(2*clock);
            auto wet = lines[c].process (input[c], ms);
            wet = tone[c].low (wet, coefficients);
            const auto blend = lerp (input[c], wet, mix);
            const auto dw = c == 0 ? wet : input[c];
            const auto effected = lerp (blend, dw, stereoWeights[1]) * level;
            output[c] = effected; // active=1 → niente lerp finale
        }
        return output;
    }
    float phase() const noexcept { return (float) lfo.phase; }
private:
    float stereoK = 0;
    double sampleRate = 48000;
    std::array<BBDModel, 2> lines;
    std::array<SVFilter, 2> tone {};
    std::array<float, 3> stereoWeights {};
    MultiWaveLFO lfo;
};
}
