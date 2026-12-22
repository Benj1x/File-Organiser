// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    DetailsPanel
    ------------
    The side panel shown when a file is clicked: preview, name, Open/Reveal
    buttons, editable tags and the metadata sections (general, image
    properties, camera/EXIF and AI detection).

    Metadata is read on a background thread; the content scrolls when it
    doesn't fit the window.
*/

#pragma once

#include <JuceHeader.h>
#include <thread>
#include "FileEntry.h"
#include "Metadata.h"

class DetailsPanel : public juce::Component
{
public:
    DetailsPanel();
    ~DetailsPanel() override;

    void showEntry (const FileEntryPtr& entry);
    const FileEntryPtr& getEntry() const { return entry; }

    /** Re-shows the entry's tags after they were changed elsewhere (e.g. a card's right-click menu). */
    void refreshTags();

    /** Opens the inline field for typing a new tag. */
    void beginAddTag();

    /** Called after tags were successfully written to the shown file. */
    std::function<void (const FileEntryPtr&)> onTagsChanged;

    /** Supplies the tags offered by the "+ Existing" menu. */
    std::function<juce::StringArray()> getKnownTags;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    class InfoRow;
    class Content;

    void applyMetadata (const ImageMetadata& md);
    void setTags (const juce::StringArray& tags);
    void removeTag (const juce::String& tag);
    void finishAddTag (const juce::String& tag);
    void showStatus (const juce::String& message);

    FileEntryPtr entry;
    bool canEditTags = false;
    int generation = 0;

    juce::Viewport viewport;
    std::unique_ptr<Content> content;
    std::jthread loader;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DetailsPanel)
};
