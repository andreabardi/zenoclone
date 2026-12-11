#pragma once
#include <array>

namespace zeno
{
enum class Kind { continuous, choice, boolean, trigger };
struct ParameterSpec
{
    const char* id;
    const char* name;
    Kind kind;
    float min, max, initial;
    const char* choices;
    bool exponential = false;
};

// Unica mappa pubblica: sezione 4 v2.0. Percentuali in 0..100, frequenze in Hz.
#define ZENO_PARAMETERS(X) \
 X(global_in_pad, "Level Match", choice, 0, 2, 0, "0 dB|-10 dB|-18 dB", false) \
 X(global_in_mode, "Input Routing", choice, 0, 2, 0, "Stereo|Mono (L)|Mono (L+R)", false) \
 X(global_out_trim, "Output Trim", continuous, -24, 12, 0, "", false) \
 X(global_oversampling, "Oversampling", choice, 0, 2, 1, "2x|4x|8x", false) \
 X(exp_wf_enable, "EXP WF Active", boolean, 0, 1, 0, "", false) \
 X(exp_wf_assign, "EXP WF Assign", choice, 0, 2, 1, "Depth|Speed|Mix", false) \
 X(exp_wf_value, "EXP WF Pedal", continuous, 0, 100, 0, "", false) \
 X(exp_dl_enable, "EXP DL Active", boolean, 0, 1, 0, "", false) \
 X(exp_dl_mode, "EXP DL Mode", choice, 0, 1, 0, "Continuous|Pitch Bend", false) \
 X(exp_dl_value, "EXP DL Pedal", continuous, 0, 100, 0, "", false) \
 X(td_active, "TD Active", boolean, 0, 1, 0, "", false) \
 X(td_high_gain, "TD High Gain", boolean, 0, 1, 0, "", false) \
 X(td_fmod_active, "TD Filter Mod", boolean, 0, 1, 0, "", false) \
 X(td_voicing, "TD Voicing", choice, 0, 1, 0, "Full|Traditional", false) \
 X(td_gain, "TD Gain (G)", continuous, 0, 100, 35, "", false) \
 X(td_level, "TD Level (L)", continuous, 0, 100, 50, "", false) \
 X(td_filter, "TD Filter (F)", continuous, 0, 100, 50, "", false) \
 X(td_mix, "TD Mix (M)", continuous, 0, 100, 100, "", false) \
 X(td_fmod_depth, "TD Depth (D)", continuous, 0, 100, 50, "", false) \
 X(td_fmod_speed, "TD Speed (S)", continuous, 0.1f, 10, 1.5f, "", true) \
 X(td_fmod_res, "TD Resonance", continuous, 0, 100, 35, "", false) \
 X(td_trim_hg_l, "Trim HG Left", continuous, -6, 6, 0, "", false) \
 X(td_trim_hg_r, "Trim HG Right", continuous, -6, 6, 0, "", false) \
 X(wf_active, "WF Active", boolean, 0, 1, 0, "", false) \
 X(wf_wave, "WF Waveform", choice, 0, 2, 0, "Sine|Triangle|Random", false) \
 X(wf_mode, "WF Mode", choice, 0, 1, 0, "Chorus (C)|Vibrato (V)", false) \
 X(wf_stereo_mode, "WF Stereo Mode", choice, 0, 2, 0, "Opposite|Dry/Wet|Linked", false) \
 X(wf_depth, "WF Depth (D)", continuous, 0, 100, 45, "", false) \
 X(wf_speed, "WF Speed (S)", continuous, 0.08f, 14, 0.8f, "", true) \
 X(wf_filter, "WF Filter (F)", continuous, 1500, 16000, 10000, "", true) \
 X(wf_mix, "WF Mix (M)", continuous, 0, 100, 50, "", false) \
 X(wf_out_level, "WF Out Level", continuous, -6, 6, 0, "", false) \
 X(dl_active, "DL Active", boolean, 0, 1, 0, "", false) \
 X(dl_tap_trigger, "DL Tap Tempo", trigger, 0, 1, 0, "", false) \
 X(dl_tap_hold_fb, "DL Hold Feedback", boolean, 0, 1, 0, "", false) \
 X(dl_sync_host, "DL DAW Sync", boolean, 0, 1, 0, "", false) \
 X(dl_sub_l, "DL Subdiv L", choice, 0, 2, 1, "1/8|1/4|1/8.", false) \
 X(dl_sub_r, "DL Subdiv R", choice, 0, 2, 2, "1/8|1/4|1/8.", false) \
 X(dl_time_l, "DL Time L (T)", continuous, 20, 600, 320, "", true) \
 X(dl_time_r, "DL Time R (T)", continuous, 20, 600, 480, "", true) \
 X(dl_repeats_l, "DL Repeats L (R)", continuous, 0, 115, 35, "", false) \
 X(dl_repeats_r, "DL Repeats R (R)", continuous, 0, 115, 35, "", false) \
 X(dl_level_l, "DL Level L (L)", continuous, 0, 100, 50, "", false) \
 X(dl_level_r, "DL Level R (L)", continuous, 0, 100, 50, "", false) \
 X(dl_filter, "DL Filter (F)", continuous, 600, 6500, 3200, "", true) \
 X(dl_mod_type, "DL Mod Type", choice, 0, 2, 0, "VIB|PS|RND", false) \
 X(dl_mod_routing, "DL Mod Routing", choice, 0, 2, 1, "L|LR|R", false) \
 X(dl_mod_depth, "DL Mod Depth (D)", continuous, 0, 100, 0, "", false) \
 X(dl_mod_speed, "DL Mod Speed (S)", continuous, 0, 100, 30, "", false) \
 X(dl_left_routing, "DL Left Routing", choice, 0, 1, 0, "L|L+R", false) \
 X(dl_trails, "DL Trails", boolean, 0, 1, 1, "", false) \
 X(dl_kill_dry, "DL Kill Dry", choice, 0, 3, 0, "Off|L|LR|R", false) \
 X(dl_trim_rep_l, "Trim Repeats L", continuous, 0.8f, 1.2f, 1, "", false) \
 X(dl_trim_rep_r, "Trim Repeats R", continuous, 0.8f, 1.2f, 1, "", false) \
 X(dl_trim_trails_l, "Trim Trails L", continuous, 0.5f, 1.5f, 1, "", false) \
 X(dl_trim_trails_r, "Trim Trails R", continuous, 0.5f, 1.5f, 1, "", false)

enum Param : size_t
{
#define ZENO_ENUM(id, ...) id,
    ZENO_PARAMETERS(ZENO_ENUM)
#undef ZENO_ENUM
    parameterCount
};
inline constexpr std::array<ParameterSpec, parameterCount> specs {{
#define ZENO_SPEC(id, name, kind, low, high, value, choices, exp) \
    { #id, name, Kind::kind, low, high, value, choices, exp },
    ZENO_PARAMETERS(ZENO_SPEC)
#undef ZENO_SPEC
}};
#undef ZENO_PARAMETERS
using Values = std::array<float, parameterCount>;
inline Values defaults()
{
    Values result {};
    for (size_t i = 0; i < parameterCount; ++i) result[i] = specs[i].initial;
    return result;
}
}
