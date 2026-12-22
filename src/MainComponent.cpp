// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "MainComponent.h"
#include "ColoursPalette.h"
#include "Metadata.h"
#include "TagManager.h"
#include "TagMenu.h"

//==============================================================================
/** The scrollable grid content; draws a centred message when it has nothing to show. */
class MainComponent::FilesContainer : public juce::Component
{
public:
    void setMessage (const juce::String& title, const juce::String& detail = {})
    {
        if (title == message && detail == subMessage)
            return;
        message = title;
        subMessage = detail;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        if (message.isEmpty())
            return;

        // Centre in the visible part of the viewport rather than the whole content.
        auto area = getParentComponent() != nullptr ? getLocalArea (getParentComponent(), getParentComponent()->getLocalBounds())
                                                    : getLocalBounds();
        area = area.withSizeKeepingCentre (juce::jmin (area.getWidth() - 40, 460), 90);

        g.setColour (ColoursPalette::textMain);
        g.setFont (juce::FontOptions (18.0f));
        g.drawFittedText (message, area.removeFromTop (30), juce::Justification::centred, 1);

        g.setColour (ColoursPalette::textSecondary);
        g.setFont (juce::FontOptions (13.0f));
        g.drawFittedText (subMessage, area, juce::Justification::centredTop, 3);
    }

private:
    juce::String message, subMessage;
};

//==============================================================================
MainComponent::MainComponent (const juce::File& startDir) : filesContainer (std::make_unique<FilesContainer>())
{
    setWantsKeyboardFocus (true);

    addAndMakeVisible (toolbar);
    toolbar.onNavigate = [this] (const juce::File& dir) { requestNavigate (dir); };
    toolbar.onSortChanged = [this] (SortMode mode)
    {
        sortMode = mode;
        rebuildCards();
    };
    toolbar.onManageTags = [this] { openTagManager(); };
    toolbar.searchField.onTextChange = [this] { startTimer (250); }; // debounce typing
    toolbar.searchField.onReturnKey = [this] { stopTimer(); applySearch(); };
    toolbar.searchField.onEscapeKey = [this] { toolbar.searchField.clear(); stopTimer(); applySearch(); grabKeyboardFocus(); };

    addAndMakeVisible (sidebar);

    filesViewport.setViewedComponent (filesContainer.get(), false);
    filesViewport.setScrollBarsShown (true, false);
    filesViewport.setScrollBarThickness (10);
    filesViewport.setSingleStepSizes (40, 40);
    addAndMakeVisible (filesViewport);

    auto panel = std::make_unique<DetailsPanel>();
    details = panel.get();
    details->onTagsChanged = [this] (const FileEntryPtr& entry) { entryTagsChanged (entry); };
    details->getKnownTags = [this] { return knownTags; };
    detailsSidePanel.setContent (panel.release(), true);
    detailsSidePanel.setLookAndFeel (&sidePanelLookAndFeel);
    addAndMakeVisible (detailsSidePanel);
    detailsSidePanel.showOrHide (false);

    setSize (1000, 650);

    auto pictures = juce::File::getSpecialLocation (juce::File::userPicturesDirectory);
    if (startDir.isDirectory())
        navigateTo (startDir);
    else
        navigateTo (pictures.isDirectory() ? pictures : juce::File::getSpecialLocation (juce::File::userHomeDirectory));
}

MainComponent::~MainComponent()
{
    stopTimer();
    detailsSidePanel.setLookAndFeel (nullptr);
}

MainComponent::SidePanelLookAndFeel::SidePanelLookAndFeel()
{
    setColour (juce::SidePanel::backgroundColour, ColoursPalette::panelTitleBar);
    setColour (juce::SidePanel::titleTextColour, ColoursPalette::textMain);
    setColour (juce::SidePanel::shadowBaseColour, juce::Colours::black);
    setColour (juce::SidePanel::dismissButtonNormalColour, ColoursPalette::textSecondary);
    setColour (juce::SidePanel::dismissButtonOverColour, ColoursPalette::textMain);
    setColour (juce::SidePanel::dismissButtonDownColour, ColoursPalette::highlight);

}

juce::Font MainComponent::SidePanelLookAndFeel::getSidePanelTitleFont (juce::SidePanel&)
{
    return juce::Font (juce::FontOptions (18.0f, juce::Font::bold));
}

//==============================================================================
void MainComponent::requestNavigate (const juce::File& dir)
{
    juce::Component::SafePointer<MainComponent> safe (this);
    juce::MessageManager::callAsync ([safe, dir]
    {
        if (safe != nullptr)
            safe->navigateTo (dir);
    });
}

