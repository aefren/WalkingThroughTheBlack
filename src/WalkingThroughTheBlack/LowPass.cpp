// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "LowPass.h"
#include <cmath>
#include <float.h>

namespace
{
    const double Pi = 3.14159265358979323846;

    short ReadSample(const char* bytes)
    {
        const unsigned low = static_cast<unsigned char>(bytes[0]);
        const unsigned high = static_cast<unsigned char>(bytes[1]);
        return static_cast<short>(low | (high << 8));
    }

    void WriteSample(char* bytes, short sample)
    {
        const unsigned value = static_cast<unsigned short>(sample);
        bytes[0] = static_cast<char>(value & 0xff);
        bytes[1] = static_cast<char>((value >> 8) & 0xff);
    }

    short RoundedSample(double value)
    {
        if (value > 32767.0) return 32767;
        if (value < -32768.0) return -32768;
        return static_cast<short>(value < 0.0 ? std::ceil(value - 0.5) :
                                                   std::floor(value + 0.5));
    }
}

namespace LowPass
{
    void Reset(State& state)
    {
        state.previous = 0.0;
        state.primed = false;
    }

    double Coefficient(unsigned sampleRate, double cutoffHz)
    {
        if (sampleRate == 0 || cutoffHz <= 0.0 || !_finite(cutoffHz)) return 0.0;
        const double nyquist = static_cast<double>(sampleRate) * 0.5;
        if (cutoffHz >= nyquist) return 1.0;
        // Solve |H(exp(j*w))|^2 = 1/2 for y += alpha * (x-y).
        // Unlike the exponential approximation this places -3 dB at cutoffHz,
        // including when pitch compensation raises the source cutoff.
        const double sine = std::sin(Pi * cutoffHz / sampleRate);
        const double d = 2.0 * sine * sine;
        return std::sqrt(d * (d + 2.0)) - d;
    }

    bool ProcessPcm16(char* samples, size_t byteCount, unsigned sampleRate,
                      double cutoffHz, State& state)
    {
        if ((samples == NULL && byteCount != 0) || (byteCount & 1) != 0) return false;
        const double coefficient = Coefficient(sampleRate, cutoffHz);
        if (coefficient <= 0.0) return false;
        for (size_t at = 0; at < byteCount; at += 2)
        {
            const double input = ReadSample(samples + at);
            if (!state.primed)
            {
                state.previous = input;
                state.primed = true;
            }
            else
                state.previous += coefficient * (input - state.previous);
            WriteSample(samples + at, RoundedSample(state.previous));
        }
        return true;
    }
}
