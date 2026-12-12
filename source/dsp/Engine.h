#pragma once
#include "TubedreamerDSP.h"
#include "WaterfallDSP.h"
#include "DelayLlamaDSP.h"

namespace zeno
{
class Engine
{
public:
    void prepare (double rate, const Values& values)
    {
        sampleRate = rate;
        current = target = values;
        movingCount = 0;
        voicing = values[td_voicing]; leftRoute = values[dl_left_routing]; pad = 1;
        coefficient = 1 - std::exp (-1.0f / (0.015f * (float) rate));
        td.prepare (rate); wf.prepare (rate); dl.prepare (rate, values);
        routing = { 1, 0, 0 };
    }
    void beginBlock (const Values& values, double bpm, unsigned taps = 0) noexcept
    {
        for (size_t i = 0; i < parameterCount; ++i)
        {
            if (values[i] == target[i]) continue;
            target[i] = values[i];
            if (specs[i].kind == Kind::continuous || specs[i].kind == Kind::boolean)
            {
                if (std::find (moving.begin(), moving.begin() + movingCount, i) == moving.begin() + movingCount)
                    moving[movingCount++] = i;
            }
            else current[i] = values[i];
        }
        dl.beginBlock (target, bpm, taps);
    }
    std::array<float, 2> process (std::array<float, 2> input) noexcept
    {
        for (size_t j = 0; j < movingCount;)
        {
            const auto i = moving[j];
            const float previous = current[i];
            current[i] += coefficient * (target[i] - previous);
            if (current[i] == previous) moving[j] = moving[--movingCount];
            else ++j;
        }
        // Voicing e routing discreti crossfadati; nessuna riallocazione al cambio oversampling.
        current[td_voicing] = voicing += coefficient * (target[td_voicing] - voicing);
        current[dl_left_routing] = leftRoute += coefficient * (target[dl_left_routing] - leftRoute);
        input[0] = safe (input[0]); input[1] = safe (input[1]);
        for (size_t i = 0; i < 3; ++i)
            routing[i] += coefficient * (((int) target[global_in_mode] == (int) i ? 1.0f : 0.0f) - routing[i]);
        const auto sum = (input[0] + input[1]) * 0.5f;
        const std::array<float, 2> routed {
            input[0]*(routing[0] + routing[1]) + sum*routing[2],
            input[1]*routing[0] + input[0]*routing[1] + sum*routing[2] };
        const auto any = std::max ({ current[td_active], current[wf_active], current[dl_active] });
        constexpr float pads[] { 1, 0.31622777f, 0.12589254f };
        pad += coefficient * (lerp (1, pads[(int) target[global_in_pad]], any) - pad);
        auto out = dl.process (wf.process (td.process ({ routed[0]*pad, routed[1]*pad }, current), current), current);
        const auto outputTrim = db (current[global_out_trim]);
        for (auto& x : out) x = limit (safe (x * outputTrim));
        return out;
    }
    int latency() const noexcept { return td.getLatency(); }
    float waterfallPhase() const noexcept { return wf.phase(); }
    DelayLlamaDSP dl;
private:
    double sampleRate = 48000;
    float coefficient = 0.001f, voicing = 0, leftRoute = 0, pad = 1;
    Values current {}, target {};
    std::array<size_t, parameterCount> moving {};
    size_t movingCount = 0;
    std::array<float, 3> routing {};
    TubedreamerDSP td;
    WaterfallDSP wf;
};
}
