// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    AppLookAndFeel
    --------------
    App-wide default LookAndFeel. Widgets that aren't styled individually
    (popup menus such as the sort dropdown, tooltips, scrollbars, text
    selection, dialogs, list boxes) take their colours from here, so the
    whole app follows ColoursPalette.
*/

#pragma once

#include <JuceHeader.h>
#include "ColoursPalette.h"

class AppLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AppLookAndFeel()
    {
        using namespace ColoursPalette;

        setColour (juce::ResizableWindow::backgroundColourId, background);
        setColour (juce::DocumentWindow::backgroundColourId, background);

        // Popup menus (ComboBox dropdowns, context menus)
        setColour (juce::PopupMenu::backgroundColourId, searchBoxBackground);
        setColour (juce::PopupMenu::textColourId, textMain);
        setColour (juce::PopupMenu::headerTextColourId, textSecondary);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, highlight.withAlpha (0.55f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

        // ComboBox defaults (the toolbar sets most of these too)
        setColour (juce::ComboBox::backgroundColourId, searchBoxBackground);
        setColour (juce::ComboBox::outlineColourId, searchBoxOutline);
        setColour (juce::ComboBox::textColourId, textMain);
        setColour (juce::ComboBox::arrowColourId, highlight);
        setColour (juce::ComboBox::focusedOutlineColourId, highlight);

        // Text editing
        setColour (juce::TextEditor::highlightColourId, highlight.withAlpha (0.45f));
        setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
        setColour (juce::CaretComponent::caretColourId, textMain);

        // Buttons without explicit colours (e.g. in dialogs)
        setColour (juce::TextButton::buttonColourId, searchBoxBackground);
        setColour (juce::TextButton::buttonOnColourId, highlight);
        setColour (juce::TextButton::textColourOffId, textMain);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);

        // Scrollbars, lists, tooltips, labels
        setColour (juce::ScrollBar::thumbColourId, searchBoxOutline.brighter (0.3f));
        setColour (juce::ScrollBar::trackColourId, juce::Colours::transparentBlack);
        setColour (juce::ListBox::backgroundColourId, sidebarBackground);
        setColour (juce::ListBox::textColourId, textMain);
        setColour (juce::TooltipWindow::backgroundColourId, cardBackground);
        setColour (juce::TooltipWindow::textColourId, textMain);
        setColour (juce::TooltipWindow::outlineColourId, searchBoxOutline);
        setColour (juce::Label::textColourId, textMain);

        // Alert windows
        setColour (juce::AlertWindow::backgroundColourId, background);
        setColour (juce::AlertWindow::textColourId, textMain);
        setColour (juce::AlertWindow::outlineColourId, searchBoxOutline);
    }

    juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (14.0f)); }

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
        g.setColour (ColoursPalette::searchBoxOutline);
        g.drawRect (0, 0, width, height, 1);
    }
};
