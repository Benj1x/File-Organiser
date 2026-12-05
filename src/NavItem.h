// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    NavItem
    -------
    A sidebar entry that navigates to a folder. The item matching the
    current directory is highlighted via setSelected().
*/

#pragma once

#include <JuceHeader.h>
#include "BorderlessLookAndFeel.h"

class NavItem : public juce::TextButton
{
public:
    NavItem (const juce::String& label, const juce::File& directory, std::function<void (const juce::File&)> onSelect);
    ~NavItem() override;

    const juce::File& getDirectory() const { return dir; }
    void setSelected (bool shouldBeSelected) { setToggleState (shouldBeSelected, juce::dontSendNotification); }

private:
    juce::File dir;
    BorderlessLookAndFeel lookAndFeel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NavItem)
};
