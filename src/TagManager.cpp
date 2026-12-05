// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "TagManager.h"
#include "ColoursPalette.h"
#include "FileScanner.h"
#include "Metadata.h"
#include <map>

namespace
{
    void styleButton (juce::TextButton& b, bool primary = false)
    {
        b.setColour (juce::TextButton::buttonColourId, primary ? ColoursPalette::primaryButton : ColoursPalette::searchBoxBackground);
        b.setColour (juce::TextButton::textColourOffId, ColoursPalette::textMain);
        b.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
}

void TagManager::launch (const juce::File& root, Callbacks callbacks, juce::Component* parent)
{
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (new TagManager (root, std::move (callbacks)));
    options.dialogTitle = "Tags";
    options.dialogBackgroundColour = ColoursPalette::background;
    options.componentToCentreAround = parent;
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = true;
    options.resizable = true;
    options.launchAsync();
}

TagManager::TagManager (const juce::File& rootDir, Callbacks cb)
    : root (rootDir), callbacks (std::move (cb))
{
    titleLabel.setText ("Tags in " + root.getFullPathName(), juce::dontSendNotification);
    titleLabel.setTooltip ("Includes all subfolders");
    titleLabel.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, ColoursPalette::textMain);
    titleLabel.setMinimumHorizontalScale (1.0f);
    addAndMakeVisible (titleLabel);

    statusLabel.setFont (juce::FontOptions (13.0f));
    statusLabel.setColour (juce::Label::textColourId, ColoursPalette::textSecondary);
    addAndMakeVisible (statusLabel);

    list.setRowHeight (30);
    list.setColour (juce::ListBox::backgroundColourId, ColoursPalette::sidebarBackground);
    list.setColour (juce::ListBox::outlineColourId, ColoursPalette::searchBoxOutline);
    list.setOutlineThickness (1);
    addAndMakeVisible (list);

    renameField.setTextToShowWhenEmpty ("New name for the selected tag", ColoursPalette::hintText);
    renameField.setColour (juce::TextEditor::backgroundColourId, ColoursPalette::searchBoxBackground);
    renameField.setColour (juce::TextEditor::outlineColourId, ColoursPalette::searchBoxOutline);
    renameField.setColour (juce::TextEditor::textColourId, ColoursPalette::textMain);
    renameField.onTextChange = [this] { updateButtons(); };
    renameField.onReturnKey = [this] { if (renameButton.isEnabled()) renameButton.triggerClick(); };
    addAndMakeVisible (renameField);

    styleButton (showButton, true);
    styleButton (renameButton);
    styleButton (deleteButton);
    styleButton (refreshButton);

    showButton.onClick = [this]
    {
        if (auto* t = getSelected())
        {
            if (callbacks.showFilesWithTag)
                callbacks.showFilesWithTag (t->name);
            closeWindow();
        }
    };

    renameButton.onClick = [this]
    {
        auto* t = getSelected();
        const auto newName = renameField.getText().trim();
        if (t == nullptr || newName.isEmpty())
            return;

        const auto oldName = t->name;
        runBulkEdit ("Renamed", [oldName, newName] (const juce::File& f) { return Metadata::renameTag (f, oldName, newName); });
        renameField.clear();
    };

    deleteButton.onClick = [this]
    {
        auto* t = getSelected();
        if (t == nullptr)
            return;

        if (! deleteArmed) // two-step confirmation, this edits files on disk
        {
            deleteArmed = true;
            deleteButton.setButtonText ("Click to confirm (" + juce::String (t->files.size()) + " files)");
            deleteButton.setColour (juce::TextButton::buttonColourId, ColoursPalette::danger.darker (0.4f));
            resized();
            return;
        }

        const auto name = t->name;
        runBulkEdit ("Removed from", [name] (const juce::File& f) { return Metadata::removeTag (f, name); });
    };

    refreshButton.onClick = [this] { startScan(); };

    for (auto* b : { &showButton, &renameButton, &deleteButton, &refreshButton })
        addAndMakeVisible (b);

    setSize (480, 540);
    startScan();
}

TagManager::~TagManager() = default;

void TagManager::paint (juce::Graphics& g)
{
    g.fillAll (ColoursPalette::background);
}

void TagManager::resized()
{
    auto r = getLocalBounds().reduced (14);
    titleLabel.setBounds (r.removeFromTop (24));
    statusLabel.setBounds (r.removeFromTop (22));
    r.removeFromTop (6);

    auto bottom = r.removeFromBottom (32);
    refreshButton.setBounds (bottom.removeFromLeft (80));
    bottom.removeFromLeft (8);
    deleteButton.setBounds (bottom.removeFromRight (deleteArmed ? 220 : 110));
    bottom.removeFromRight (8);
    showButton.setBounds (bottom.removeFromRight (110));
    r.removeFromBottom (8);

    auto renameRow = r.removeFromBottom (30);
    renameButton.setBounds (renameRow.removeFromRight (90));
    renameRow.removeFromRight (8);
    renameField.setBounds (renameRow);
    r.removeFromBottom (8);

    list.setBounds (r);
}

const TagManager::TagInfo* TagManager::getSelected() const
{
    const int row = list.getSelectedRow();
    return juce::isPositiveAndBelow (row, (int) tags.size()) ? &tags[(size_t) row] : nullptr;
}

