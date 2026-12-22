// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    MainComponent
    -------------
    The application's main view: sidebar, toolbar, the file grid and the
    details side panel. It owns the browsing state (current folder, loaded
    entries, search results) and runs directory loading and recursive tag
    searches on background threads.
*/

#pragma once

#include <JuceHeader.h>
#include <thread>
#include <unordered_map>
#include "DetailsPanel.h"
#include "FileCard.h"
#include "FileScanner.h"
#include "Sidebar.h"
#include "SearchQuery.h"
#include "AppLookAndFeel.h"
#include "TopToolbar.h"

class MainComponent : public juce::Component,
                      private juce::Timer
{
public:
    /** Opens `startDir` if it's a folder, otherwise Pictures (or the home folder). */
    explicit MainComponent (const juce::File& startDir = {});
    ~MainComponent() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;

private:
    class FilesContainer;

    // Navigation & loading
    // Takes a copy: callers may pass a path owned by a widget that navigation deletes.
    void navigateTo (juce::File dir);

    /** Navigates on the next message-loop pass. Use from click handlers: navigating
        rebuilds breadcrumbs and cards, deleting the widget whose handler is running. */
    void requestNavigate (const juce::File& dir);
    void reloadDirectory();
    void onDirectoryListed (FileScanner::ListResult result);
    void applyDetails (const FileEntryPtr& entry, FileScanner::DetailsResult details, bool isDirectoryEntry);

    // Search
    void timerCallback() override;
    void applySearch();
    void startRecursiveSearch();
    void stopRecursiveSearch();

    // Grid
    void rebuildCards();
    void layoutCards();
    void sortEntries (std::vector<FileEntryPtr>& entries) const;
    void updateStatusMessage();

    void openDetails (const FileEntryPtr& entry);
    void showCardTagMenu (FileCard& card);

    /** Records tags for the "existing tags" menus and repaints the entry's card. */
    void entryTagsChanged (const FileEntryPtr& entry);
    void openTagManager();

    static constexpr int sidebarWidth = 190;
    static constexpr int toolbarHeight = 56;
    static constexpr int maxSearchResults = 2000;

    juce::File currentDirectory;
    SortMode sortMode = SortMode::Name;

    // Every tag seen this session; offered by the "existing tags" menus.
    juce::StringArray knownTags;

    // Directory listing
    std::vector<FileEntryPtr> directoryEntries;
    bool loadingDirectory = false;
    juce::String listError;
    int directoryGeneration = 0;
    int pendingDetails = 0;

    // Search
    SearchQuery activeQuery;
    juce::String activeQueryText;
    std::vector<FileEntryPtr> searchResults;
    bool showingSearchResults = false;
    bool searching = false;
    int searchChecked = 0;
    bool searchHitLimit = false;
    int searchGeneration = 0;

    // UI
    TopToolbar toolbar;
    Sidebar sidebar { [this] (const juce::File& dir) { requestNavigate (dir); } };
    juce::Viewport filesViewport;
    std::unique_ptr<FilesContainer> filesContainer;
    juce::OwnedArray<FileCard> cards;
    std::unordered_map<const FileEntry*, FileCard*> cardForEntry;
    /** juce::SidePanel takes its background (incl. the title bar) and close-button
        colours from its LookAndFeel, not from setColour() on the panel. */
    struct SidePanelLookAndFeel : AppLookAndFeel
    {
        SidePanelLookAndFeel();
        juce::Font getSidePanelTitleFont (juce::SidePanel&) override;
    };

    SidePanelLookAndFeel sidePanelLookAndFeel; // must outlive detailsSidePanel
    DetailsPanel* details = nullptr; // owned by detailsSidePanel
    juce::SidePanel detailsSidePanel { "Details", 360, false };
    juce::TooltipWindow tooltipWindow { this, 600 };

    // Background work. Declared last so they're stopped/joined first on destruction.
    std::jthread directoryWorker;
    std::jthread searchWorker;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