void MainComponent::navigateTo (juce::File dir)
{
    currentDirectory = dir;
    toolbar.setCurrentDirectory (dir);
    sidebar.setCurrentDirectory (dir);
    detailsSidePanel.showOrHide (false);

    // A new folder starts with a fresh search.
    stopTimer();
    toolbar.searchField.setText ({}, juce::dontSendNotification);
    activeQuery = {};
    activeQueryText.clear();
    stopRecursiveSearch();

    reloadDirectory();
    filesViewport.setViewPosition (0, 0);
}

void MainComponent::reloadDirectory()
{
    const int gen = ++directoryGeneration;
    directoryEntries.clear();
    listError.clear();
    loadingDirectory = true;
    pendingDetails = 0;
    rebuildCards();

    juce::Component::SafePointer<MainComponent> safe (this);

    directoryWorker = std::jthread ([safe, gen, dir = currentDirectory] (std::stop_token stop)
    {
        auto result = FileScanner::listDirectory (dir, stop);
        if (stop.stop_requested())
            return;

        std::vector<FileEntryPtr> pending;
        for (auto& e : result.entries)
            if (! e->detailsLoaded)
                pending.push_back (e);

        juce::MessageManager::callAsync ([safe, gen, result = std::move (result)]() mutable
        {
            if (safe != nullptr && safe->directoryGeneration == gen)
                safe->onDirectoryListed (std::move (result));
        });

        // Thumbnails and tags trickle in afterwards.
        FileScanner::loadDetailsParallel (pending, stop, [safe, gen] (const FileEntryPtr& entry, FileScanner::DetailsResult d)
        {
            juce::MessageManager::callAsync ([safe, gen, entry, d = std::move (d)]() mutable
            {
                if (safe != nullptr && safe->directoryGeneration == gen)
                    safe->applyDetails (entry, std::move (d), true);
            });
        });
    });
}

void MainComponent::onDirectoryListed (FileScanner::ListResult result)
{
    loadingDirectory = false;
    listError = result.error;
    directoryEntries = std::move (result.entries);

    pendingDetails = 0;
    for (auto& e : directoryEntries)
        if (! e->detailsLoaded)
            ++pendingDetails;

    if (! showingSearchResults)
        rebuildCards();
}

void MainComponent::applyDetails (const FileEntryPtr& entry, FileScanner::DetailsResult d, bool isDirectoryEntry)
{
    entry->thumbnail = d.thumbnail.isValid() ? d.thumbnail
                                             : Thumbnailer::renderDeferred (d.deferredThumbnail, FileScanner::thumbnailSize);
    entry->resolution = d.resolution;
    entry->tags = d.tags;
    entry->detailsLoaded = true;
    entryTagsChanged (entry);

    if (details->getEntry() == entry && detailsSidePanel.isPanelShowing())
        details->showEntry (entry); // now with a thumbnail

    // Sorting by tags needs every file's tags; re-sort once they're all in.
    if (isDirectoryEntry && --pendingDetails == 0 && sortMode == SortMode::Tags && ! showingSearchResults)
        rebuildCards();
}

//==============================================================================
void MainComponent::timerCallback()
{
    stopTimer();
    applySearch();
}

void MainComponent::applySearch()
{
    const auto text = toolbar.searchField.getText().trim();
    if (text == activeQueryText)
        return;

    activeQueryText = text;
    activeQuery = SearchQuery::parse (text);

    // Tag searches look through all subfolders; everything else filters the current folder.
    if (activeQuery.hasTagTerms())
        startRecursiveSearch();
    else
        stopRecursiveSearch();

    rebuildCards();
    filesViewport.setViewPosition (0, 0);
}

void MainComponent::startRecursiveSearch()
{
    const int gen = ++searchGeneration;
    showingSearchResults = true;
    searching = true;
    searchChecked = 0;
    searchHitLimit = false;
    searchResults.clear();
    toolbar.setSearchScopeText ("Results in " + currentDirectory.getFileName() + " and subfolders");

    juce::Component::SafePointer<MainComponent> safe (this);

    searchWorker = std::jthread ([safe, gen, root = currentDirectory, query = activeQuery] (std::stop_token stop)
    {
        std::vector<FileEntryPtr> matches;
        int checked = 0;

        FileScanner::walkFiles (root, stop, [&] (const juce::File& file)
        {
            if (FileScanner::classify (file) != FileKind::Image) // only images carry tags
                return true;

            auto entry = FileScanner::makeEntry (file);
            entry->tags = Metadata::readTags (file);
            if (query.matches (*entry))
                matches.push_back (entry);

            if (++checked % 250 == 0)
            {
                juce::MessageManager::callAsync ([safe, gen, checked]
                {
                    if (safe != nullptr && safe->searchGeneration == gen)
                    {
                        safe->searchChecked = checked;
                        safe->updateStatusMessage();
                    }
                });
            }

            return (int) matches.size() < maxSearchResults;
        });

        if (stop.stop_requested())
            return;

        juce::MessageManager::callAsync ([safe, gen, matches, checked]
        {
            if (safe == nullptr || safe->searchGeneration != gen)
                return;

            safe->searching = false;
            safe->searchChecked = checked;
            safe->searchHitLimit = (int) matches.size() >= maxSearchResults;
            safe->searchResults = matches;
            safe->rebuildCards();
        });

        FileScanner::loadDetailsParallel (matches, stop, [safe, gen] (const FileEntryPtr& entry, FileScanner::DetailsResult d)
        {
            juce::MessageManager::callAsync ([safe, gen, entry, d = std::move (d)]() mutable
            {
                if (safe != nullptr && safe->searchGeneration == gen)
                    safe->applyDetails (entry, std::move (d), false);
            });
        });
    });
}

