// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    PathUtils
    ---------
    Exiv2 and Poppler open files from a narrow std::string. On Linux/macOS
    that's UTF-8 and just works; on Windows it's the ANSI code page, which
    can't represent every file name, so non-ASCII paths are passed as their
    8.3 short path instead (pure ASCII when short names are enabled).
*/

#pragma once

#include <juce_core/juce_core.h>
#include <string>

std::string toLibraryPath (const juce::File& file);
