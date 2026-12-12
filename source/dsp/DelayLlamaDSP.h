#pragma once
#include "BBDModel.h"
#include "../parameters/ParameterIDs.h"

namespace zeno
{
class DelayLlamaDSP
{
public:
    void prepare (double rate, const Values& p)
    {
        sampleRate = rate;
        for (size_t c = 0; c < 2; ++c)
            lines[c].prepare (rate, 0.65, analog::dlStages, analog::dlPreHz, analog::dlPostHz,
                              2, c == 0 ? 0x24681357u : 0x76543210u);
        filter = {}; feedbackLow = {}; feedbackHigh = {}; lfo = {}; randomLfo = {};
        gateK = 1.0f - std::exp (-1.0f / (0.015f * (float) rate));
        timeK = 1.0f - std::exp (-1.0f / (0.045f * (float) rate));
        lowCoeffs = SVFilter::coefficients (analog::dlFeedbackLowHz, 0.707f, rate);
        for (auto& f : feedbackHigh) f.prepare (analog::dlFeedbackHighHz, rate);
        cleared = false;
        previousTime = { p[dl_time_l], p[dl_time_r] };
        time = previousTime;
        tapped = { false, false };
        sampleClock = lastTap = 0; tapCount = 0; beatMs = 500;
        previousTrigger = false; previousSync = false;
        wetGate = p[dl_active]; enabled = p[dl_active] > 0.5f;
        feedback = {}; silentSamples = 0;
    }
    void beginBlock (const Values& target, double bpm, unsigned taps = 0) noexcept
    {
        enabled = target[dl_active] > 0.5f;
        const auto sync = target[dl_sync_host] > 0.5f;
        if (sync && ! previousSync) tapped = { true, true };
        previousSync = sync;
        if (sync && std::isfinite (bpm) && bpm > 0)
            beatMs = (float) std::clamp (60000.0 / bpm, 80.0, 2400.0);
        for (size_t c = 0; c < 2; ++c)
        {
            const auto v = target[c == 0 ? dl_time_l : dl_time_r];
            if (v != previousTime[c] && target[exp_dl_enable] < 0.5f) tapped[c] = false;
            previousTime[c] = v;
        }
        const auto trigger = target[dl_tap_trigger] > 0.5f;
        if (trigger && ! previousTrigger) ++taps;
        previousTrigger = trigger;
        if (taps > 0) tap();
    }
    void tap() noexcept
    {
        const auto elapsed = (float) ((double) (sampleClock - lastTap) * 1000.0 / sampleRate);
        if (tapCount == 0 || elapsed > 2400 || elapsed < 80) tapCount = 1;
        else
        {
            if (tapCount == 1) firstInterval = elapsed;
            if (++tapCount >= 3)
            {
                beatMs = 0.5f * (firstInterval + elapsed);
                tapped = { true, true }; tapCount = 0;
            }
        }
        lastTap = sampleClock;
    }
    std::array<float, 2> process (std::array<float, 2> input, const Values& p) noexcept
    {
        ++sampleClock;
        enabled = p[dl_active] > 0.001f;
        const auto trails = p[dl_trails] > 0.5f;
        const auto activeOrTrails = enabled || trails;

        wetGate += gateK * ((activeOrTrails ? 1.0f : 0.0f) - wetGate);
        if (! activeOrTrails && wetGate < 0.00001f && ! cleared) clearLines();

        // Mantieni sempre LFO caldi per riattivazione pulita.
        lfo.advance (logMap (0.1f, 8, p[dl_mod_speed]*0.01f), sampleRate);
        randomLfo.advance (0.7f, sampleRate);

        // Bypass cheap: se non enabled e non trails, salta tutto il BBD.
        if (! activeOrTrails) return input;

        // Sleep solo dopo il reset originale delle code. Clock, tempi e RNG avanzano.
        const bool sleeping = ! enabled && silentSamples > (uint64_t) sampleRate;
        const auto tone = sleeping ? SVFilter::Coefficients {}
                                   : SVFilter::coefficients (p[dl_filter], 0.707f, sampleRate);
        std::array<float, 2> wet {};
        for (size_t c = 0; c < 2; ++c)
        {
            const auto side = c == 0;
            constexpr float subdivision[] { 0.5f, 1, 0.75f };
            const auto div = subdivision[std::clamp ((int) std::lround (p[side ? dl_sub_l : dl_sub_r]), 0, 2)];
            float ms = tapped[c] ? beatMs * div : p[side ? dl_time_l : dl_time_r];
            if (p[exp_dl_enable] > 0.001f)
            {
                const auto pedal = p[exp_dl_value]*0.01f;
                const auto expTime = p[exp_dl_mode] < 0.5f ? logMap (20, 600, pedal)
                    : ms * std::pow (2.0f, -pedal / 12.0f);
                ms = lerp (ms, expTime, p[exp_dl_enable]);
            }
            const auto route = (int) std::lround (p[dl_mod_routing]);
            if (p[dl_mod_depth] > 0.001f && (route == 1 || route == (side ? 0 : 2)))
            {
                switch ((int) std::lround (p[dl_mod_type]))
                {
                    case 0: ms += 5.0f * p[dl_mod_depth]*0.01f * lfo.value (0); break;
                    case 1:
                    {
                        constexpr float patterns[3][4] { { 0, 7, 0, -5 }, { 0, 12, 7, 12 }, { 0, -12, 0, 12 } };
                        const auto pattern = std::clamp ((int) (p[dl_mod_speed] * 0.03f), 0, 2);
                        const auto step = std::min (3, (int) ((sampleClock % (uint64_t) (sampleRate * 2))
                                                            * 4 / (sampleRate * 2)));
                        ms *= std::pow (2.0f, -patterns[pattern][step] / 12.0f);
                        break;
                    }
                    default: ms *= 1 + 0.12f * randomLfo.value (2); break;
                }
            }
            ms = std::clamp (ms, 20.0f, 600.0f);
            time[c] += timeK * (ms - time[c]);
            if (sleeping)
            {
                lines[c].advanceSilent();
                continue;
            }
            auto repeats = p[side ? dl_repeats_l : dl_repeats_r] * 0.01f * p[side ? dl_trim_rep_l : dl_trim_rep_r];
            repeats += 0.35f * p[dl_tap_hold_fb];
            if (! enabled)
            {
                const auto trim = p[side ? dl_trim_trails_l : dl_trim_trails_r];
                repeats = std::min (0.995f, std::pow (std::min (repeats, 0.98f), 1.0f / trim));
            }
            const auto in = enabled ? input[c] : 0.0f;
            auto delayed = lines[c].process (in + feedback[c] * repeats, time[c]);
            delayed = filter[c].low (delayed, tone);
            auto repeated = feedbackLow[c].low (delayed, lowCoeffs);
            repeated -= feedbackHigh[c].low (repeated);
            feedback[c] = safe (repeated);
            wet[c] = delayed * std::pow (p[side ? dl_level_l : dl_level_r]*0.01f, 2.0f) * wetGate;
        }
        if (! sleeping)
        {
            cleared = false;
            if (! enabled && std::max (std::abs (feedback[0]), std::abs (feedback[1])) < 1e-9f)
                ++silentSamples;
            else silentSamples = 0;
            if (silentSamples > (uint64_t) sampleRate) clearLines();
        }
        const auto kill = (int) std::lround (p[dl_kill_dry]);
        const auto dryL = (kill == 1 || kill == 2) ? 1 - p[dl_active] : 1;
        const auto dryR = (kill == 2 || kill == 3) ? 1 - p[dl_active] : 1;
        return { input[0]*dryL + wet[0] + wet[1]*p[dl_left_routing], input[1]*dryR + wet[1] };
    }
    float getBeatMs() const noexcept { return beatMs; }
    float getTime (size_t c) const noexcept { return time[c]; }
    bool isTapped (size_t c) const noexcept { return tapped[c]; }
    void restoreTempo (float ms, bool left, bool right) noexcept
    {
        beatMs = std::clamp (ms, 80.0f, 2400.0f); tapped = { left, right };
        tapCount = 0;
    }
private:
    void clearLines() noexcept
    {
        for (auto& line : lines) line.reset();
        feedback = {}; filter = {}; feedbackLow = {};
        for (auto& f : feedbackHigh) f.state = 0;
        cleared = true;
    }
    bool cleared = false;
    float gateK = 0, timeK = 0;
    SVFilter::Coefficients lowCoeffs {};
    double sampleRate = 48000;
    std::array<BBDModel, 2> lines;
    std::array<SVFilter, 2> filter {}, feedbackLow {};
    std::array<OnePole, 2> feedbackHigh {};
    std::array<float, 2> feedback {}, time {}, previousTime {};
    std::array<bool, 2> tapped {};
    MultiWaveLFO lfo, randomLfo;
    uint64_t sampleClock = 0, lastTap = 0, silentSamples = 0;
    int tapCount = 0;
    float firstInterval = 500, beatMs = 500, wetGate = 0;
    bool enabled = false, previousTrigger = false, previousSync = false;
};
}