void MainComponent::stopRecursiveSearch()
{
    ++searchGeneration;
    searchWorker = {}; // requests stop and joins
    showingSearchResults = false;
    searching = false;
    searchResults.clear();
    toolbar.setSearchScopeText ({});
}

//==============================================================================
void MainComponent::sortEntries (std::vector<FileEntryPtr>& entries) const
{
    auto tagKey = [] (const FileEntry& e)
    {
        auto tags = e.tags;
        tags.sortNatural();
        return tags.joinIntoString (",").toLowerCase();
    };

    std::stable_sort (entries.begin(), entries.end(), [this, &tagKey] (const FileEntryPtr& a, const FileEntryPtr& b)
    {
        const bool aFolder = a->kind == FileKind::Folder, bFolder = b->kind == FileKind::Folder;
        if (aFolder != bFolder)
            return aFolder; // folders first

        switch (sortMode)
        {
            case SortMode::DateModified:
                if (a->modified != b->modified)
                    return a->modified > b->modified;
                break;

            case SortMode::Size:
                if (a->sizeBytes != b->sizeBytes)
                    return a->sizeBytes > b->sizeBytes;
                break;

            case SortMode::Tags:
            {
                const auto ka = tagKey (*a), kb = tagKey (*b);
                if (ka.isEmpty() != kb.isEmpty())
                    return kb.isEmpty(); // tagged files first
                if (ka != kb)
                    return ka.compareNatural (kb) < 0;
                break;
            }

            case SortMode::Name:
            default:
                break;
        }

        return a->name.compareNatural (b->name) < 0;
    });
}

void MainComponent::rebuildCards()
{
    const auto& source = showingSearchResults ? searchResults : directoryEntries;

    std::vector<FileEntryPtr> visible;
    visible.reserve (source.size());
    for (auto& e : source)
        if (activeQuery.isEmpty() || activeQuery.matches (*e))
            visible.push_back (e);

    sortEntries (visible);

    cards.clear();
    cardForEntry.clear();

    for (auto& entry : visible)
    {
        auto* card = cards.add (new FileCard (entry));
        card->onEnterFolder = [this] (const juce::File& dir) { requestNavigate (dir); };
        card->onOpenDetails = [this] (const FileEntryPtr& e) { openDetails (e); };
        card->onContextMenu = [this] (FileCard& c) { showCardTagMenu (c); };

        if (showingSearchResults)
        {
            // Show where the result lives instead of its size.
            auto folder = entry->file.getParentDirectory().getRelativePathFrom (currentDirectory);
            card->setSubtitle (folder == "." ? juce::String ("in this folder") : "in " + folder);
        }

        filesContainer->addAndMakeVisible (card);
        cardForEntry[entry.get()] = card;
    }

    layoutCards();
    updateStatusMessage();
}

void MainComponent::layoutCards()
{
    const int padding = 4, gap = 18;
    const int available = juce::jmax (FileCard::width, filesViewport.getWidth() - filesViewport.getScrollBarThickness() - 2 * padding);
    const int cols = juce::jmax (1, (available + gap) / (FileCard::width + gap));

    // Spread leftover width across the gaps so the grid fills the row.
    const int gapX = cols > 1 ? (available - cols * FileCard::width) / (cols - 1) : 0;
    const int startX = padding + (cols == 1 ? (available - FileCard::width) / 2 : 0);

    int i = 0;
    for (auto* card : cards)
    {
        const int col = i % cols, row = i / cols;
        card->setBounds (startX + col * (FileCard::width + gapX), padding + row * (FileCard::height + gap),
                         FileCard::width, FileCard::height);
        ++i;
    }

    const int rows = (cards.size() + cols - 1) / cols;
    const int contentHeight = rows > 0 ? padding * 2 + rows * FileCard::height + (rows - 1) * gap : 0;
    filesContainer->setSize (available + 2 * padding, juce::jmax (filesViewport.getHeight(), contentHeight));
}

