// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "Markers.h"
#include "MarkerAudio.h"
#include "MarkerMath.h"
#include "MarkerStore.h"
#include "Bearings.h"
#include "Config.h"
#include "Descriptions.h"
#include "Explorer.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Navigation.h"
#include "Listener.h"
#include "Sonar.h"
#include "Speech.h"
#include "SonarCategories.h"
#include "TargetInfo.h"
#include "Text.h"
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <algorithm>
#include <float.h>
#include <sstream>
#include <vector>

namespace
{
    struct Marker
    {
        MarkerStore::Record record;
        hand target;
        unsigned voice;
        DWORD last;
        DWORD readySince;
        bool pending, failed, available, waiting;
        Marker() : voice(0), last(0), readySince(0), pending(true), failed(false),
            available(false), waiting(false) {}
    };
    std::vector<Marker> g_markers;
    unsigned g_nextVoice = 1;
    bool g_active = false;
    size_t g_index = 0;
    bool g_open = false, g_borrowed = false;
    Marker g_menuTarget;
    size_t g_menuIndex = 0;
    std::string g_saveKey;
    std::string g_campaignKey;
    bool g_storeReadable = true;
    bool g_hasStarted = false;
    DWORD g_lastStarted = 0;
    std::vector<size_t> g_navigationOrder;
    std::string g_navigationObserver;
    DWORD g_navigationUpdated = 0;
    bool g_navigationValid = false;

    void SuspendAudio()
    {
        MarkerAudio::StopAll();
        for (size_t i = 0; i < g_markers.size(); ++i)
        {
            g_markers[i].pending = true;
            g_markers[i].waiting = false;
        }
    }

    void AudioFailed(Marker& marker)
    {
        MarkerAudio::Stop(marker.voice);
        marker.failed = true;
        marker.waiting = false;
        Log::Write("Markers: audio failed for " + marker.record.handle);
        Speech::Say(L10n::Format("markers.sound_unavailable", marker.record.name), Speech::Queued, "markers-audio");
    }

