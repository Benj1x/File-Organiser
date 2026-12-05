// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    TagManager
    ----------
    A dialog listing every tag used in a folder (and its subfolders) with the
    number of files carrying it. A selected tag can be shown in the browser,
    renamed or removed from all of its files.
*/

#pragma once

#include <JuceHeader.h>
#include <thread>

class TagManager : public juce::Component,
                   private juce::ListBoxModel
{
public:
    struct Callbacks
    {
        std::function<void (const juce::String& tag)> showFilesWithTag;
        std::function<void()> tagsModified;
    };

    /** Opens the tag manager for `root` in its own window. */
    static void launch (const juce::File& root, Callbacks callbacks, juce::Component* parent);

    TagManager (const juce::File& root, Callbacks callbacks);
    ~TagManager() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    struct TagInfo
    {
        juce::String name;
        juce::Array<juce::File> files;
    };

    void startScan();
    void runBulkEdit (const juce::String& verb, std::function<bool (const juce::File&)> edit);
    void updateButtons();
    void setBusy (bool busy, const juce::String& status);
    const TagInfo* getSelected() const;
    void closeWindow();

    // ListBoxModel
    int getNumRows() override { return (int) tags.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected) override;
    void selectedRowsChanged (int) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;

    juce::File root;
    Callbacks callbacks;
    std::vector<TagInfo> tags;
    int generation = 0;
    bool deleteArmed = false;
    bool isBusy = false;
    juce::String lastActionMessage; // shown after the rescan that follows an edit

    juce::Label titleLabel, statusLabel;
    juce::ListBox list { "Tags", this };
    juce::TextButton showButton { "Show files" }, renameButton { "Rename" }, deleteButton { "Remove tag" }, refreshButton { "Rescan" };
    juce::TextEditor renameField;

    std::jthread worker;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TagManager)
};
