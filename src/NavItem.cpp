// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "NavItem.h"

NavItem::NavItem (const juce::String& label, const juce::File& directory, std::function<void (const juce::File&)> onSelect)
    : juce::TextButton (label), dir (directory)
{
    setLookAndFeel (&lookAndFeel);
    getProperties().set ("fillWhenOn", true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setTooltip (directory.getFullPathName());
    onClick = [this, onSelect = std::move (onSelect)]
    {
        if (onSelect)
            onSelect (dir);
    };
}

NavItem::~NavItem()
{
    setLookAndFeel (nullptr);
}