    void Say(const std::string& text)
    {
        Log::Write("Markers: " + text);
        Speech::Say(text, Speech::Interrupt, "markers");
    }
    Character* Selected()
    {
        return ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->selectedCharacter.getCharacter() : NULL;
    }
    std::string Base(RootObject* object)
    {
        GameData* data = object->getGameData();
        return data != NULL ? data->stringID : std::string();
    }
    RootObject* Resolve(const Marker& marker)
    {
        if (!marker.target.isValid() || !marker.target.canCastToRootObject()) return NULL;
        RootObject* object = marker.target.getRootObject();
        return object != NULL && object->isValid() && Base(object) == marker.record.base
            ? object : NULL;
    }
    size_t Find(const std::string& identity)
    {
        for (size_t i = 0; i < g_markers.size(); ++i)
            if (g_markers[i].record.handle == identity) return i;
        return g_markers.size();
    }
    struct NavigationMarker
    {
        size_t index;
        float distance;
        bool available;
    };
    struct ByNavigationDistance
    {
        bool operator()(const NavigationMarker& left, const NavigationMarker& right) const
        {
            if (left.available != right.available) return left.available;
            if (left.distance != right.distance) return left.distance < right.distance;
            const Marker& leftMarker = g_markers[left.index];
            const Marker& rightMarker = g_markers[right.index];
            if (leftMarker.record.name != rightMarker.record.name)
                return leftMarker.record.name < rightMarker.record.name;
            return leftMarker.record.handle < rightMarker.record.handle;
        }
    };
    void InvalidateNavigationOrder(bool forgetObserver = false)
    {
        g_navigationOrder.clear();
        if (forgetObserver) g_navigationObserver.clear();
        g_navigationUpdated = 0;
        g_navigationValid = false;
    }
    bool RefreshNavigationOrder(bool force = false)
    {
        Character* selected = Selected();
        if (selected == NULL)
        {
            InvalidateNavigationOrder(true);
            return false;
        }
        const std::string observer = Listener::Identity();
        const DWORD now = GetTickCount();
        const bool observerChanged = !g_navigationObserver.empty() && observer != g_navigationObserver;
        const bool observerNeedsRefresh = observer != g_navigationObserver;
        if (!force && !observerNeedsRefresh && g_navigationValid &&
            g_navigationOrder.size() == g_markers.size() &&
            now - g_navigationUpdated < 1000) return true;

        Bearings::View view;
        const bool hasView = Listener::Read(view);
        std::vector<NavigationMarker> entries;
        entries.reserve(g_markers.size());
        for (size_t i = 0; i < g_markers.size(); ++i)
        {
            NavigationMarker entry;
            entry.index = i;
            entry.distance = FLT_MAX;
            entry.available = false;
            RootObject* object = Resolve(g_markers[i]);
            if (hasView && object != NULL && object->isPhysical())
            {
                const Ogre::Vector3 at = object->getPosition();
                const float distance = Bearings::Distance(view.x, view.z, at.x, at.z);
                if (_finite(distance))
                {
                    entry.distance = distance;
                    entry.available = true;
                }
            }
            entries.push_back(entry);
        }
        std::sort(entries.begin(), entries.end(), ByNavigationDistance());
        g_navigationOrder.clear();
        g_navigationOrder.reserve(entries.size());
        for (size_t i = 0; i < entries.size(); ++i)
            g_navigationOrder.push_back(entries[i].index);
        if (observerChanged)
        {
            g_active = false;
            g_index = g_navigationOrder.empty() ? 0 : g_navigationOrder[0];
        }
        g_navigationObserver = observer;
        g_navigationUpdated = now;
        g_navigationValid = true;
        if (observerChanged)
            Log::Write("Markers: navigation order refreshed for camera " + observer + ".");
        return true;
    }
    MarkerStore::Records Records()
    {
        MarkerStore::Records records;
        for (size_t i = 0; i < g_markers.size(); ++i) records.push_back(g_markers[i].record);
        return records;
    }
    std::string Persist()
    {
        if (g_saveKey.empty()) return L10n::T("markers.save_pending");
        if (g_storeReadable)
        {
            if (g_campaignKey.empty()) g_campaignKey = MarkerStore::NewCampaign();
            if (!g_campaignKey.empty() && MarkerStore::Write(g_campaignKey, Records()) &&
                MarkerStore::LinkCampaign(g_saveKey, g_campaignKey)) return std::string();
        }
        Log::Write("Markers: save failed for " + g_saveKey);
        return L10n::T("markers.save_failed");
    }
    std::string Tag(unsigned tag)
    {
        const char* keys[] = { "markers.focus1", "markers.focus2", "markers.focus3", "markers.focus4", "markers.focus5", "markers.focus6", "markers.focus7" };
        return L10n::T(keys[tag - 1]);
    }
    void Announce()
    {
        if (g_markers.empty()) { Say(L10n::T("markers.empty")); return; }
        Marker& marker = g_markers[g_index];
        RefreshNavigationOrder();
        size_t position = 0;
        for (size_t i = 0; i < g_navigationOrder.size(); ++i)
            if (g_navigationOrder[i] == g_index) { position = i; break; }
        RootObject* object = Resolve(marker);
        std::string text;
        if (object == NULL || !object->isPhysical())
            text = L10n::Format("markers.unavailable", marker.record.name);
        else
        {
            marker.record.name = object->getName();
            Bearings::View view;
            if (!Listener::Read(view)) { Say(L10n::T("camera.unavailable")); return; }
            const Ogre::Vector3 at = object->getPosition();
            const unsigned metres = Bearings::Metres(Bearings::Distance(view.x, view.z, at.x, at.z));
            text = marker.record.name + ", " + Bearings::Bearing(
                Bearings::Clock(view, at.x, at.z), metres, object->getFloor() - view.floor);
            text = Bearings::Append(text, Bearings::Height(at.y - view.y));
            text = Bearings::Append(text, SonarCategories::DescribeCharacterDetails(object));
            const std::string location = Sonar::DescribeCharacterLocation(
                dynamic_cast<Character*>(object), true);
            if (!location.empty())
                text = Config::SonarLocationBefore()
                    ? Bearings::Append(location, text)
                    : Bearings::Append(text, location);
        }
        text = Bearings::Append(text, Tag(marker.record.tag));
        Say(Bearings::Append(text, L10n::Format("ui.position",
            Text::Number(position + 1), Text::Number(g_markers.size()))));
    }
    size_t MenuCount() { return MarkerStore::FocusCount + (Find(g_menuTarget.record.handle) < g_markers.size() ? 1 : 0); }
    void AnnounceMenu(bool opening)
    {
        std::string text = g_menuIndex == MarkerStore::FocusCount ? L10n::T("markers.remove") : Tag(static_cast<unsigned>(g_menuIndex + 1));
        const size_t existing = Find(g_menuTarget.record.handle);
        if (existing < g_markers.size() && g_menuIndex + 1 == g_markers[existing].record.tag)
            text = L10n::Format("markers.current_tag", text);
        text = Bearings::Append(text, L10n::Format("ui.position",
            Text::Number(g_menuIndex + 1), Text::Number(MenuCount())));
        if (opening) text = Bearings::Append(L10n::Format("markers.menu", g_menuTarget.record.name,
            Keys::KeyFor(Keys::Activate), Keys::KeyFor(Keys::Back)), text);
        Say(text);
    }
    void Close(int code)
    {
        if (!g_open) return;
        g_open = false;
        if (!g_borrowed) Modal::Leave(code);
        g_borrowed = false;
        g_menuTarget = Marker();
    }
    bool ValidHandleText(const std::string& text)
    {
        // Validate the file before entering Kenshi's native parser.
        std::istringstream input(text);
        for (unsigned i = 0; i < 5; ++i)
        {
            if (input.peek() < '0' || input.peek() > '9') return false;
            unsigned long long value = 0;
            if (!(input >> value) || value > 0xffffffffULL) return false;
            if (i < 4 && input.get() != '-') return false;
        }
        return input.peek() == std::char_traits<char>::eof();
    }
}

