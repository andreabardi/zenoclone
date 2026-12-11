#pragma once
#include "AnalogCalibration.h"
#include <algorithm>
#include <cmath>

namespace zeno
{
struct DiodeFeedback
{
    double voltage = 0, output = 0, dc = 0;
    double dcCoeff = 0, slewPerSample = 0;

    void prepare (double rate) noexcept
    {
        dcCoeff = 1 - std::exp (-2 * 3.141592653589793 * analog::tdDcHz / rate);
        slewPerSample = analog::slewVoltsPerSecond / rate;
    }

    // d/Rf + C*dd/dt + Is*(exp(d/nVT)-exp(-d/2nVT)) = Vin/Rg.
    // Topologia non invertente di riferimento, non schema verificato TubeDreamer.
    double process (double input, double gain, double rate) noexcept
    {
        using namespace analog;
        const auto vin = input * voltsPerFullScale;
        gain /= 1.0 + gain / openLoopGain;
        const auto resistance = std::max (1.0, (gain - 1.0) * groundResistance);
        const auto conductance = 1.0 / resistance + feedbackCapacitance * rate;
        const auto source = vin / groundResistance + feedbackCapacitance * rate * voltage;
        const auto bound = source >= 0 ? diodeNvt*std::log1p (source/diodeIs)
                                       : -2*diodeNvt*std::log1p (-source/diodeIs);
        double lo = std::min (0.0, bound), hi = std::max (0.0, bound);
        double d = std::clamp (voltage, lo, hi);
        for (int iteration = 0; iteration < 16; ++iteration)
        {
            const auto positive = std::exp (d / diodeNvt);
            const auto negative = std::exp (-d / (2 * diodeNvt));
            const auto residual = conductance*d + diodeIs*(positive-negative) - source;
            if (std::abs (residual) < 1e-9) break;
            if (residual > 0) hi = d; else lo = d;
            const auto derivative = conductance + diodeIs/diodeNvt*(positive + 0.5*negative);
            const auto next = d - residual / derivative;
            d = next > lo && next < hi ? next : 0.5*(lo+hi);
        }
        voltage = d;
        const auto desired = std::clamp (vin + d, -4.5, 4.5);
        const auto pole = 1 - std::exp (-2 * 3.141592653589793 * gbwHz / (gain * rate));
        output += std::clamp (pole*(desired-output), -slewPerSample, slewPerSample);
        dc += dcCoeff * (output - dc);
        return (output - dc) / voltsPerFullScale;
    }
};
}