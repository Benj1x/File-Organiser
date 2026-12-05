// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    Sidebar
    -------
    The navigation column on the left: Quick Access folders, the mounted
    drives and the Library folders. Scrolls when it doesn't fit, highlights
    the entry closest to the current folder and refreshes the drive list
    when something is mounted or unmounted.
*/

#pragma once

#include <JuceHeader.h>
#include "NavItem.h"

class Sidebar : public juce::Component,
                private juce::Timer
{
public:
    explicit Sidebar (std::function<void (const juce::File&)> onNavigate);
    ~Sidebar() override;

    void setCurrentDirectory (const juce::File& dir);

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    class Content;

    void rebuildDrives();
    void updateSelection();
    void timerCallback() override; // polls for mount changes

    std::function<void (const juce::File&)> navigate;
    juce::File currentDir;
    juce::String lastMountSignature;

    juce::Viewport viewport;
    std::unique_ptr<Content> content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Sidebar)
};
