// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    FileCard
    --------
    One tile in the file grid: a preview (thumbnail, folder icon or a
    placeholder for files without a preview) plus the name and a subtitle.

    Single click selects/opens details (or enters a folder),
    double click opens the file with the OS default application,
    right click asks for the context menu.
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "FileEntry.h"

class FileCard : public juce::Button
{
public:
    static constexpr int width = 160;
    static constexpr int height = 190;

    explicit FileCard (FileEntryPtr entry);

    const FileEntryPtr& getEntry() const { return entry; }

    /** Overrides the text under the name (defaults to the file size). */
    void setSubtitle (const juce::String& text);

    std::function<void (const FileEntryPtr&)> onOpenDetails;
    std::function<void (const juce::File&)> onEnterFolder;
    std::function<void (FileCard&)> onContextMenu;

    void paintButton (juce::Graphics& g, bool isMouseOver, bool isDown) override;
    bool hitTest (int x, int y) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void paintPreview (juce::Graphics& g, juce::Rectangle<float> area);

    FileEntryPtr entry;
    juce::String subtitle;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FileCard)
};
