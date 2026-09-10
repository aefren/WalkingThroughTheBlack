// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Environment.h"
#include "Config.h"
#define WTTB_GAME_ENVIRONMENT
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <float.h>
#include <cctype>
#include <string>

namespace
{
    struct WeatherReading
    {
        bool valid;
        int affect;
        float rain;
        float wetness;
        bool fog;
        std::size_t effects;
        std::string id;
        std::string name;
        std::string key;
        std::string text;

        WeatherReading() : valid(false), affect(0), rain(0), wetness(0),
            fog(false), effects(0) {}
    };

    // AreasList/AreaSector/AreaBiomeGroup are opaque in KenshiLib. These two
    // links were verified in Steam 1.0.65: native positional weather lookup
    // uses AreaSector+0x28, and its region uses AreaBiomeGroup+0x98. Terrain
    // ZoneManager::getBiome is NOT this regional identity (crash 2026-09-09).
    // Gate the omitted layout to the examined executable and read the links
    // through ReadProcessMemory: absent/unreadable data is simply unavailable.
    bool SupportedAreaLayout()
    {
        static int supported = -1;
        if (supported >= 0) return supported != 0;
        supported = 0;
        const unsigned char* image = reinterpret_cast<const unsigned char*>(GetModuleHandleW(NULL));
        IMAGE_DOS_HEADER dos = {};
        IMAGE_NT_HEADERS64 nt = {};
        SIZE_T read = 0;
        if (image != NULL &&
            ReadProcessMemory(GetCurrentProcess(), image, &dos, sizeof(dos), &read) &&
            read == sizeof(dos) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
            dos.e_lfanew > 0 && dos.e_lfanew < 0x100000 &&
            ReadProcessMemory(GetCurrentProcess(), image + dos.e_lfanew, &nt, sizeof(nt), &read) &&
            read == sizeof(nt) && nt.Signature == IMAGE_NT_SIGNATURE &&
            nt.FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64 &&
            nt.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC &&
            nt.FileHeader.TimeDateStamp == 0x65d604d7 &&
            nt.OptionalHeader.SizeOfImage == 0x232c000)
            supported = 1;
        Log::Write(supported ? "Environment: Steam 1.0.65 area layout verified."
                            : "Environment: unsupported area layout; weather unavailable.");
        return supported != 0;
    }

    template<class T> T* ReadPointerAt(const void* object, std::size_t offset)
    {
        T* value = NULL;
        SIZE_T read = 0;
        if (object == NULL ||
            !ReadProcessMemory(GetCurrentProcess(),
                static_cast<const unsigned char*>(object) + offset,
                &value, sizeof(value), &read) || read != sizeof(value)) return NULL;
        return value;
    }

    unsigned g_loading = 0;
    bool g_suspended = true;
    bool g_sampled = false;
    DWORD g_lastSample = 0;
    bool g_clockKnown = false;
    unsigned long long g_minutes = 0;
    bool g_timePending = false;
    bool g_weatherKnown = false;
    std::string g_weatherConfirmed;
    std::string g_weatherCandidate;
    DWORD g_weatherSince = 0;
    unsigned g_characterIndex = 0;
    unsigned g_characterSerial = 0;
    std::string g_lastTrace;
    std::string g_invalidClock;

    bool Digit(char c) { return c >= '0' && c <= '9'; }

    std::string Trim(const std::string& value)
    {
        std::size_t first = 0;
        std::size_t last = value.size();
        while (first < last && std::isspace(static_cast<unsigned char>(value[first]))) ++first;
        while (last > first && std::isspace(static_cast<unsigned char>(value[last - 1]))) --last;
        return value.substr(first, last - first);
    }

    bool ParseClock(const std::string& dayText, const std::string& timeText,
                    unsigned long long& minutes)
    {
        // Native HUD: localized "Day: {1,num}" and a separate zero-padded
        // HH:MM, verified in getDayString/getTimeString. Never parse money or
        // the speed label as a day. Group separators in large day counts are
        // allowed; the localized label itself is deliberately not matched.
        const std::string time = Trim(timeText);
        if (time.size() != 5 || time[2] != ':' ||
            !Digit(time[0]) || !Digit(time[1]) || !Digit(time[3]) || !Digit(time[4])) return false;
        const unsigned hour = (time[0] - '0') * 10 + time[1] - '0';
        const unsigned minute = (time[3] - '0') * 10 + time[4] - '0';
        if (hour >= 24 || minute >= 60) return false;
        const std::string day = Trim(dayText);
        std::size_t at = 0;
        while (at < day.size() && !Digit(day[at]))
        {
            if (day[at] == '-' || day[at] == '#') return false;
            ++at;
        }
        if (at == day.size()) return false;
        unsigned long long days = 0;
        for (; at < day.size(); ++at)
        {
            if (Digit(day[at]))
            {
                days = days * 10 + day[at] - '0';
                if (days > 2147483647ULL) return false;
            }
            else if (day[at] != ',' && day[at] != '.' && day[at] != ' ' &&
                     static_cast<unsigned char>(day[at]) != 0xc2 &&
                     static_cast<unsigned char>(day[at]) != 0xa0) return false;
        }
        minutes = days * 1440 + hour * 60 + minute;
        return true;
    }

