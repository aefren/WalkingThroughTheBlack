// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// Independent software buffers: playing one favourite never stops another.
// All calls belong to the game/UI thread; no game pointer enters the audio layer.
namespace MarkerAudio
{
    bool Prepare(unsigned voice, unsigned tag);
    bool Update(unsigned voice, float pan, float pitch, float volume, bool play);
    void Stop(unsigned voice);
    void Remove(unsigned voice);
    void StopAll();
    void Reset();
}
