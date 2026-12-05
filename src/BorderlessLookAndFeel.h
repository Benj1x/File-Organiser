// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    BorderlessLookAndFeel
    ---------------------
    Flat, left-aligned text buttons used for breadcrumbs and sidebar items.
    The background is transparent unless hovered/pressed; a button whose
    toggle state is on is drawn as "current" (brighter text, accent tint).
*/

#pragma once

#include <JuceHeader.h>
#include "ColoursPalette.h"

class BorderlessLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static juce::Font getButtonFont() { return juce::Font (juce::FontOptions (14.0f)); }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return getButtonFont(); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                               bool isHighlighted, bool isDown) override
    {
        auto bounds = button.getLocalBounds().toFloat();
        auto colour = juce::Colours::transparentBlack;

        if (button.getToggleState() && button.getProperties()["fillWhenOn"])
            colour = ColoursPalette::highlight.withAlpha (0.22f);
        if (isDown)
            colour = ColoursPalette::highlight.withAlpha (0.30f);
        else if (isHighlighted)
            colour = colour.isTransparent() ? juce::Colours::white.withAlpha (0.06f) : colour.brighter (0.1f);

        g.setColour (colour);
        g.fillRoundedRectangle (bounds, 6.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool) override
    {
        g.setFont (getButtonFont());
        g.setColour (button.getToggleState() ? ColoursPalette::textMain : ColoursPalette::textSecondary.brighter (0.25f));
        g.drawText (button.getButtonText(), button.getLocalBounds().reduced (4, 0),
                    juce::Justification::centredLeft, true);
    }
};
