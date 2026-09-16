// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "MarkerStore.h"
#include "Paths.h"
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <objbase.h>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>

namespace
{
    const unsigned kMaximumRecords = 100000;
    const unsigned kMaximumString = 32768;
    std::wstring FilePath(const std::string& key)
    {
        // The original key is also inside the file. A hash collision is
        // rejected, never allowed to mix or overwrite two saves' favourites.
        unsigned long long hash = 14695981039346656037ULL;
        for (size_t i = 0; i < key.size(); ++i)
        {
            hash ^= static_cast<unsigned char>(key[i]);
            hash *= 1099511628211ULL;
        }
        std::wostringstream name;
        name << std::hex << hash;
        return Paths::ModuleFolder() + L"\\markers\\" + name.str() + L".dat";
    }
    bool ReadNumber(std::istream& file, unsigned& value)
    {
        unsigned char bytes[4];
        if (!file.read(reinterpret_cast<char*>(bytes), 4)) return false;
        value = bytes[0] | (static_cast<unsigned>(bytes[1]) << 8) |
            (static_cast<unsigned>(bytes[2]) << 16) | (static_cast<unsigned>(bytes[3]) << 24);
        return true;
    }
    void WriteNumber(std::ostream& file, unsigned value)
    {
        for (unsigned i = 0; i < 4; ++i) file.put(static_cast<char>((value >> (i * 8)) & 255));
    }
    bool ReadText(std::istream& file, std::string& text)
    {
        unsigned length = 0;
        if (!ReadNumber(file, length) || length > kMaximumString) return false;
        text.assign(length, '\0');
        return length == 0 || !!file.read(&text[0], length);
    }
    void WriteText(std::ostream& file, const std::string& text)
    {
        WriteNumber(file, static_cast<unsigned>(text.size()));
        file.write(text.data(), static_cast<std::streamsize>(text.size()));
    }
    bool ReadHeader(std::istream& file, const std::string& key)
    {
        unsigned magic = 0;
        std::string stored;
        return ReadNumber(file, magic) && magic == 0x314d5457 &&
            ReadText(file, stored) && stored == key;
    }
    bool ValidCampaign(const std::string& campaign)
    {
        if (campaign.size() != 41 || campaign.substr(0, 9) != "campaign:") return false;
        return campaign.find_first_not_of("0123456789abcdef", 9) == std::string::npos;
    }
}

namespace MarkerStore
{
    std::string SaveKey(const std::string& location, const std::string& name)
    {
        if (name.empty()) return std::string();
        std::string key = location;
        while (!key.empty() && (key[key.size() - 1] == '/' || key[key.size() - 1] == '\\'))
            key.resize(key.size() - 1);
        key += "\\" + name;
        for (size_t i = 0; i < key.size(); ++i)
        {
            if (key[i] == '/') key[i] = '\\';
            if (key[i] >= 'A' && key[i] <= 'Z') key[i] = static_cast<char>(key[i] - 'A' + 'a');
        }
        return key;
    }

    bool Read(const std::string& key, Records& records, bool required)
    {
        records.clear();
        if (key.empty()) return true;
        try
        {
            const std::wstring path = FilePath(key);
            if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
            {
                const DWORD error = GetLastError();
                return !required && (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND);
            }
            std::ifstream file(path.c_str(), std::ios::binary);
            unsigned count = 0;
            if (!ReadHeader(file, key) || !ReadNumber(file, count) || count > kMaximumRecords) return false;
            Records loaded;
            std::set<std::string> identities;
            for (unsigned i = 0; i < count; ++i)
            {
                Record record;
                if (!ReadText(file, record.handle) || !ReadText(file, record.base) ||
                    !ReadText(file, record.name) || !ReadNumber(file, record.tag) ||
                    record.tag < 1 || record.tag > FocusCount || record.handle.empty() ||
                    !identities.insert(record.handle).second) return false;
                loaded.push_back(record);
            }
            if (file.peek() != std::char_traits<char>::eof()) return false;
            records.swap(loaded);
            return true;
        }
        catch (...) { return false; }
    }