void TagManager::updateButtons()
{
    const bool hasSelection = getSelected() != nullptr && ! isBusy;
    showButton.setEnabled (hasSelection);
    deleteButton.setEnabled (hasSelection);
    renameButton.setEnabled (hasSelection && renameField.getText().trim().isNotEmpty());
}

void TagManager::setBusy (bool busy, const juce::String& status)
{
    isBusy = busy;
    statusLabel.setText (status, juce::dontSendNotification);
    refreshButton.setEnabled (! busy);
    list.setEnabled (! busy);
    if (busy)
        for (auto* b : { &showButton, &renameButton, &deleteButton })
            b->setEnabled (false);
}

void TagManager::startScan()
{
    const int gen = ++generation;
    worker = {}; // stops and joins any previous job
    tags.clear();
    list.updateContent();
    setBusy (true, "Scanning...");

    juce::Component::SafePointer<TagManager> safe (this);

    worker = std::jthread ([safe, gen, root = root] (std::stop_token stop)
    {
        std::map<juce::String, TagInfo> byKey; // keyed by lower-case name
        int checked = 0;

        FileScanner::walkFiles (root, stop, [&] (const juce::File& f)
        {
            if (FileScanner::classify (f) != FileKind::Image)
                return true;

            for (auto& tag : Metadata::readTags (f))
            {
                auto& info = byKey[tag.toLowerCase()];
                if (info.name.isEmpty())
                    info.name = tag;
                info.files.add (f);
            }

            if (++checked % 200 == 0)
            {
                juce::MessageManager::callAsync ([safe, gen, checked]
                {
                    if (safe != nullptr && safe->generation == gen)
                        safe->statusLabel.setText ("Scanning... " + juce::String (checked) + " images checked",
                                                   juce::dontSendNotification);
                });
            }
            return true;
        });

        if (stop.stop_requested())
            return;

        std::vector<TagInfo> result;
        for (auto& [key, info] : byKey)
            result.push_back (std::move (info));

        std::sort (result.begin(), result.end(), [] (const TagInfo& a, const TagInfo& b)
        {
            if (a.files.size() != b.files.size())
                return a.files.size() > b.files.size();
            return a.name.compareNatural (b.name) < 0;
        });

        juce::MessageManager::callAsync ([safe, gen, checked, result = std::move (result)]() mutable
        {
            if (safe == nullptr || safe->generation != gen)
                return;

            safe->tags = std::move (result);
            safe->list.updateContent();
            safe->list.repaint();
            auto status = juce::String (safe->tags.size()) + " tags in " + juce::String (checked) + " images"
                        + (safe->tags.empty() ? " - add tags from the details panel" : "");
            if (safe->lastActionMessage.isNotEmpty())
                status = safe->lastActionMessage + ". " + status;
            safe->lastActionMessage.clear();
            safe->setBusy (false, status);
            safe->updateButtons();
        });
    });
}

void TagManager::runBulkEdit (const juce::String& verb, std::function<bool (const juce::File&)> edit)
{
    auto* t = getSelected();
    if (t == nullptr)
        return;

    const auto files = t->files;
    const auto tagName = t->name;
    const int gen = ++generation;
    worker = {};
    setBusy (true, "Updating " + juce::String (files.size()) + " files...");

    juce::Component::SafePointer<TagManager> safe (this);

    worker = std::jthread ([safe, gen, files, tagName, verb, edit = std::move (edit)] (std::stop_token)
    {
        // Deliberately not interruptible: finish the edit once started.
        int failed = 0;
        for (auto& f : files)
            if (! edit (f))
                ++failed;

        juce::MessageManager::callAsync ([safe, gen, failed, count = files.size(), tagName, verb]
        {
            if (safe == nullptr)
                return;

            if (safe->callbacks.tagsModified)
                safe->callbacks.tagsModified();

            if (safe->generation != gen)
                return;

            auto message = verb + " \"" + tagName + "\" in " + juce::String (count - failed) + " files";
            if (failed > 0)
                message << " (" << failed << " could not be written)";
            safe->lastActionMessage = message;
            safe->startScan();
        });
    });
}

void TagManager::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (! juce::isPositiveAndBelow (row, (int) tags.size()))
        return;

    const auto& t = tags[(size_t) row];
    auto r = juce::Rectangle<int> (0, 0, width, height).reduced (8, 0);

    if (selected)
        g.fillAll (ColoursPalette::highlight.withAlpha (0.3f));

    const auto count = juce::String (t.files.size()) + (t.files.size() == 1 ? " file" : " files");
    g.setFont (juce::FontOptions (13.0f));
    g.setColour (ColoursPalette::textSecondary);
    g.drawText (count, r.removeFromRight (80), juce::Justification::centredRight);

    g.setFont (juce::FontOptions (14.0f));
    g.setColour (ColoursPalette::textMain);
    g.drawText (t.name, r, juce::Justification::centredLeft, true);
}

void TagManager::selectedRowsChanged (int)
{
    deleteArmed = false;
    deleteButton.setButtonText ("Remove tag");
    styleButton (deleteButton);
    if (auto* t = getSelected())
        renameField.setText (t->name, juce::dontSendNotification);
    updateButtons();
    resized();
}

void TagManager::listBoxItemDoubleClicked (int, const juce::MouseEvent&)
{
    showButton.triggerClick();
}

void TagManager::closeWindow()
{
    if (auto* dw = findParentComponentOfClass<juce::DialogWindow>())
        dw->exitModalState (0);
}
