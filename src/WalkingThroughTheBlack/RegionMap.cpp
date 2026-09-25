// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "RegionMap.h"
#include "RegionTopology.h"
#include "Bearings.h"
#include "Config.h"
#define WTTB_GAME_ENVIRONMENT
#include "Game.h"
#include "Log.h"
#include "Text.h"
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <float.h>
#include <cmath>
#include <cstring>
#include <map>

namespace
{
    // Measured Steam 1.0.65 layout. See docs/regiones.md for native evidence.
    const int kWidth = 64;
    const size_t kSectorSize = 0xb8;
    const float kOffset = 147465.0f, kStep = 4608.0f;
    unsigned g_loading = 0, g_generation = 0;

    bool Copy(const void* from, void* to, size_t size)
    {
        SIZE_T copied = 0;
        return from != NULL && ReadProcessMemory(GetCurrentProcess(), from,
            to, size, &copied) && copied == size;
    }

    const unsigned char* At(const void* object, size_t offset)
    {
        return object != NULL ? static_cast<const unsigned char*>(object) + offset : NULL;
    }

    bool Supported()
    {
        static int supported = -1;
        if (supported >= 0) return supported != 0;
        supported = 0;
        const void* image = GetModuleHandleW(NULL);
        IMAGE_DOS_HEADER dos = {};
        IMAGE_NT_HEADERS64 nt = {};
        if (Copy(image, &dos, sizeof(dos)) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
            dos.e_lfanew > 0 && dos.e_lfanew < 0x100000 &&
            Copy(At(image, dos.e_lfanew), &nt, sizeof(nt)) &&
            nt.Signature == IMAGE_NT_SIGNATURE && nt.FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64 &&
            nt.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC &&
            nt.FileHeader.TimeDateStamp == 0x65d604d7 && nt.OptionalHeader.SizeOfImage == 0x232c000)
            supported = 1;
        Log::Write(supported ? "Regions: Steam 1.0.65 area layout verified."
                             : "Regions: unsupported area layout; regional query unavailable.");
        return supported != 0;
    }

    // Native release string: 16-byte SSO, size +0x10, capacity +0x18.
    // Copy the bytes, never dereference an opaque/possibly stale std::string.
    bool ReadString(const void* source, std::string& text)
    {
        unsigned char bytes[32];
        if (!Copy(source, bytes, sizeof(bytes))) return false;
        size_t size = 0, capacity = 0;
        std::memcpy(&size, bytes + 16, sizeof(size));
        std::memcpy(&capacity, bytes + 24, sizeof(capacity));
        if (size > capacity || size > 4096 || (capacity < 16 && capacity != 15)) return false;
        const void* data = source;
        if (capacity >= 16) std::memcpy(&data, bytes, sizeof(data));
        std::vector<char> value(size + 1);
        if (!Copy(data, &value[0], value.size()) || value[size] != '\0') return false;
        text.assign(&value[0], size);
        return text.find('\0') == std::string::npos;
    }

    bool Name(const void* data, std::string& name, std::string& id)
    {
        std::string nativeName, nativeId;
        if (!ReadString(At(data, 0x28), nativeName) || !ReadString(At(data, 0x58), nativeId)) return false;
        nativeName = Text::Clean(nativeName);
        if (nativeName.empty() || nativeId.empty()) return false;
        name = nativeName; id = nativeId;
        return true;
    }

    bool Region(const void* group, std::string& name, std::string& id)
    {
        const void* data = NULL;
        if (!Copy(At(group, 0x10), &data, sizeof(data)) || !Name(data, name, id)) return false;
        // MainBarGUI also suppresses these native unassigned/ocean sentinels.
        if (name == "NONE" || id == "18003-gamedata.base") { name.clear(); id.clear(); }
        return true;
    }

    bool GridPoint(float x, float z, int& ix, int& iz)
    {
        if (!_finite(x) || !_finite(z)) return false;
        // Same float operations as AreasList; reject outside instead of its
        // clamping, which would claim a border region for an off-map cursor.
        const float gx = (x + kOffset) / kStep, gz = (z + kOffset) / kStep;
        if (gx < 0 || gz < 0 || gx >= kWidth || gz >= kWidth) return false;
        ix = static_cast<int>(gx); iz = static_cast<int>(gz);
        return true;
    }

    const void* Areas()
    {
        if (g_loading || ::ou == NULL || ::ou->player == NULL ||
            ::shou == NULL || !Supported()) return NULL;
        return ::shou->areasList;
    }
}

