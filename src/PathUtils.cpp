// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "PathUtils.h"

#if JUCE_WINDOWS
 #include <windows.h>
 #include <vector>
#endif

namespace
{
    [[maybe_unused]] bool isAscii (const juce::String& s)
    {
        for (auto c : s)
            if (c >= 0x80)
                return false;
        return true;
    }
}

std::string toLibraryPath (const juce::File& file)
{
    const auto path = file.getFullPathName();

   #if JUCE_WINDOWS
    if (! isAscii (path))
    {
        std::vector<wchar_t> buffer (32768);
        const auto length = GetShortPathNameW (path.toWideCharPointer(), buffer.data(), (DWORD) buffer.size());
        if (length > 0 && length < buffer.size())
        {
            const juce::String shortPath (buffer.data());
            if (isAscii (shortPath))
                return shortPath.toStdString();
        }
    }
   #endif

    return path.toStdString();
}
