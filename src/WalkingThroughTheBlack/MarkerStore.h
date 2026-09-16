// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <string>
#include <vector>

namespace MarkerStore
{
    enum { FocusCount = 7 };
    struct Record
    {
        std::string handle, base, name;
        unsigned tag;
        Record() : tag(1) {}
    };
    typedef std::vector<Record> Records;
    std::string SaveKey(const std::string& location, const std::string& name);
    bool Read(const std::string& key, Records& records, bool required = false);
    bool Write(const std::string& key, const Records& records);
    std::string NewCampaign();
    // An absent link is a legacy save; a broken link must not revive old data.
    bool ReadCampaign(const std::string& saveKey, std::string& campaign);
    bool LinkCampaign(const std::string& saveKey, const std::string& campaign);
}