namespace Markers
{
    bool IsOpen() { return g_open; }
    void ReleaseFocus() { g_active = false; }

    void OpenTarget(const hand& target, const std::string& name, bool borrowed)
    {
        try
        {
            if (g_open) return;
            RootObject* object = target.isValid() && target.canCastToRootObject() ? target.getRootObject() : NULL;
            if (object == NULL || !object->isValid()) { Say(L10n::T("markers.no_target")); return; }
            Marker marker;
            marker.target = target;
            marker.record.handle = target.toString();
            marker.record.base = Base(object);
            marker.record.name = name;
            if (!borrowed && !Modal::Enter("marker sound tags")) return;
            g_open = true;
            g_borrowed = borrowed;
            g_menuTarget = marker;
            const size_t found = Find(marker.record.handle);
            g_menuIndex = found < g_markers.size() ? g_markers[found].record.tag - 1 : 0;
            Explorer::Suspend();
            AnnounceMenu(true);
        }
        catch (...) { Close(0); Say(L10n::T("markers.failed")); }
    }

    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open || control || alt) return;
            const Keys::Action action = Keys::Of(code, shift);
            const size_t count = MenuCount();
            if (action == Keys::Back) { Close(code); Say(L10n::T("markers.closed")); return; }
            if (action == Keys::Next) g_menuIndex = (g_menuIndex + 1) % count;
            else if (action == Keys::Previous) g_menuIndex = (g_menuIndex + count - 1) % count;
            else if (action == Keys::First) g_menuIndex = 0;
            else if (action == Keys::Last) g_menuIndex = count - 1;
            else if (action == Keys::Activate)
            {
                const size_t found = Find(g_menuTarget.record.handle);
                const std::string name = g_menuTarget.record.name;
                std::string result;
                if (g_menuIndex == MarkerStore::FocusCount && found < g_markers.size())
                {
                    MarkerAudio::Remove(g_markers[found].voice);
                    g_markers.erase(g_markers.begin() + found);
                    InvalidateNavigationOrder();
                    if (g_active && g_index == found) g_active = false;
                    if (g_index > found) --g_index;
                    result = L10n::Format("markers.removed", name);
                }
                else
                {
                    if (Resolve(g_menuTarget) == NULL) { Say(L10n::Format("markers.unavailable", name)); return; }
                    Marker marker = found < g_markers.size() ? g_markers[found] : g_menuTarget;
                    if (marker.voice == 0) marker.voice = g_nextVoice++;
                    const unsigned tag = static_cast<unsigned>(g_menuIndex + 1);
                    if (marker.failed) MarkerAudio::Remove(marker.voice);
                    if (!MarkerAudio::Prepare(marker.voice, tag))
                    {
                        Log::Write("Markers: could not prepare focus" + Text::Number(tag));
                        Say(L10n::T("markers.audio_failed"));
                        return;
                    }
                    marker.record.tag = tag;
                    marker.pending = true;
                    marker.waiting = false;
                    marker.failed = false;
                    if (found < g_markers.size()) g_markers[found] = marker;
                    else
                    {
                        try { g_markers.push_back(marker); }
                        catch (...) { MarkerAudio::Remove(marker.voice); throw; }
                    }
                    InvalidateNavigationOrder();
                    result = L10n::Format("markers.assigned", name, Tag(tag));
                    Log::Write("Markers: assigned " + marker.record.handle + " base " + marker.record.base);
                }
                result = Bearings::Append(result, Persist());
                Close(code);
                Say(result);
                return;
            }
            else if (action != Keys::Repeat) return;
            AnnounceMenu(false);
        }
        catch (...) { Close(0); Say(L10n::T("markers.failed")); }
    }

    bool HandleWorldKey(int code, bool shift, bool control, bool alt)
    {
        const Keys::Action action = Keys::WorldOf(code, shift, control, alt);
        const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
        const bool cycle = action == Keys::MarkerPrevious || action == Keys::MarkerNext;
        if (!cycle && (!g_active || (action != Keys::Repeat && verb != Keys::MarkerMenu &&
            verb != Keys::SonarOrder && verb != Keys::SonarSteal &&
            verb != Keys::SonarGoTo && verb != Keys::SonarActions &&
            verb != Keys::Describe && verb != Keys::TargetStats))) return false;
        try
        {
            if (cycle) MarkerAudio::StopAll(MarkerAudio::SonarSelection);
            Explorer::ReleaseItemFocus();
            Explorer::Suspend();
            Sonar::ReleaseFocus();
            if (g_markers.empty()) { Say(L10n::T("markers.empty")); return true; }
            if (cycle)
            {
                if (!RefreshNavigationOrder() || g_navigationOrder.empty())
                {
                    Say(L10n::T("hud.no_character"));
                    return true;
                }
                const size_t count = g_navigationOrder.size();
                const bool next = action == Keys::MarkerNext;
                size_t position = count;
                if (g_active)
                    for (size_t i = 0; i < count; ++i)
                        if (g_navigationOrder[i] == g_index) { position = i; break; }
                position = !g_active || position == count ? (next ? 0 : count - 1) :
                    next ? (position + 1) % count : (position + count - 1) % count;
                g_index = g_navigationOrder[position];
                g_active = true;
                const Marker& marker = g_markers[g_index];
                // Keep the saved identity/base check before sharing the sonar
                // cue. Missing favourites remain readable without a stale pulse.
                if (Resolve(marker) != NULL)
                    Sonar::PlayTargetSelection(marker.target, marker.record.name);
                Announce();
                return true;
            }
            Marker& marker = g_markers[g_index];
            if (action == Keys::Repeat) { Announce(); return true; }
            // A missing target remains removable without silently choosing
            // another favourite or resolving two null objects as equal.
            if (verb == Keys::MarkerMenu)
            {
                if (!Modal::Enter("marker sound tags")) return true;
                g_open = true;
                g_borrowed = false;
                g_menuTarget = marker;
                g_menuIndex = marker.record.tag - 1;
                AnnounceMenu(true);
                return true;
            }
            RootObject* object = Resolve(marker);
            if (object == NULL || !object->isPhysical()) { Announce(); return true; }
            if (verb == Keys::TargetStats) TargetInfo::Open(marker.target);
            else if (verb == Keys::SonarOrder || verb == Keys::SonarSteal ||
                     verb == Keys::SonarGoTo)
                Sonar::OrderTarget(marker.target, marker.record.name,
                    verb == Keys::SonarGoTo, shift && verb == Keys::SonarOrder,
                    verb == Keys::SonarSteal);
            else if (verb == Keys::SonarActions) Sonar::OpenTargetActions(marker.target, marker.record.name);
            else if (verb == Keys::Describe)
            {
                if (!Descriptions::Open(object)) Say(L10n::T("sheet.no_description"));
            }
        }
        catch (...) { Close(0); Say(L10n::T("markers.failed")); }
        return true;
    }

    void Tick(bool available)
    {
        try
        {
            Character* selected = Selected();
            if (!available || selected == NULL || g_markers.empty())
            {
                if (selected == NULL) InvalidateNavigationOrder(true);
                SuspendAudio();
                return;
            }
            RefreshNavigationOrder();
            Bearings::View view;
            if (!Listener::Read(view) ||
                !view.facingKnown || !_finite(view.facingX) || !_finite(view.facingZ))
            {
                SuspendAudio();
                return;
            }
            float rightX = 0, rightZ = 0;
            Bearings::CameraRight(view.facingX, view.facingZ, rightX, rightZ);
            std::vector<hand> targets;
            for (size_t i = 0; i < g_markers.size(); ++i)
                targets.push_back(g_markers[i].target);
            std::vector<bool> inSonar;
            Sonar::FindAvailableTargets(targets, inSonar);
            const float units = static_cast<float>(Config::SonarUnitsPerMetre());
            const DWORD now = GetTickCount();
            size_t next = g_markers.size();
            DWORD longestWait = 0;
            MarkerMath::Mix nextMix = {};
            float nextDistance = 0, nextLateral = 0, nextForward = 0;
            int nextFloor = view.floor;
            for (size_t i = 0; i < g_markers.size(); ++i)
            {
                Marker& marker = g_markers[i];
                RootObject* object = Resolve(marker);
                const bool live = object != NULL && object->isPhysical() && inSonar[i];
                if (live != marker.available)
                {
                    marker.available = live;
                    Log::Write("Markers: " + marker.record.handle +
                        (live ? " available in sonar." : " unavailable; sound stopped.") +
                        " sonar=" + (inSonar[i] ? "yes" : "no"));
                }
                if (!live)
                { MarkerAudio::Stop(marker.voice); marker.pending = true; marker.waiting = false; continue; }
                const Ogre::Vector3 at = object->getPosition();
                const float dx = (at.x - view.x) / units, dz = (at.z - view.z) / units;
                if (!_finite(dx) || !_finite(dz))
                { MarkerAudio::Stop(marker.voice); marker.pending = true; marker.waiting = false; continue; }
                const float distance = std::sqrt(dx * dx + dz * dz);
                const float lateral = dx * rightX + dz * rightZ;
                const float forward = dx * view.facingX + dz * view.facingZ;
                if (!_finite(distance) || !_finite(lateral) || !_finite(forward))
                { MarkerAudio::Stop(marker.voice); marker.pending = true; marker.waiting = false; continue; }
                const MarkerMath::Mix mix = MarkerMath::Calculate(distance, lateral,
                    forward, Config::MarkerPanningStrength(), Config::MarkerPitchScale(),
                    Config::MarkerPitchDistanceMetres(),
                    Config::MarkerFadeMetres(), Config::MarkerNearMetres(),
                    Config::MarkerNearMs(), Config::MarkerFarMs());
                if (mix.volume == 0.0f)
                { MarkerAudio::Stop(marker.voice); marker.pending = true; marker.waiting = false; continue; }
                if (marker.failed) continue;
                const int floor = object->getFloor();
                if (!MarkerAudio::Prepare(marker.voice, marker.record.tag) ||
                    !MarkerAudio::UpdateMarker(marker.voice, mix.pan, mix.pitch, mix.volume, false,
                        floor == view.floor ? 0 : Config::RadarOtherFloorLowPassHz()))
                {
                    AudioFailed(marker);
                    continue;
                }

                // Keep at most one pending pulse per marker. The oldest ready
                // marker wins; vector order only breaks ties. A marker that
                // just became due cannot starve one still awaiting its turn.
                const bool due = marker.pending || now - marker.last >= mix.interval;
                if (!due) { marker.waiting = false; continue; }
                if (!marker.waiting)
                {
                    marker.readySince = now;
                    marker.waiting = true;
                }
                const DWORD waited = now - marker.readySince;
                if (next == g_markers.size() || waited > longestWait)
                {
                    next = i;
                    longestWait = waited;
                    nextMix = mix;
                    nextDistance = distance;
                    nextLateral = lateral;
                    nextForward = forward;
                    nextFloor = floor;
                }
            }

            if (next == g_markers.size() ||
                (g_hasStarted && now - g_lastStarted < Config::MarkerStaggerMs())) return;
            Marker& marker = g_markers[next];
            if (!MarkerAudio::UpdateMarker(marker.voice, nextMix.pan, nextMix.pitch, nextMix.volume, true,
                nextFloor == view.floor ? 0 : Config::RadarOtherFloorLowPassHz()))
            { AudioFailed(marker); return; }
            // Count from successful playback, not from the start of a frame
            // that may have spent time resolving targets or writing the log.
            marker.last = GetTickCount();
            marker.pending = false;
            marker.waiting = false;
            const DWORD gap = g_hasStarted ? marker.last - g_lastStarted : 0;
            g_lastStarted = marker.last;
            g_hasStarted = true;
            Log::Write("Markers: pulse " + marker.record.handle + " voice " + Text::Number(marker.voice) +
                " focus" + Text::Number(marker.record.tag) +
                ", metres " + Text::Decimal(nextDistance, 3) + ", pan " + Text::Decimal(nextMix.pan * 100, 3) +
                ", lateral " + Text::Decimal(nextLateral, 3) + ", forward " + Text::Decimal(nextForward, 3) +
                ", pitch " + Text::Decimal(nextMix.pitch, 3) + ", volume " + Text::Decimal(nextMix.volume, 3) +
                ", interval " + Text::Number(nextMix.interval) +
                ", waited_ms " + Text::Number(marker.last - marker.readySince) + ", gap_ms " + Text::Number(gap) +
                ", floor " + Text::Signed(nextFloor) + ", observer_floor " + Text::Signed(view.floor) +
                ", cutoff_hz " + Text::Number(nextFloor == view.floor ? 0 : Config::RadarOtherFloorLowPassHz()));
        }
        catch (...) { SuspendAudio(); Log::Write("Markers: audio frame failed; stopped sounds."); }
    }

    void HudRebuilt()
    {
        Close(0);
        g_active = false;
        InvalidateNavigationOrder(true);
        SuspendAudio();
        Log::Write("Markers: HUD rebuilt; retained " + Text::Number(g_markers.size()) +
            " for " + g_saveKey);
    }

    void Reset(const char* reason)
    {
        Log::Write(std::string("Markers: reset (") + reason + "); clearing " +
            Text::Number(g_markers.size()) + " for " + g_saveKey);
        Close(0);
        MarkerAudio::Reset();
        g_markers.clear();
        g_saveKey.clear();
        g_campaignKey.clear();
        g_storeReadable = true;
        g_index = 0;
        g_active = false;
        g_hasStarted = false;
        g_lastStarted = 0;
        InvalidateNavigationOrder(true);
    }

    void Load(const std::string& location, const std::string& name)
    {
        try
        {
            Reset("load completed");
            g_saveKey = MarkerStore::SaveKey(location, name);
            MarkerStore::Records records;
            g_storeReadable = false;
            if (!MarkerStore::ReadCampaign(g_saveKey, g_campaignKey) ||
                !MarkerStore::Read(g_campaignKey.empty() ? g_saveKey : g_campaignKey,
                    records, !g_campaignKey.empty()))
            { Say(L10n::T("markers.load_failed")); return; }
            std::vector<Marker> loaded;
            for (size_t i = 0; i < records.size(); ++i)
            {
                if (!ValidHandleText(records[i].handle)) { Say(L10n::T("markers.load_failed")); return; }
                Marker marker;
                marker.record = records[i];
                marker.target.fromString(marker.record.handle);
                if (marker.target.toString() != marker.record.handle)
                { Say(L10n::T("markers.load_failed")); return; }
                marker.voice = g_nextVoice++;
                loaded.push_back(marker);
            }
            g_markers.swap(loaded);
            InvalidateNavigationOrder();
            g_storeReadable = true;
            const std::string failure = Persist();
            if (!failure.empty()) Speech::Say(failure, Speech::Queued, "markers-save");
            Log::Write("Markers: loaded " + Text::Number(g_markers.size()) + " for " + g_saveKey +
                ", " + g_campaignKey);
        }
        catch (...) { Say(L10n::T("markers.load_failed")); }
    }

    void Saved(const std::string& location, const std::string& name)
    {
        try
        {
            const std::string nextKey = MarkerStore::SaveKey(location, name);
            g_saveKey = nextKey;
            const std::string failure = Persist();
            if (!failure.empty()) Speech::Say(failure, Speech::Queued, "markers-save");
            Log::Write("Markers: native save " + g_saveKey + ", favourites " + Text::Number(g_markers.size()) +
                ", " + g_campaignKey + ", persisted " + (failure.empty() ? "yes" : "no"));
        }
        catch (...) { Say(L10n::T("markers.save_failed")); }
    }
}
