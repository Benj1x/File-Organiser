// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    TagMenu
    -------
    A popup checklist of tags for one file. Clicking a tag adds or removes it
    straight away and keeps the menu open, so several tags can be applied in
    one go. Used by the details panel and the file cards' right-click menu.
*/

#pragma once

#include <JuceHeader.h>
#include "FileEntry.h"

namespace TagMenu
{
    /** Shows the menu at the mouse (styled like `target`), listing `knownTags` plus the file's own tags.
        `onChanged` is called after each successful write (entry->tags is already updated).
        When `onNewTag` is set, the menu starts with a "New tag..." item that calls it. */
    void show (juce::Component& target,
               const FileEntryPtr& entry,
               const juce::StringArray& knownTags,
               std::function<void()> onChanged,
               std::function<void()> onNewTag = nullptr);
}
