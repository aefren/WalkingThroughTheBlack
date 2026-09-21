// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// Independent software buffers: playing one favourite never stops another.
// All calls belong to the game/UI thread; no game pointer enters the audio layer.
namespace MarkerAudio
{
    enum Owner { Favourites, Hostiles, Combat, Fighting, Neutrals, SonarSelection, Construction, Allies };
    enum Sound { Focus1 = 1, Focus2, Focus3, Focus4, Focus5, Focus6, Focus7, Alert2, Alert3, Combat1, Dead1, Units, Item1, Building1, Building2, Ally1, SoundCount };
    bool Prepare(unsigned voice, unsigned tag, Owner owner = Favourites);
    bool Update(unsigned voice, float pan, float pitch, float volume, bool play, Owner owner = Favourites);
    void Stop(unsigned voice, Owner owner = Favourites);
    void Remove(unsigned voice, Owner owner = Favourites);
    void StopAll(Owner owner = Favourites);
    void Reset(Owner owner = Favourites);
}
