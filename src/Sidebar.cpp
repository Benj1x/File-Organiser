// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Sidebar.h"
#include "ColoursPalette.h"
#include "Drives.h"

class Sidebar::Content : public juce::Component
{
public:
    struct Section
    {
        juce::String title;
        juce::OwnedArray<NavItem> items;
        juce::Rectangle<int> titleBounds;
    };

    Section& addSection (const juce::String& title)
    {
        auto* s = sections.add (new Section());
        s->title = title;
        return *s;
    }

    NavItem* addItem (Section& section, const juce::String& label, const juce::File& dir,
                      const std::function<void (const juce::File&)>& onSelect)
    {
        auto* item = section.items.add (new NavItem (label, dir, onSelect));
        addAndMakeVisible (item);
        return item;
    }

    /** Lays out the sections for `width`, returns the height they need. */
    int layout (int width)
    {
        int y = 18;
        for (auto* section : sections)
        {
            if (section->items.isEmpty())
                continue;

            section->titleBounds = { 0, y, width, 20 };
            y += 22;
            for (auto* item : section->items)
            {
                item->setBounds (8, y, width - 16, 28);
                y += 30;
            }
            y += 12;
        }
        return y;
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (ColoursPalette::textSecondary);
        g.setFont (juce::FontOptions (12.0f));
        for (auto* section : sections)
            if (! section->items.isEmpty())
                g.drawFittedText (section->title.toUpperCase(), section->titleBounds.reduced (14, 0),
                                  juce::Justification::centredLeft, 1);
    }

    juce::OwnedArray<Section> sections;
    Section* drives = nullptr;
};

//==============================================================================
Sidebar::Sidebar (std::function<void (const juce::File&)> onNavigate)
    : navigate (std::move (onNavigate)), content (std::make_unique<Content>())
{
    viewport.setViewedComponent (content.get(), false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (6);
    addAndMakeVisible (viewport);

    using F = juce::File;
    const auto home = F::getSpecialLocation (F::userHomeDirectory);
    const auto documents = F::getSpecialLocation (F::userDocumentsDirectory);
    const auto pictures = F::getSpecialLocation (F::userPicturesDirectory);
    const auto movies = F::getSpecialLocation (F::userMoviesDirectory);
    const auto music = F::getSpecialLocation (F::userMusicDirectory);

    auto addIfExists = [this] (Content::Section& section, const juce::String& label, const F& dir)
    {
        if (dir.isDirectory())
            content->addItem (section, label, dir, navigate);
    };

    auto& quick = content->addSection ("Quick Access");
    addIfExists (quick, "Home", home);
    addIfExists (quick, "Desktop", F::getSpecialLocation (F::userDesktopDirectory));
    addIfExists (quick, documents.getFileName(), documents);
    addIfExists (quick, "Downloads", home.getChildFile ("Downloads"));

    content->drives = &content->addSection ("Drives");
    rebuildDrives();

    auto& library = content->addSection ("Library");
    addIfExists (library, pictures.getFileName(), pictures);
    addIfExists (library, movies.getFileName(), movies);
    addIfExists (library, music.getFileName(), music);

    startTimer (3000);
}

Sidebar::~Sidebar()
{
    stopTimer();
}

void Sidebar::rebuildDrives()
{
    lastMountSignature = Drives::mountSignature();

    auto& section = *content->drives;
    section.items.clear();

    for (auto& drive : Drives::find())
    {
        auto* item = content->addItem (section, drive.label, drive.root, navigate);
        item->setTooltip (drive.description);
    }

    updateSelection();
    resized();
}

void Sidebar::timerCallback()
{
    if (Drives::mountSignature() != lastMountSignature)
        rebuildDrives();
}

void Sidebar::setCurrentDirectory (const juce::File& dir)
{
    currentDir = dir;
    updateSelection();
}

void Sidebar::updateSelection()
{
    // Highlight the entry whose folder is the closest parent of (or equal to) the current folder.
    NavItem* best = nullptr;
    int bestLength = -1;

    for (auto* section : content->sections)
    {
        for (auto* item : section->items)
        {
            const auto& d = item->getDirectory();
            if ((currentDir == d || currentDir.isAChildOf (d)) && d.getFullPathName().length() > bestLength)
            {
                best = item;
                bestLength = d.getFullPathName().length();
            }
        }
    }

    for (auto* section : content->sections)
        for (auto* item : section->items)
            item->setSelected (item == best);
}

void Sidebar::paint (juce::Graphics& g)
{
    g.fillAll (ColoursPalette::sidebarBackground);
}

void Sidebar::resized()
{
    viewport.setBounds (getLocalBounds());
    int width = getWidth();
    int height = content->layout (width);

    if (height > getHeight()) // leave room for the scrollbar
    {
        width -= viewport.getScrollBarThickness();
        height = content->layout (width);
    }

    content->setSize (width, height);
}
