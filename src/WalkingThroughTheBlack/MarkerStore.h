// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include <string>
#include <vector>

namespace MarkerStore
{
    struct Record
    {
        std::string handle, base, name;
        unsigned tag;
        Record() : tag(1) {}
    };
    typedef std::vector<Record> Records;
    std::string SaveKey(const std::string& location, const std::string& name);
    bool Read(const std::string& key, Records& records);
    bool Write(const std::string& key, const Records& records);
}
