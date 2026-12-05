// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "TopToolbar.h"
#include "ColoursPalette.h"

namespace
{
    const juce::String crumbSeparator = juce::String::fromUTF8 (" \xe2\x80\xba"); // " ›"

    int textWidth (const juce::String& text)
    {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (BorderlessLookAndFeel::getButtonFont(), text, 0.0f, 0.0f);
        return juce::roundToInt (glyphs.getBoundingBox (0, -1, true).getWidth()) + 12;
    }

    juce::String displayNameFor (const juce::File& f)
    {
        if (f.getParentDirectory() == f) // file system root: "/" or "C:\"
        {
            auto root = f.getFullPathName().trimCharactersAtEnd ("\\/");
            return root.isEmpty() ? juce::String ("/") : root;
        }
        return f.getFileName();
    }

    void styleToolbarButton (juce::TextButton& b)
    {
        b.setColour (juce::TextButton::buttonColourId, ColoursPalette::searchBoxBackground);
        b.setColour (juce::TextButton::textColourOffId, ColoursPalette::textMain);
        b.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
}

TopToolbar::TopToolbar()
{
    searchField.setColour (juce::TextEditor::backgroundColourId, ColoursPalette::searchBoxBackground);
    searchField.setColour (juce::TextEditor::outlineColourId, ColoursPalette::searchBoxOutline);
    searchField.setColour (juce::TextEditor::focusedOutlineColourId, ColoursPalette::highlight);
    searchField.setColour (juce::TextEditor::textColourId, ColoursPalette::textMain);
    searchField.setJustification (juce::Justification::centredLeft);
    searchField.setFont (juce::FontOptions (14.0f));
    searchField.setTextToShowWhenEmpty ("Search...  (tag:name  type:image  size:>1mb  after:2024)", ColoursPalette::hintText);
    searchField.setTooltip ("Filename search tolerates small typos.\n"
                            "tag:x / tags:a,b - files with these tags (searches subfolders)\n"
                            "type:image|video|folder|other   ext:jpg,png\n"
                            "size:>10mb   size:<500kb\n"
                            "after:2024-01-01   before:2024-06   modified:2023\n"
                            "\"exact phrase\"");
    addAndMakeVisible (searchField);

    sortBox.addItem ("Name", (int) SortMode::Name);
    sortBox.addItem ("Date modified", (int) SortMode::DateModified);
    sortBox.addItem ("Size", (int) SortMode::Size);
    sortBox.addItem ("Tags", (int) SortMode::Tags);
    sortBox.setSelectedId ((int) SortMode::Name, juce::dontSendNotification);
    sortBox.setTooltip ("Sort by");
    sortBox.setColour (juce::ComboBox::backgroundColourId, ColoursPalette::searchBoxBackground);
    sortBox.setColour (juce::ComboBox::outlineColourId, ColoursPalette::searchBoxOutline);
    sortBox.setColour (juce::ComboBox::textColourId, ColoursPalette::textMain);
    sortBox.setColour (juce::ComboBox::arrowColourId, ColoursPalette::highlight);
    sortBox.onChange = [this]
    {
        if (onSortChanged)
            onSortChanged ((SortMode) sortBox.getSelectedId());
    };
    addAndMakeVisible (sortBox);

    styleToolbarButton (tagsButton);
    tagsButton.setTooltip ("Manage the tags used in this folder and its subfolders");
    tagsButton.onClick = [this] { if (onManageTags) onManageTags(); };
    addAndMakeVisible (tagsButton);

    styleToolbarButton (upButton);
    upButton.setTooltip ("Go to the parent folder (Backspace)");
    upButton.onClick = [this]
    {
        if (onNavigate && currentDir.getParentDirectory() != currentDir)
            onNavigate (currentDir.getParentDirectory());
    };
    addAndMakeVisible (upButton);

    ellipsisButton.setLookAndFeel (&borderlessLAF);
    ellipsisButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    addChildComponent (ellipsisButton);

    scopeLabel.setColour (juce::Label::textColourId, ColoursPalette::textMain);
    scopeLabel.setFont (BorderlessLookAndFeel::getButtonFont());
    scopeLabel.setMinimumHorizontalScale (1.0f);
    addChildComponent (scopeLabel);
}

TopToolbar::~TopToolbar()
{
    for (auto* c : crumbs)
        c->setLookAndFeel (nullptr);
    ellipsisButton.setLookAndFeel (nullptr);
}

void TopToolbar::setCurrentDirectory (const juce::File& dir)
{
    currentDir = dir;
    upButton.setEnabled (dir.getParentDirectory() != dir);
    scopeLabel.setVisible (false);

    for (auto* c : crumbs)
        c->setLookAndFeel (nullptr);
    crumbs.clear();

    juce::Array<juce::File> chain;
    for (auto f = dir;; f = f.getParentDirectory())
    {
        chain.insert (0, f);
        if (f.getParentDirectory() == f)
            break;
    }

    for (int i = 0; i < chain.size(); ++i)
    {
        const auto target = chain[i];
        const bool isLast = i == chain.size() - 1;

        auto* btn = crumbs.add (new juce::TextButton (displayNameFor (target) + (isLast ? juce::String() : crumbSeparator)));
        btn->setLookAndFeel (&borderlessLAF);
        btn->setMouseCursor (juce::MouseCursor::PointingHandCursor);
        btn->setTooltip (target.getFullPathName());
        btn->setToggleState (isLast, juce::dontSendNotification); // last crumb is drawn highlighted
        btn->onClick = [this, target]
        {
            if (onNavigate)
                onNavigate (target);
        };
        addAndMakeVisible (btn);
    }

    resized();
    repaint();
}

void TopToolbar::setSearchScopeText (const juce::String& text)
{
    scopeLabel.setText (text, juce::dontSendNotification);
    scopeLabel.setVisible (text.isNotEmpty());
    for (auto* c : crumbs)
        c->setVisible (text.isEmpty());
    resized();
}

int TopToolbar::naturalCrumbsWidth() const
{
    int total = 0;
    for (auto* c : crumbs)
        total += textWidth (c->getButtonText());
    return total;
}

void TopToolbar::layoutCrumbs (juce::Rectangle<int> area)
{
    ellipsisButton.setVisible (false);

    if (scopeLabel.isVisible())
    {
        scopeLabel.setBounds (area);
        return;
    }

    // Fit as many crumbs as possible, always keeping the deepest ones visible.
    const int ellipsisW = textWidth (ellipsisButton.getButtonText());
    int firstVisible = crumbs.size();
    int used = 0;

    for (int i = crumbs.size() - 1; i >= 0; --i)
    {
        const int w = textWidth (crumbs[i]->getButtonText());
        const int reserve = i > 0 ? ellipsisW : 0;
        if (firstVisible < crumbs.size() && used + w + reserve > area.getWidth())
            break;
        used += w;
        firstVisible = i;
    }

    int x = area.getX();
    if (firstVisible > 0)
    {
        const auto hiddenTarget = crumbs[firstVisible - 1]->getTooltip();
        ellipsisButton.setTooltip (hiddenTarget);
        ellipsisButton.onClick = [this, hiddenTarget] { if (onNavigate) onNavigate (juce::File (hiddenTarget)); };
        ellipsisButton.setBounds (x, area.getY(), ellipsisW, area.getHeight());
        ellipsisButton.setVisible (true);
        x += ellipsisW;
    }

    for (int i = 0; i < crumbs.size(); ++i)
    {
        auto* btn = crumbs[i];
        btn->setVisible (i >= firstVisible);
        if (i < firstVisible)
            continue;

        const int w = juce::jmin (textWidth (btn->getButtonText()), area.getRight() - x);
        btn->setBounds (x, area.getY(), w, area.getHeight());
        x += w;
    }
}

void TopToolbar::resized()
{
    auto r = getLocalBounds().reduced (10, 10);

    upButton.setBounds (r.removeFromLeft (r.getHeight()).reduced (2));
    r.removeFromLeft (6);

    // Right-hand controls shrink a little on narrow windows.
    const bool narrow = r.getWidth() < 640;
    tagsButton.setBounds (r.removeFromRight (narrow ? 52 : 64).reduced (2));
    r.removeFromRight (4);
    sortBox.setBounds (r.removeFromRight (narrow ? 110 : 140).reduced (2));
    r.removeFromRight (6);

    // Breadcrumbs take what they need, up to half of the remaining space;
    // the search field gets the rest (but never less than 160px).
    const int maxCrumbs = juce::jmax (80, juce::jmin ((int) (r.getWidth() * 0.5f), r.getWidth() - 160));
    const int crumbW = scopeLabel.isVisible() ? maxCrumbs : juce::jmin (naturalCrumbsWidth(), maxCrumbs);
    layoutCrumbs (r.removeFromLeft (crumbW));
    r.removeFromLeft (10);

    searchField.setBounds (r.reduced (0, 2));
}
