/*
    Implementation of the NavItem component. The drawing logic lives here
    and uses ColoursPalette for its colours.
*/

#include "NavItem.h"

NavItem::NavItem (const juce::String& labelText, std::function<void()> onClickAction)
     : label (labelText), callback (std::move (onClickAction))
{
    temp.setLookAndFeel(&borderlessLAF);
    temp.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    
    temp.setButtonText(labelText);
    //temp.setColour(juce::TextButton::buttonColourId, ColoursPalette::transparent);
    temp.onClick = [this] { if (callback) callback(); };

    addAndMakeVisible(temp);

    setInterceptsMouseClicks (false, false);
}


void NavItem::setSelected (bool shouldBeSelected)
{
    //isSelected = shouldBeSelected;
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
    //g.drawFittedText (label, bounds.reduced (8, 0), juce::Justification::centredLeft, 1);
    temp.setBounds(bounds.reduced(8,0));

}