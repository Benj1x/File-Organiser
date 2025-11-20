/*
    Implementation of the NavItem component. The drawing logic lives here
    and uses ColoursPalette for its colours.
*/

#include "NavItem.h"

NavItem::NavItem (const juce::String& labelText, int count)
    : label (labelText), itemCount (count)
{
    setInterceptsMouseClicks (true, false);
}

void NavItem::setSelected (bool shouldBeSelected)
{
    isSelected = shouldBeSelected;
    repaint ();
}

bool NavItem::hitTest (int x, int y)
{
    return x >= 0 && x < getWidth() && y >= 0 && y < getHeight();
}

void NavItem::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    // Highlight background when selected
    if (isSelected)
    {
        g.setColour (ColoursPalette::highlight.withAlpha (0.2f));
        g.fillRoundedRectangle (bounds.toFloat(), 4.0f);
    }

    // Draw the label text
    g.setColour (ColoursPalette::textMain);
    g.setFont (14.0f);
    g.drawFittedText (label, bounds.reduced (8, 0), juce::Justification::centredLeft, 1);

    // Draw count badge if applicable
    if (itemCount >= 0)
    {
        auto text = juce::String (itemCount);
        int textWidth = g.getCurrentFont().getStringWidth (text) + 10;
        juce::Rectangle<int> bubbleRect (bounds.getRight() - textWidth - 6,
                                         bounds.getCentreY() - 9,
                                         textWidth,
                                         18);
        g.setColour (ColoursPalette::searchBoxOutline);
        g.fillRoundedRectangle (bubbleRect.toFloat(), 8.0f);
        g.setColour (ColoursPalette::highlight);
        g.setFont (12.0f);
        g.drawFittedText (text, bubbleRect, juce::Justification::centred, 1);
    }
}