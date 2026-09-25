// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "RegionMenu.h"
#include "RegionMap.h"
#include "Bearings.h"
#include "Config.h"
#include "Keys.h"
#include "L10n.h"
#include "Listener.h"
#include "Log.h"
#include "MarkerAudio.h"
#include "MarkerMath.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"
#include <cmath>
#include <cstring>
#include <float.h>

namespace
{
    const char* kOwner = "adjacent regions";
    bool g_open = false;
    size_t g_index = 0;
    unsigned g_generation = 0;
    float g_originX = 0, g_originZ = 0;
    std::string g_guide;
    std::vector<RegionMap::Neighbour> g_rows;

    void StopAudio()
    {
        MarkerAudio::StopAll(MarkerAudio::Regions);
    }

    void PlayAudio(const RegionMap::Neighbour& row)
    {
        Bearings::View view;
        if (!Listener::Read(view) || !view.facingKnown) return;
        const float units = static_cast<float>(Config::SonarUnitsPerMetre());
        const float x = (row.x - g_originX) / units;
        const float z = (row.z - g_originZ) / units;
        const float distance = std::sqrt(x * x + z * z);
        if (!_finite(x) || !_finite(z) || !_finite(distance)) return;
        float rightX = 0, rightZ = 0;
        Bearings::CameraRight(view.facingX, view.facingZ, rightX, rightZ);
        const MarkerMath::Mix mix = MarkerMath::Calculate(distance,
            x * rightX + z * rightZ, x * view.facingX + z * view.facingZ,
            Config::MarkerPanningStrength(), Config::MarkerPitchScale(),
            Config::RegionPitchDistanceMetres(), Config::RegionFadeMetres(),
            Config::MarkerNearMetres(), Config::MarkerNearMs(), Config::MarkerFarMs());
        if (!MarkerAudio::Prepare(1, MarkerAudio::Item1, MarkerAudio::Regions) ||
            !MarkerAudio::PlaySelection(1, mix.pan, mix.pitch, mix.volume, 0,
                                        MarkerAudio::Regions))
        {
            MarkerAudio::Remove(1, MarkerAudio::Regions);
            Log::Write("Region menu: item1 audio unavailable.");
            return;
        }
        Log::Write("Region menu audio: " + row.name + "; metres " +
            Text::Decimal(distance, 3) + "; pan " + Text::Decimal(mix.pan, 3) +
            "; pitch " + Text::Decimal(mix.pitch, 3) + "; volume " +
            Text::Decimal(mix.volume, 3));
    }

    bool OwnsModal()
    {
        const char* holder = Modal::Holder();
        return holder != NULL && std::strcmp(holder, kOwner) == 0;
    }

    void Close(bool announce, int code)
    {
        const bool wasOpen = g_open;
        g_open = false;
        StopAudio();
        g_rows.clear(); g_guide.clear(); g_index = 0;
        g_originX = 0; g_originZ = 0;
        if (wasOpen && OwnsModal()) Modal::Leave(code);
        if (wasOpen) Log::Write("Region menu: closed.");
        if (wasOpen && announce)
            Speech::Say(L10n::T("regions.closed"), Speech::Interrupt, "regions-close");
    }

    void Announce()
    {
        StopAudio();
        std::string text = g_guide;
        if (g_index != 0)
        {
            const RegionMap::Neighbour& row = g_rows[g_index - 1];
            const unsigned metres = Bearings::Metres(row.distance);
            const std::string distance = L10n::Format(metres == 1 ?
                "sonar.distance_one" : "sonar.distance_many", Text::Number(metres));
            text = L10n::Format("regions.row", row.name,
                L10n::T(row.direction.c_str()), distance);
            PlayAudio(row);
        }
        const std::string line = L10n::Format("journal.append", text,
            Ring::Position(g_index, g_rows.size()));
        Log::Write("Region menu: " + line);
        Speech::Say(line, Speech::Interrupt, "regions-menu");
    }
}

namespace RegionMenu
{
    bool IsOpen() { return g_open; }

    void Open(float x, float z)
    {
        if (g_open || Modal::Holder() != NULL) return;
        try
        {
            const unsigned generation = RegionMap::Generation();
            RegionMap::Place place;
            std::vector<RegionMap::Neighbour> rows;
            bool partial = false;
            if (!RegionMap::Neighbours(x, z, place, rows, partial))
            {
                Speech::Say(L10n::T("regions.unavailable"), Speech::Interrupt, "regions-menu");
                return;
            }
            std::string guide = L10n::Format("regions.guide", place.region,
                Text::Number(rows.size()), Keys::KeyFor(Keys::Back));
            if (partial) guide += ". " + L10n::T("regions.partial");
            if (rows.empty()) guide += ". " + L10n::T("regions.empty");
            if (generation != RegionMap::Generation() || !Modal::Enter(kOwner)) return;
            // Enter can call native pause/input. A nested load invalidates the
            // snapshot even if it has already ended before Enter returns.
            if (generation != RegionMap::Generation())
            {
                if (OwnsModal()) Modal::Leave(0);
                return;
            }
            g_rows.swap(rows); g_guide = guide; g_index = 0;
            g_originX = x; g_originZ = z;
            g_generation = generation; g_open = true;
            Announce();
        }
        catch (...)
        {
            Close(false, 0);
            if (OwnsModal()) Modal::Leave(0);
            Log::Write("Region menu: opening failed.");
            Speech::Say(L10n::T("regions.unavailable"), Speech::Interrupt, "regions-menu");
        }
    }

    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        if (!g_open) return;
        try
        {
            if (g_generation != RegionMap::Generation() || !OwnsModal()) { Close(false, 0); return; }
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            const Keys::Action action = (!control && !alt) ? Keys::Of(code, shift) : Keys::None;
            if (verb == Keys::AdjacentRegions || action == Keys::Back)
                Close(true, code);
            else if (Ring::Move(action, g_index, g_rows.size()) ||
                     action == Keys::Activate || action == Keys::Repeat || action == Keys::Describe)
                Announce();
        }
        catch (...)
        {
            Log::Write("Region menu: navigation failed; closing.");
            Close(false, 0);
        }
    }

    void Tick(bool eligible)
    {
        if (g_open && (!eligible || g_generation != RegionMap::Generation() || !OwnsModal()))
            Close(false, 0);
    }

    void Reset() { Close(false, 0); }
}
