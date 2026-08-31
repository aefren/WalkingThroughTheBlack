// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Paths.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <vector>

namespace Paths
{
    std::wstring ModuleFolder()
    {
        // Take the address of this very function to find the module that
        // contains it. GetModuleHandleW(NULL) would hand back kenshi_x64.exe,
        // which is the game's folder, not ours.
        HMODULE self = NULL;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<LPCWSTR>(&ModuleFolder),
                                &self))
        {
            return std::wstring();
        }

        // GetModuleFileNameW truncates instead of failing when the buffer is too
        // small, so grow until it fits rather than trusting MAX_PATH.
        std::vector<wchar_t> buffer(MAX_PATH);
        for (;;)
        {
            const DWORD written = GetModuleFileNameW(self, &buffer[0],
                                                     static_cast<DWORD>(buffer.size()));
            if (written == 0)
            {
                return std::wstring();
            }
            if (written < buffer.size())
            {
                break;
            }
            if (buffer.size() >= 32768)
            {
                return std::wstring();
            }
            buffer.resize(buffer.size() * 2);
        }

        std::wstring path(&buffer[0]);
        const std::wstring::size_type slash = path.find_last_of(L"\\/");
        if (slash == std::wstring::npos)
        {
            return std::wstring();
        }
        return path.substr(0, slash);
    }
}
