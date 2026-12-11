#pragma once

namespace zeno::analog
{
// Valori grey-box, non BOM Zenotron: provenienza e limiti in docs/DSP_MODELS.md.
inline constexpr double voltsPerFullScale = 4.0;
inline constexpr double diodeIs = 2.52e-9, diodeNvt = 1.73 * 0.02585;
inline constexpr double groundResistance = 4700, feedbackCapacitance = 51e-12;
inline constexpr double openLoopGain = 100000, gbwHz = 3e6, slewVoltsPerSecond = 1e6;
inline constexpr float tdFullHz = 30, tdTraditionalHz = 720, tdPostHz = 5500, tdDcHz = 5;
inline constexpr double rectifierSeconds = 0.020, envelopeFloor = 0.0001;
// Waterfall: Xvive MN3007 + driver MN3101, scelti dall'utente.
inline constexpr float wfStages = 1024, wfChorusMs = 12, wfVibratoMs = 12;
inline constexpr float wfChorusDepthMs = 3, wfVibratoDepthMs = 6.8f;
inline constexpr float wfClockMin = 10000, wfClockMax = 100000;
constexpr float clockHz (float stages, float ms) noexcept { return 1000*stages/(2*ms); }
constexpr float mn3101OscillatorHz (float ms) noexcept { return 2*clockHz (wfStages, ms); }
constexpr float mn3101ClockHz (float oscillatorHz) noexcept { return oscillatorHz*0.5f; }
inline constexpr float wfPreHz = 10500, wfPostHz = 10500;
// 3 x 4096 è solo un'ipotesi di calibrazione; non identifica chip o clock reali.
inline constexpr float dlStages = 12288, dlPreHz = 6000, dlPostHz = 5000;
inline constexpr float dlFeedbackLowHz = 3500, dlFeedbackHighHz = 80;
inline constexpr float clockBandwidthRatio = 0.4f, bbdDrive = 0.4f;
inline constexpr float noiseAmplitude = 0.00005623f;
}
