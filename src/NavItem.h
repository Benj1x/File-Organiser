/*
    NavItem
    -------
    A component representing a navigation entry on the left sidebar of the
    file organiser. It shows a label and optionally a badge indicating a
    count (for example, the number of favourites). When selected, the item
    highlights itself. The component is kept minimal; interactive behaviour
    (such as changing selection on click) can be implemented by the owner.
*/

#pragma once

#include <JuceHeader.h>
#include "ColoursPalette.h"
#include "BorderlessLookAndFeel.cpp"

class NavItem : public juce::Component
{
public:
    // Constructs a NavItem with the given text label and optional count. A
    // negative count disables the badge.
    NavItem (const juce::String& labelText, std::function<void()> onClickAction);
    
    ~NavItem() override
    {
            temp.setLookAndFeel(nullptr);
    }
    
    // Marks this item as selected or unselected. Causes a repaint.
    void setSelected (bool shouldBeSelected);

    // Overrides hitTest so the whole row responds to mouse clicks. JUCE
    // components do not register hits on their children by default.
    bool hitTest (int x, int y) override;

    // Paints the item. Draws background highlight when selected, the label
    // text and an optional count badge on the right.
    void paint (juce::Graphics& g) override;

    // Public members used for convenience when adding NavItem objects to
    // arrays; storing these in the header simplifies creation.
    juce::String label;
    bool isSelected { false };
    File dir;
    std::function<void()> callback;
private:
    juce::TextButton temp;
    BorderlessLookAndFeel borderlessLAF;
};