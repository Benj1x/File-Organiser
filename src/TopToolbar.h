// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    TopToolbar
    ----------
    The bar above the file grid: an "up" button, breadcrumbs for the current
    path, the search field, a sort selector and a button that opens the tag
    manager. It only handles layout; behaviour is provided by the owner
    through the callbacks below.
*/

#pragma once

#include <JuceHeader.h>
#include "BorderlessLookAndFeel.h"

enum class SortMode
{
    Name = 1,
    DateModified,
    Size,
    Tags
};

class TopToolbar : public juce::Component
{
public:
    TopToolbar();
    ~TopToolbar() override;

    /** Rebuilds the breadcrumbs for `dir` (call on every navigation). */
    void setCurrentDirectory (const juce::File& dir);

    /** Shows a "results" crumb instead of the path, e.g. while searching subfolders. */
    void setSearchScopeText (const juce::String& text);

    void resized() override;

    juce::TextEditor searchField;

    std::function<void (const juce::File&)> onNavigate;
    std::function<void (SortMode)> onSortChanged;
    std::function<void()> onManageTags;

private:
    void layoutCrumbs (juce::Rectangle<int> area);
    int naturalCrumbsWidth() const;

    BorderlessLookAndFeel borderlessLAF;
    juce::File currentDir;
    juce::TextButton upButton { juce::String::fromUTF8 ("\xe2\x86\x91") };
    juce::TextButton ellipsisButton { juce::String::fromUTF8 ("\xe2\x80\xa6") };
    juce::OwnedArray<juce::TextButton> crumbs;
    juce::Label scopeLabel;
    juce::ComboBox sortBox;
    juce::TextButton tagsButton { "Tags" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopToolbar)
};