    void Classify(WeatherReading& reading)
    {
        if (!reading.valid) return;
        const bool rain = reading.rain > 0 && reading.wetness > 0;
        const char* key = NULL;
        switch (reading.affect)
        {
        case WA_DUSTSTORM: key = "environment.sandstorm"; break;
        case WA_RAIN: key = "environment.rain"; break;
        case WA_ACID: key = rain ? "environment.acid_rain" : "environment.acid"; break;
        case WA_BURNING: key = "environment.burning"; break;
        case WA_GAS: key = "environment.gas"; break;
        case WA_NONE:
            if (rain) key = "environment.rain";
            // Native calm records, verified in gamedata.base/Newwworld/rebirth.
            // Do not infer clear weather from the absence of personal damage.
            else if ((!reading.fog && reading.effects == 0) ||
                reading.id == "5460-weather.mod" ||
                reading.id == "5463-weather_otto.mod" ||
                reading.id == "46965-Newwworld.mod" ||
                reading.id == "57739-rebirth.mod" ||
                reading.id == "55676-rebirth.mod") key = "environment.normal";
            break;
        default: break;
        }
        if (key != NULL)
        {
            reading.key = key;
            reading.text = L10n::T(key);
        }
        else if (!reading.name.empty() && reading.name != "WEATHER")
        {
            reading.key = "native:" + reading.id + ":" + reading.name;
            reading.text = reading.name;
        }
        else reading.valid = false;
    }

    WeatherReading ReadWeather()
    {
        WeatherReading result;
        if (g_loading || ::ou == NULL || ::ou->player == NULL || ::ou->zoneMgr == NULL) return result;
        Character* selected = ::ou->player->selectedCharacter.getCharacter();
        if (selected == NULL || !selected->isValid()) return result;
        const Ogre::Vector3 position = selected->getPosition();
        if (!_finite(position.x) || !_finite(position.y) || !_finite(position.z)) return result;
        if (!SupportedAreaLayout() || ::shou == NULL || ::shou->areasList == NULL) return result;
        ZoneMap* zone = ::ou->zoneMgr->getZoneMap(position);
        // Native getAreaSector indexes a 64 by 64 array without bounds checks.
        if (zone == NULL || zone->coordinates.x < 0 || zone->coordinates.x >= 64 ||
            zone->coordinates.y < 0 || zone->coordinates.y >= 64) return result;
        AreaSector* sector = zone->getAreaSector();
        AreaBiomeGroup* group = ReadPointerAt<AreaBiomeGroup>(sector, 0x28);
        WeatherRegion* region = ReadPointerAt<WeatherRegion>(group, 0x98);
        if (region == NULL || ReadPointerAt<AreaBiomeGroup>(region, 0) != group) return result;
        WeatherInstance* instance = region->getWeatherInstance();
        if (instance == NULL || instance->getHasEnded()) return result;
        Weather* weather = instance->getWeather();
        if (weather == NULL || weather->weatherData == NULL) return result;
        result.affect = static_cast<int>(weather->affectCharactersType);
        result.rain = weather->rainSound;
        result.wetness = weather->wetness;
        result.fog = weather->fogEnabled;
        result.effects = weather->effects.size();
        result.id = weather->weatherData->stringID;
        result.name = weather->getName();
        result.valid = _finite(result.rain) && _finite(result.wetness);
        Classify(result);
        const std::string trace = "regional weather " + result.id +
            " '" + result.name + "', affect " + Text::Signed(result.affect) +
            ", rain " + Text::Decimal(result.rain, 3) +
            ", wetness " + Text::Decimal(result.wetness, 3) +
            ", fog " + (result.fog ? "yes" : "no") +
            ", effects " + Text::Number(result.effects) +
            ", class " + (result.valid ? result.key : "unavailable");
        if (trace != g_lastTrace)
        {
            Log::Write("Environment: " + trace);
            g_lastTrace = trace;
        }
        return result;
    }

    void Say(const std::string& text, const char* tag)
    {
        Log::Write(std::string("Environment: announcement ") + text);
        Speech::Say(text, Speech::Queued, tag);
    }

