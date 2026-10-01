// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// Independent software buffers: playing one favourite never stops another.
// All calls belong to the game/UI thread; no game pointer enters the audio layer.
namespace MarkerAudio
{
    enum Owner { Favourites, Hostiles, Combat, Fighting, Neutrals, SonarSelection, Construction, Allies, Animals, Regions, SettingsPreview, Notifications };
    enum Sound { Focus1 = 1, Focus2, Focus3, Focus4, Focus5, Focus6, Focus7, Alert1, Alert2, Alert3, Combat1, Dead1, Units, Item1, Building1, Building2, Ally1, Animal1, Ping1, SoundCount };
    bool Prepare(unsigned voice, unsigned tag, Owner owner = Favourites);
    bool Update(unsigned voice, float pan, float pitch, float volume, bool play, Owner owner = Favourites);
    // Only Hostiles/Allies/Combat/Fighting/Neutrals/Animals. Latches playback frequency and the
    // audible cutoff at pulse start; later updates change pan/volume only.
    // cutoffHz=0 copies the original PCM exactly. Does not modify shared WAVs.
    bool UpdateRadar(unsigned voice, float pan, float pitch, float volume, bool play, Owner owner, unsigned cutoffHz);
    // Repeating assigned Focus sounds use the same compensated, latched filter.
    bool UpdateMarker(unsigned voice, float pan, float pitch, float volume, bool play, unsigned cutoffHz);
    // One-shot item1 selection cue with compensated lowpass when requested.
    bool PlaySelection(unsigned voice, float pan, float pitch, float volume, unsigned cutoffHz,
                       Owner owner = SonarSelection);
    void Stop(unsigned voice, Owner owner = Favourites);
    void Remove(unsigned voice, Owner owner = Favourites);
    void StopAll(Owner owner = Favourites);
    void Reset(Owner owner = Favourites);
}
