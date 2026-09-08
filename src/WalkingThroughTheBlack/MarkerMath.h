// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <cmath>

namespace MarkerMath
{
    inline float Clamp(float value, float low, float high)
    {
        return value < low ? low : value > high ? high : value;
    }

    struct Mix
    {
        float pan;       // -1..1, angular stereo energy balance
        float pitch;     // playback frequency ratio, one octave either way
        float volume;    // linear amplitude, 0.1..1 for a live marker
        unsigned interval;
    };

    // Stereo angular law used by Godot 4.6 AudioStreamPlayer3D. At strength
    // 1 the side opposite a source at 3/9 o'clock is silent; at strength 0
    // both channels are equal. Height is deliberately absent from this cue.
    inline float AngularPan(float distance, float lateral, float strength)
    {
        if (distance <= 0.0f) return 0.0f;
        const float oppositeGain = 1.0f - Clamp(strength, 0.0f, 1.0f);
        const float oppositeEnergy = oppositeGain * oppositeGain;
        const float separation = (1.0f - oppositeEnergy) / (1.0f + oppositeEnergy);
        return Clamp(lateral / distance, -1.0f, 1.0f) * separation;
    }

    inline Mix Calculate(float distance, float lateral, float forward,
                         float panningStrength, float pitchScale, unsigned pitchDistanceMetres,
                         unsigned fadeMetres, unsigned nearMetres,
                         unsigned nearMs, unsigned farMs)
    {
        Mix mix;
        mix.pan = AngularPan(distance, lateral, panningStrength);
        // pitch_scale is the base rate multiplier, as in Godot. The signed
        // distance cue is ours; clamp the combined pitch to one octave.
        const float baseOctaves = std::log(pitchScale) / std::log(2.0f);
        const float octaves = Clamp(baseOctaves + forward / pitchDistanceMetres, -1.0f, 1.0f);
        mix.pitch = std::pow(2.0f, octaves);
        // Distance must not silence a live favourite: retain a 0.1 floor.
        mix.volume = Clamp(1.0f - distance / (10.0f * fadeMetres), 0.1f, 1.0f);
        mix.interval = distance <= nearMetres ? nearMs : farMs;
        return mix;
    }

    // DirectSound uses hundredths of a decibel, not a percentage. Convert
    // linear gain instead of multiplying a percentage by its 10,000 range.
    inline long Attenuation(float gain)
    {
        return gain <= 0.0f ? -10000L :
            static_cast<long>(Clamp(2000.0f * std::log10(gain), -10000.0f, 0.0f));
    }
    // Constant-power stereo: left^2 + right^2 = 1. DirectSound attenuates
    // only the quieter channel with SetPan, so SetVolume must also include
    // the louder channel's gain. Otherwise the centre would be 3 dB louder.
    inline float PanGain(float pan)
    {
        return std::sqrt((1.0f + std::fabs(Clamp(pan, -1.0f, 1.0f))) * 0.5f);
    }
    inline long Balance(float pan)
    {
        const float magnitude = std::fabs(Clamp(pan, -1.0f, 1.0f));
        const long quietChannel = Attenuation(std::sqrt((1.0f - magnitude) / (1.0f + magnitude)));
        return pan < 0.0f ? quietChannel : -quietChannel;
    }
}