    void WatchClock(const std::string& day, const std::string& time, bool active)
    {
        unsigned long long current = 0;
        if (!ParseClock(day, time, current))
        {
            const std::string trace = "'" + day + "', '" + time + "'";
            if (g_invalidClock != trace)
            {
                Log::Write("Environment: invalid HUD clock " + trace + ".");
                g_invalidClock = trace;
            }
            g_clockKnown = false;
            g_timePending = false;
            return;
        }
        g_invalidClock.clear();
        const bool first = !g_clockKnown;
        const bool backwards = !first && current < g_minutes;
        const bool crossed = !first && !backwards && current / 360 != g_minutes / 360;
        const bool multiple = !first && !backwards && current / 360 > g_minutes / 360 + 1;
        if (first || backwards)
        {
            Log::Write("Environment: clock baseline '" + day + "', '" + time + "'.");
            g_timePending = true;
        }
        g_clockKnown = true;
        g_minutes = current;
        if (!active)
        {
            if (crossed) g_timePending = true;
            return;
        }
        if (Config::TimeSpeak())
        {
            if (g_timePending || multiple)
                Say(L10n::Format("environment.time", day + ", " + time), "environment-time");
            else if (crossed)
            {
                // A delayed sample reports the current time instead of a
                // stale boundary. At normal/max speed this is the boundary's
                // first displayed minute, so its concise 12-hour phrase wins.
                if (current % 360 == 0)
                {
                    const char* keys[] = { "environment.midnight", "environment.morning",
                        "environment.noon", "environment.evening" };
                    Say(L10n::T(keys[(current / 360) % 4]), "environment-time");
                }
                else Say(L10n::Format("environment.time", day + ", " + time), "environment-time");
            }
        }
        g_timePending = false;
    }

    void WatchWeather(const WeatherReading& reading, DWORD now, bool active)
    {
        if (!reading.valid)
        {
            g_weatherCandidate.clear();
            return;
        }
        if (!active)
        {
            g_weatherCandidate.clear();
            return;
        }
        if (g_weatherCandidate != reading.key)
        {
            g_weatherCandidate = reading.key;
            g_weatherSince = now;
        }
        if (now - g_weatherSince < Config::WeatherSettleMs()) return;
        if (!g_weatherKnown || reading.key != g_weatherConfirmed)
        {
            if (Config::WeatherSpeak())
                Say(L10n::Format("environment.weather", reading.text), "environment-weather");
            g_weatherConfirmed = reading.key;
            g_weatherKnown = true;
        }
        // If the climate changed and returned while suspended, the old
        // confirmed climate is still correct; it does not need another line.
    }
}

namespace Environment
{
    void Tick(MainBarGUI* mainbar, bool canSpeak)
    {
        try
        {
            if (g_loading || mainbar == NULL || mainbar->mMainWidget == NULL ||
                !mainbar->mMainWidget->getInheritedVisible() || ::ou == NULL ||
                ::ou->player == NULL)
            {
                Suspend();
                return;
            }
            Character* selected = ::ou->player->selectedCharacter.getCharacter();
            if (selected == NULL || !selected->isValid()) { Suspend(); return; }
            const bool active = canSpeak && !::ou->isPaused();
            const DWORD now = GetTickCount();
            if (!active || g_suspended) g_weatherCandidate.clear();
            const bool resumed = active && g_suspended;
            g_suspended = !active;
            if (!resumed && g_sampled && now - g_lastSample < Config::EnvironmentPollMs()) return;
            g_sampled = true;
            g_lastSample = now;
            const hand& character = ::ou->player->selectedCharacter;
            if (character.index != g_characterIndex || character.serial != g_characterSerial)
            {
                g_characterIndex = character.index;
                g_characterSerial = character.serial;
                g_weatherCandidate.clear();
            }
            WatchClock(Widgets::Caption(mainbar->dayText), Widgets::Caption(mainbar->timeText), active);
            WatchWeather(ReadWeather(), now, active);
        }
        catch (...)
        {
            Suspend();
            Log::Write("Environment: failed to read this frame.");
        }
    }

    std::string WeatherText()
    {
        try
        {
            const WeatherReading reading = ReadWeather();
            return reading.valid ? L10n::Format("environment.weather", reading.text)
                                 : L10n::T("environment.unavailable");
        }
        catch (...) { return L10n::T("environment.unavailable"); }
    }

    void Suspend()
    {
        g_suspended = true;
        g_sampled = false;
        g_weatherCandidate.clear();
    }

    void Reset(const char* reason)
    {
        Suspend();
        g_clockKnown = false;
        g_timePending = false;
        g_weatherKnown = false;
        g_weatherConfirmed.clear();
        g_characterIndex = 0;
        g_characterSerial = 0;
        g_lastTrace.clear();
        g_invalidClock.clear();
        try { Log::Write(std::string("Environment: reset: ") + reason); }
        catch (...) { }
    }

    void BeginLoad(const char* reason) { ++g_loading; Reset(reason); }
    void EndLoad()
    {
        if (g_loading > 0) --g_loading;
        if (g_loading == 0) Reset("after world change");
    }
}