void MainComponent::updateStatusMessage()
{
    if (showingSearchResults && searching)
    {
        filesContainer->setMessage ("Searching subfolders...",
                                    juce::String (searchChecked) + " images checked");
        return;
    }

    if (! cards.isEmpty())
    {
        filesContainer->setMessage ({});
        return;
    }

    if (loadingDirectory && ! showingSearchResults)
        filesContainer->setMessage ("Loading " + currentDirectory.getFileName() + "...");
    else if (listError.isNotEmpty() && ! showingSearchResults)
        filesContainer->setMessage ("Can't open this folder", listError);
    else if (! activeQuery.isEmpty())
        filesContainer->setMessage (juce::String::fromUTF8 ("No files match \xe2\x80\x9c") + activeQueryText + juce::String::fromUTF8 ("\xe2\x80\x9d"),
                                    showingSearchResults
                                        ? "Searched " + juce::String (searchChecked) + " images in this folder and its subfolders."
                                        : "Only this folder is searched by name. Use tag:name to search subfolders by tag.");
    else
        filesContainer->setMessage ("This folder is empty");
}

//==============================================================================
void MainComponent::openDetails (const FileEntryPtr& entry)
{
    details->showEntry (entry);
    detailsSidePanel.showOrHide (true);
}

void MainComponent::entryTagsChanged (const FileEntryPtr& entry)
{
    for (auto& tag : entry->tags)
        knownTags.addIfNotAlreadyThere (tag, true);

    if (auto it = cardForEntry.find (entry.get()); it != cardForEntry.end())
        it->second->repaint();
}

void MainComponent::showCardTagMenu (FileCard& card)
{
    const auto entry = card.getEntry();
    if (entry->kind != FileKind::Image) // only images carry tags
        return;

    juce::Component::SafePointer<MainComponent> safe (this);

    TagMenu::show (card, entry, knownTags,
                   [safe, entry]
                   {
                       if (safe == nullptr)
                           return;
                       safe->entryTagsChanged (entry);
                       if (safe->details->getEntry() == entry)
                           safe->details->refreshTags();
                   },
                   [safe, entry]
                   {
                       if (safe == nullptr)
                           return;
                       safe->openDetails (entry);
                       safe->details->beginAddTag();
                   });
}

void MainComponent::openTagManager()
{
    juce::Component::SafePointer<MainComponent> safe (this);

    TagManager::Callbacks callbacks;
    callbacks.showFilesWithTag = [safe] (const juce::String& tag)
    {
        if (safe == nullptr)
            return;
        const auto term = tag.containsChar (' ') ? tag.quoted() : tag;
        safe->toolbar.searchField.setText ("tag:" + term, juce::dontSendNotification);
        safe->stopTimer();
        safe->applySearch();
    };
    callbacks.tagsModified = [safe]
    {
        if (safe == nullptr)
            return;
        safe->knownTags.clear(); // renamed/removed tags are gathered again as files reload
        safe->reloadDirectory();
        if (safe->showingSearchResults)
        {
            safe->activeQueryText.clear(); // force the search to run again
            safe->applySearch();
        }
    };

    TagManager::launch (currentDirectory, std::move (callbacks), this);
}

//==============================================================================
bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    const auto parent = currentDirectory.getParentDirectory();

    if (key == juce::KeyPress::backspaceKey
        || key == juce::KeyPress (juce::KeyPress::upKey, juce::ModifierKeys::altModifier, 0))
    {
        if (parent != currentDirectory)
            navigateTo (parent);
        return true;
    }

    if (key == juce::KeyPress ('f', juce::ModifierKeys::commandModifier, 0))
    {
        toolbar.searchField.grabKeyboardFocus();
        toolbar.searchField.selectAll();
        return true;
    }

    if (key == juce::KeyPress::F5Key)
    {
        reloadDirectory();
        return true;
    }

    if (key == juce::KeyPress::escapeKey && detailsSidePanel.isPanelShowing())
    {
        detailsSidePanel.showOrHide (false);
        return true;
    }

    return false;
}

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (ColoursPalette::background);

    g.setColour (ColoursPalette::toolbarBackground);
    g.fillRect (getLocalBounds().withTrimmedLeft (sidebarWidth).removeFromTop (toolbarHeight));
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    auto sidebarArea = area.removeFromLeft (sidebarWidth);
    toolbar.setBounds (area.removeFromTop (toolbarHeight));

    sidebar.setBounds (sidebarArea);

    filesViewport.setBounds (area.reduced (16, 14));
    layoutCards();
}