    std::string NewCampaign()
    {
        GUID id;
        if (FAILED(CoCreateGuid(&id))) return std::string();
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&id);
        std::ostringstream key;
        key << "campaign:" << std::hex << std::setfill('0');
        for (size_t i = 0; i < sizeof(id); ++i)
            key << std::setw(2) << static_cast<unsigned>(bytes[i]);
        return key.str();
    }

    bool ReadCampaign(const std::string& saveKey, std::string& campaign)
    {
        campaign.clear();
        if (saveKey.empty()) return false;
        try
        {
            const std::wstring path = FilePath(saveKey) + L".link";
            if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
            {
                const DWORD error = GetLastError();
                return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
            }
            std::ifstream file(path.c_str(), std::ios::binary);
            unsigned magic = 0;
            std::string stored, loaded;
            if (!ReadNumber(file, magic) || magic != 0x314c5457 ||
                !ReadText(file, stored) || stored != saveKey ||
                !ReadText(file, loaded) || !ValidCampaign(loaded) ||
                file.peek() != std::char_traits<char>::eof()) return false;
            campaign = loaded;
            return true;
        }
        catch (...) { return false; }
    }

    bool LinkCampaign(const std::string& saveKey, const std::string& campaign)
    {
        if (saveKey.empty() || saveKey.size() > kMaximumString || !ValidCampaign(campaign)) return false;
        const std::wstring path = FilePath(saveKey) + L".link";
        const std::wstring temporary = path + L".tmp";
        try
        {
            std::string existing;
            if (!ReadCampaign(saveKey, existing)) return false;
            if (existing == campaign) return true;
            // The shared list must exist before a save can point to it.
            Records records;
            if (!Read(campaign, records, true)) return false;
            std::ofstream file(temporary.c_str(), std::ios::binary | std::ios::trunc);
            if (!file.is_open()) return false;
            WriteNumber(file, 0x314c5457);
            WriteText(file, saveKey);
            WriteText(file, campaign);
            file.close();
            const bool saved = !file.fail() && MoveFileExW(temporary.c_str(), path.c_str(),
                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
            if (!saved) DeleteFileW(temporary.c_str());
            return saved;
        }
        catch (...) { DeleteFileW(temporary.c_str()); return false; }
    }

    bool Write(const std::string& key, const Records& records)
    {
        if (key.empty() || key.size() > kMaximumString || records.size() > kMaximumRecords) return false;
        const std::wstring path = FilePath(key);
        const std::wstring temporary = path + L".tmp";
        try
        {
            const std::wstring folder = Paths::ModuleFolder() + L"\\markers";
            if (!CreateDirectoryW(folder.c_str(), NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
            if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES)
            {
                Records existing;
                if (!Read(key, existing, true)) return false;
            }
            std::ofstream file(temporary.c_str(), std::ios::binary | std::ios::trunc);
            if (!file.is_open()) return false;
            WriteNumber(file, 0x314d5457);
            WriteText(file, key);
            WriteNumber(file, static_cast<unsigned>(records.size()));
            for (size_t i = 0; i < records.size(); ++i)
            {
                const Record& record = records[i];
                if (record.handle.size() > kMaximumString || record.base.size() > kMaximumString ||
                    record.name.size() > kMaximumString) { file.close(); DeleteFileW(temporary.c_str()); return false; }
                WriteText(file, record.handle);
                WriteText(file, record.base);
                WriteText(file, record.name);
                WriteNumber(file, record.tag);
            }
            file.close();
            const bool saved = !file.fail() && MoveFileExW(temporary.c_str(), path.c_str(),
                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != FALSE;
            if (!saved) DeleteFileW(temporary.c_str());
            return saved;
        }
        catch (...) { DeleteFileW(temporary.c_str()); return false; }
    }
}