namespace RegionMap
{
    Place Read(float x, float y, float z)
    {
        Place place;
        const void* areas = Areas();
        int ix = 0, iz = 0;
        if (areas == NULL || !GridPoint(x, z, ix, iz) || !_finite(y)) return place;
        const unsigned generation = g_generation;
        const void* group = NULL;
        if (Copy(At(areas, 0x88 + (ix * kWidth + iz) * kSectorSize + 0x28), &group, sizeof(group)))
            Region(group, place.region, place.regionId);
        if (::ou->zoneMgr != NULL)
        {
            GameData* biome = ::ou->zoneMgr->getBiome(Ogre::Vector3(x, y, z));
            if (generation != g_generation || areas != Areas()) return Place();
            Name(biome, place.biome, place.biomeId);
        }
        return place;
    }

    bool Neighbours(float x, float z, Place& place, std::vector<Neighbour>& rows, bool& partial)
    {
        place = Place(); rows.clear(); partial = false;
        const void* areas = Areas();
        int ix = 0, iz = 0;
        if (areas == NULL || !GridPoint(x, z, ix, iz)) return false;
        std::vector<unsigned char> sectors(kWidth * kWidth * kSectorSize);
        if (!Copy(At(areas, 0x88), &sectors[0], sectors.size())) return false;
        // -2 means missing data; -1 is a known native unassigned area.
        std::vector<int> cells(kWidth * kWidth, -2);
        std::vector<Place> names;
        std::map<const void*, int> groups;
        std::map<std::string, int> identities;
        for (size_t i = 0; i < cells.size(); ++i)
        {
            const void* group = NULL;
            std::memcpy(&group, &sectors[i * kSectorSize + 0x28], sizeof(group));
            if (group == NULL) continue;
            std::map<const void*, int>::iterator found = groups.find(group);
            if (found == groups.end())
            {
                Place entry;
                int index = -2;
                if (Region(group, entry.region, entry.regionId))
                {
                    if (entry.regionId.empty()) { groups[group] = -1; cells[i] = -1; continue; }
                    std::map<std::string, int>::iterator same = identities.find(entry.regionId);
                    if (same != identities.end()) index = same->second;
                    else
                    {
                        index = static_cast<int>(names.size());
                        identities[entry.regionId] = index;
                        names.push_back(entry);
                    }
                }
                else partial = true;
                groups[group] = index;
                cells[i] = index;
            }
            else cells[i] = found->second;
        }
        const int current = cells[ix * kWidth + iz];
        if (current < 0) return false;
        place = names[current];
        // A null neighbour along this region's boundary cannot establish that
        // there is no adjacent region. Keep it distinct from the ocean/NONE.
        for (int gx = 0; gx < kWidth; ++gx)
        for (int gz = 0; gz < kWidth; ++gz)
        {
            if (cells[gx * kWidth + gz] != current) continue;
            if ((gx > 0 && cells[(gx - 1) * kWidth + gz] == -2) ||
                (gx + 1 < kWidth && cells[(gx + 1) * kWidth + gz] == -2) ||
                (gz > 0 && cells[gx * kWidth + gz - 1] == -2) ||
                (gz + 1 < kWidth && cells[gx * kWidth + gz + 1] == -2)) partial = true;
        }
        const std::map<int, RegionTopology::Border> borders =
            RegionTopology::Adjacent(cells, kWidth, current, -kOffset, kStep, x, z);
        for (std::map<int, RegionTopology::Border>::const_iterator it = borders.begin(); it != borders.end(); ++it)
        {
            const Place& neighbour = names[it->first];
            Bearings::View view;
            view.facingKnown = true;
            view.facingX = static_cast<float>(it->second.x - x);
            view.facingZ = static_cast<float>(it->second.z - z);
            Neighbour row;
            row.id = neighbour.regionId; row.name = neighbour.region;
            row.direction = Bearings::Compass(view);
            row.x = static_cast<float>(it->second.x);
            row.z = static_cast<float>(it->second.z);
            row.distance = static_cast<float>(std::sqrt(it->second.distanceSquared));
            rows.push_back(row);
            Log::Write("Regions: neighbour '" + row.name + "' [" + row.id + "] " + row.direction +
                "; frontier " + Text::Decimal(it->second.x, 3) + ", " + Text::Decimal(it->second.z, 3) +
                "; metres " + Text::Decimal(row.distance / Config::SonarUnitsPerMetre(), 3));
        }
        Log::Write("Regions: cursor " + Text::Decimal(x, 3) + ", " + Text::Decimal(z, 3) +
            "; sector " + Text::Signed(ix) + ", " + Text::Signed(iz) + "; '" + place.region +
            "' [" + place.regionId + "]; neighbours " + Text::Number(rows.size()) + (partial ? "; partial." : "; complete."));
        return true;
    }

    unsigned Generation() { return g_generation; }
    void BeginLoad() { ++g_loading; ++g_generation; }
    void EndLoad() { if (g_loading) --g_loading; ++g_generation; }
    void Reset() { ++g_generation; }
}
