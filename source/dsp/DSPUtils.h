#pragma once
#include "AnalogCalibration.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace zeno
{
constexpr float pi = 3.14159265358979323846f;
inline float db (float value) noexcept { return std::pow (10.0f, value * 0.05f); }
inline float lerp (float a, float b, float t) noexcept { return a + (b - a) * t; }
inline float logMap (float a, float b, float t) noexcept { return a * std::pow (b / a, t); }
inline float safe (float x) noexcept { return std::isfinite (x) ? std::clamp (x, -32.0f, 32.0f) : 0.0f; }
inline float limit (float x) noexcept
{
    const auto a = std::abs (x);
    return a <= 1.0f ? x : std::copysign (1.0f + 0.5f * std::tanh ((a - 1.0f) * 2.0f), x);
}

class BBDLine
{
public:
    void prepare (double rate, double seconds)
    {
        data.assign ((size_t) std::ceil (rate * seconds) + 8, 0.0f);
        write = valid = 0;
    }
    // Reset logico O(1): nessun fill del grande buffer nel callback.
    void reset() noexcept { valid = 0; }
    void push (float x) noexcept
    {
        data[write] = x;
        if (++write == data.size()) write = 0;
        valid = std::min (valid + 1, data.size());
    }
    float read (float delay) const noexcept
    {
        delay = std::clamp (delay, 2.0f, (float) data.size() - 4.0f);
        const auto whole = (size_t) delay;
        const auto t = delay - (float) whole;
        auto at = [this] (size_t age)
        {
            if (age > valid) return 0.0f;
            return data[write >= age ? write - age : data.size() - (age - write)];
        };
        const auto a = at (whole - 1), b = at (whole), c = at (whole + 1), d = at (whole + 2);
        return b + 0.5f * t * (c - a + t * (2*a - 5*b + 4*c - d + t * (3*(b-c) + d-a)));
    }
private:
    std::vector<float> data;
    size_t write = 0, valid = 0;
};

struct OnePole
{
    float state = 0;
    float k = 0;
    void prepare (float hz, double rate) noexcept
    {
        k = 1.0f - std::exp (-2.0f * pi * std::min (hz, (float) rate * 0.45f) / (float) rate);
    }
    // Ottimizzato: usa k precalcolato.
    float low (float x) noexcept
    {
        state += k * (x - state);
        return state;
    }
    // Backward-compat: calcola k al volo (per call site non migrati).
    float low (float x, float hz, double rate) noexcept
    {
        const auto k2 = 1.0f - std::exp (-2.0f * pi * std::min (hz, (float) rate * 0.45f) / (float) rate);
        state += k2 * (x - state);
        return state;
    }
};

// TPT SVF: coefficienti scalari, nessun cambio di shared_ptr/IIR::Coefficients in audio.
struct SVFilter
{
    float s1 = 0, s2 = 0;
    struct Coefficients { float g, a; };
    static Coefficients coefficients (float hz, float q, double rate) noexcept
    {
        const auto g = std::tan (pi * std::clamp (hz, 10.0f, (float) rate * 0.43f) / (float) rate);
        const auto k = 1.0f / q, a = 1.0f / (1.0f + g * (g + k));
        return { g, a };
    }
    float low (float x, Coefficients coefficients) noexcept
    {
        const auto g = coefficients.g, a = coefficients.a;
        const auto v1 = a * (s1 + g * (x - s2));
        const auto v2 = s2 + g * v1;
        s1 = safe (2*v1 - s1); s2 = safe (2*v2 - s2);
        return v2;
    }
    float low (float x, float hz, float q, double rate) noexcept
    {
        return low (x, coefficients (hz, q, rate));
    }
};

struct MultiWaveLFO
{
    double phase = 0;
    uint32_t seed = 0x13572468;
    float target = 0, random = 0;
    float noise() noexcept
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        return (float) (seed & 0x00ffffff) / 8388608.0f - 1.0f;
    }
    void advance (float hz, double rate) noexcept
    {
        phase += hz / rate;
        if (phase >= 1.0) { phase -= 1.0; target = noise(); }
        random += (1.0f - std::exp (-8.0f * hz / (float) rate)) * (target - random);
    }
    float value (int wave, bool opposite = false) const noexcept
    {
        const auto p = (float) phase;
        const auto v = wave == 0 ? std::sin (2*pi*p)
                     : wave == 1 ? 1.0f - 4.0f * std::abs (p - 0.5f) : random;
        return opposite ? -v : v;
    }
};

struct Compander
{
    double envelope = 0, coefficient = 0;
    void prepare (double rate) noexcept
    {
        envelope = 0;
        coefficient = 1 - std::exp (-1 / (analog::rectifierSeconds * rate));
    }
    double detect (double x) noexcept
    {
        envelope += coefficient * (std::abs (x) - envelope);
        return std::max (analog::envelopeFloor, envelope);
    }
    // Rettificatore sull'uscita del compressore: risoluzione implicita del gain cell.
    // Grey-box 2:1 / 1:2; il circuito SA571 completo richiede rete RC e livelli misurati.
    float compress (float x) noexcept
    {
        const auto previous = (1-coefficient)*envelope;
        envelope = 0.5*(previous + std::sqrt (previous*previous + 4*coefficient*std::abs (x)));
        return (float) (x / std::max (analog::envelopeFloor, envelope));
    }
    float expand (float x) noexcept { return (float) (x * detect (x)); }
};
}
