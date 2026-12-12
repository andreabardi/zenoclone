#pragma once
#include "DSPUtils.h"

namespace zeno
{
// Delay frazionario + colore dipendente dal clock; non simulazione condensatore per condensatore.
class BBDModel
{
public:
    void prepare (double rate, double seconds, float stageCount, float preHz, float postHz,
                  float emphasisGain, uint32_t seed)
    {
        sampleRate = rate; stages = stageCount; pre = preHz; post = postHz; gain = emphasisGain;
        line.prepare (rate, seconds);
        compressor.prepare (rate); expander.prepare (rate);
        aa = {}; reconstruction = {}; noiseFilter = {}; random = {}; random.seed = seed;
        preState = deInput = deOutput = 0;
        emphasisPole = std::exp (-2.0 * pi * 3000 / rate);
        activityCoefficient = 1-std::exp (-1.0/(0.020*rate));
        noiseFilter.prepare (1200, rate);
        activity = 0;
    }
    void reset() noexcept
    {
        line.reset(); aa = {}; reconstruction = {}; noiseFilter.state = 0;
        compressor.envelope = expander.envelope = 0;
        preState = deInput = deOutput = activity = 0;
    }
    // Durante il reset continuo solo il generatore di rumore conserva lo stato.
    void advanceSilent() noexcept { random.noise(); }
    float process (float input, float ms) noexcept
    {
        const auto clock = analog::clockHz (stages, ms);
        const auto bandwidth = clock * analog::clockBandwidthRatio;
        preState += (1-emphasisPole)*(input-preState);
        auto x = compressor.compress ((float) (gain*input - (gain-1)*preState));
        const auto preCoefficients = SVFilter::coefficients (std::min (pre, bandwidth), 0.70710678f, sampleRate);
        for (auto& f : aa) x = f.low (x, preCoefficients);
        x = std::tanh (analog::bbdDrive*x) / analog::bbdDrive;
        line.push (x);
        auto wet = line.read (ms * 0.001f * (float) sampleRate);
        // Rumore elettronico colorato, non una sinusoide di clock che aliaserebbe in banda.
        activity += activityCoefficient * (std::abs (x)-activity);
        wet += noiseFilter.low (random.noise())
            * analog::noiseAmplitude * std::min (1.0f, ms/600) * (float) std::min (1.0, activity*100);
        const auto postCoefficients = SVFilter::coefficients (std::min (post, bandwidth), 0.70710678f, sampleRate);
        for (auto& f : reconstruction)
            wet = f.low (wet, postCoefficients);
        const auto expanded = expander.expand (wet);
        const auto b0 = 1 + (gain-1)*emphasisPole;
        const auto result = (expanded-emphasisPole*deInput + gain*emphasisPole*deOutput)/b0;
        deInput = expanded; deOutput = result;
        return safe ((float) result);
    }
private:
    double sampleRate = 48000, gain = 1, emphasisPole = 0;
    double activityCoefficient = 0;
    double preState = 0, deInput = 0, deOutput = 0, activity = 0;
    float stages = 1024, pre = 10500, post = 10500;
    BBDLine line;
    Compander compressor, expander;
    std::array<SVFilter, 2> aa {}, reconstruction {};
    OnePole noiseFilter;
    MultiWaveLFO random;
};
}
