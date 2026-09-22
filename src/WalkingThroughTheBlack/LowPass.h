// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <cstddef>

// Stateful one-pole low-pass for the mono 16-bit PCM used by sonar sounds.
// This module does not choose a cutoff or attach itself to an audio owner.
namespace LowPass
{
    struct State
    {
        double previous;
        bool primed;
        State() : previous(0.0), primed(false) {}
    };

    void Reset(State& state);

    // Returns the per-sample smoothing coefficient. A cutoff at or above
    // Nyquist is a deliberate bypass and returns 1. Invalid inputs return 0.
    double Coefficient(unsigned sampleRate, double cutoffHz);

    // Filters signed 16-bit little-endian PCM in place. State may be retained
    // across adjacent blocks. The first sample after Reset seeds the filter,
    // avoiding a synthetic fade-in at the beginning of a sonar pulse.
    bool ProcessPcm16(char* samples, size_t byteCount, unsigned sampleRate,
                      double cutoffHz, State& state);
}
