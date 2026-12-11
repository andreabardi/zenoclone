#pragma once
#include "ParameterIDs.h"
namespace zeno
{
inline constexpr std::array<const char*, 32> presetNames {
    "Init / Bypass", "Rhodes / Warm Drive", "Rhodes / Stereo Chorus", "Rhodes / Slow Echo",
    "Rhodes / Full Ensemble", "Rhodes / Filter Motion", "Rhodes / Vibrato", "Rhodes / Dark Slap",
    "Synth / Wide Pad", "Synth / Triangle Drift", "Synth / Tape Wobble", "Synth / Resonant Sweep",
    "Synth / Dual Pulse", "Synth / Octave Steps", "Synth / Random Echo", "Synth / Linked Chorus",
    "Guitar / Traditional", "Guitar / High Gain", "Guitar / Funk Filter", "Guitar / Clean Chorus",
    "Guitar / Dotted Echo", "Guitar / Slapback", "Bass / Parallel Drive", "Bass / Slow Movement",
    "Studio / Stereo Return", "Studio / Left Return", "Studio / Right Return", "Studio / Dual Rhythm",
    "Studio / Vibrato Insert", "Studio / Dry Wet Split", "Studio / Long Trails", "Studio / Pitch Echo"
};
inline Values factoryPreset (size_t index)
{
    auto p = defaults();
    switch (index)
    {
        case 0: break;
        case 1: p[td_active]=1; p[td_mix]=45; p[td_gain]=22; break;
        case 2: p[wf_active]=1; break;
        case 3: p[dl_active]=1; p[dl_time_l]=420; p[dl_time_r]=560; p[dl_filter]=1800; break;
        case 4: p[td_active]=p[wf_active]=p[dl_active]=1; p[td_mix]=30; break;
        case 5: p[td_active]=p[td_fmod_active]=1; p[td_mix]=60; p[td_fmod_speed]=0.3f; break;
        case 6: p[wf_active]=p[wf_mode]=1; p[wf_mix]=100; p[wf_depth]=25; break;
        case 7: p[dl_active]=1; p[dl_time_l]=90; p[dl_time_r]=125; p[dl_filter]=1200; break;
        case 8: p[wf_active]=1; p[wf_mix]=65; p[wf_depth]=65; p[wf_speed]=0.2f; break;
        case 9: p[wf_active]=p[wf_wave]=1; p[wf_speed]=0.4f; break;
        case 10: p[wf_active]=1; p[wf_wave]=2; p[wf_depth]=30; break;
        case 11: p[td_active]=p[td_fmod_active]=1; p[td_fmod_res]=75; p[td_mix]=50; break;
        case 12: p[dl_active]=1; p[dl_time_l]=250; p[dl_time_r]=375; break;
        case 13: p[dl_active]=p[dl_mod_type]=1; p[dl_mod_depth]=100; break;
        case 14: p[dl_active]=1; p[dl_mod_type]=2; p[dl_mod_depth]=100; break;
        case 15: p[wf_active]=1; p[wf_stereo_mode]=2; break;
        case 16: p[td_active]=p[td_voicing]=1; p[td_gain]=45; break;
        case 17: p[td_active]=p[td_high_gain]=p[td_voicing]=1; p[td_level]=35; break;
        case 18: p[td_active]=p[td_fmod_active]=p[td_voicing]=1; p[td_fmod_speed]=3; break;
        case 19: p[wf_active]=1; p[wf_depth]=30; p[wf_speed]=1.2f; break;
        case 20: p[dl_active]=1; p[dl_time_l]=400; p[dl_time_r]=300; break;
        case 21: p[dl_active]=1; p[dl_time_l]=80; p[dl_time_r]=100; p[dl_repeats_l]=p[dl_repeats_r]=15; break;
        case 22: p[td_active]=1; p[td_mix]=25; p[td_gain]=60; break;
        case 23: p[wf_active]=1; p[wf_speed]=0.15f; p[wf_mix]=25; break;
        case 24: p[dl_active]=1; p[dl_kill_dry]=2; break;
        case 25: p[dl_active]=1; p[dl_kill_dry]=1; p[dl_left_routing]=1; break;
        case 26: p[dl_active]=1; p[dl_kill_dry]=3; break;
        case 27: p[dl_active]=1; p[dl_time_l]=240; p[dl_time_r]=360; p[dl_repeats_l]=p[dl_repeats_r]=65; break;
        case 28: p[wf_active]=p[wf_mode]=1; p[wf_mix]=100; p[wf_depth]=15; break;
        case 29: p[wf_active]=1; p[wf_stereo_mode]=1; break;
        case 30: p[dl_active]=1; p[dl_repeats_l]=p[dl_repeats_r]=85; p[dl_trim_trails_l]=p[dl_trim_trails_r]=1.5f; break;
        case 31: p[dl_active]=p[dl_mod_type]=1; p[dl_mod_depth]=100; p[dl_mod_speed]=85; break;
        default: break;
    }
    return p;
}
}
