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

    //==============================================================================
    // Window title bar (the app draws its own instead of the OS one, see Main.cpp)

    void drawDocumentWindowTitleBar (juce::DocumentWindow& window, juce::Graphics& g,
                                     int w, int h, int titleSpaceX, int titleSpaceW,
                                     const juce::Image* icon, bool) override
    {
        using namespace ColoursPalette;
        const auto alpha = window.isActiveWindow() ? 1.0f : 0.6f;

        g.fillAll (titleBar);

        auto area = juce::Rectangle<int> (titleSpaceX, 0, titleSpaceW, h).withTrimmedLeft (10);

        if (icon != nullptr)
        {
            g.setOpacity (alpha);
            g.drawImageWithin (*icon, area.getX(), (h - 18) / 2, 18, 18, juce::RectanglePlacement::centred);
            area.removeFromLeft (28);
        }

        g.setColour (juce::Colours::white.withAlpha (alpha));
        g.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
        g.drawText (window.getName(), area, juce::Justification::centredLeft, true);
    }

    juce::Button* createDocumentWindowButton (int buttonType) override
    {
        return new TitleBarButton (buttonType);
    }

    void positionDocumentWindowButtons (juce::DocumentWindow&, int x, int y, int w, int h,
                                        juce::Button* minimise, juce::Button* maximise,
                                        juce::Button* close, bool) override
    {
        const int buttonW = 46;
        auto right = x + w;

        for (auto* b : { close, maximise, minimise })
            if (b != nullptr)
            {
                right -= buttonW;
                b->setBounds (right, y, buttonW, h);
            }
    }

    void drawResizableWindowBorder (juce::Graphics& g, int w, int h,
                                    const juce::BorderSize<int>&, juce::ResizableWindow&) override
    {
        g.setColour (ColoursPalette::searchBoxOutline);
        g.drawRect (0, 0, w, h, 1);
    }

    juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (14.0f)); }

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
        g.setColour (ColoursPalette::searchBoxOutline);
        g.drawRect (0, 0, width, height, 1);
    }

private:
    // Flat minimise / maximise / close button with a thin line glyph.
    class TitleBarButton : public juce::Button
    {
    public:
        explicit TitleBarButton (int buttonType)
            : juce::Button ({}), type (buttonType)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }

        void paintButton (juce::Graphics& g, bool isHighlighted, bool isDown) override
        {
            using namespace ColoursPalette;
            const bool isClose = type == juce::DocumentWindow::closeButton;

            if (isHighlighted || isDown)
                g.fillAll (isClose ? danger.withAlpha (isDown ? 0.75f : 0.95f)
                                   : juce::Colours::white.withAlpha (isDown ? 0.25f : 0.15f));

            g.setColour (juce::Colours::white);

            const auto c = getLocalBounds().toFloat().getCentre();
            const float r = 5.0f;
            juce::Path p;

            if (isClose)
            {
                p.startNewSubPath (c.x - r, c.y - r); p.lineTo (c.x + r, c.y + r);
                p.startNewSubPath (c.x + r, c.y - r); p.lineTo (c.x - r, c.y + r);
            }
            else if (type == juce::DocumentWindow::maximiseButton)
            {
                if (getToggleState()) // maximised: two overlapping squares = "restore"
                {
                    p.addRectangle (c.x - r, c.y - r + 2.0f, 2.0f * r - 2.0f, 2.0f * r - 2.0f);
                    p.startNewSubPath (c.x - r + 2.0f, c.y - r + 2.0f); p.lineTo (c.x - r + 2.0f, c.y - r);
                    p.lineTo (c.x + r, c.y - r); p.lineTo (c.x + r, c.y + r - 2.0f); p.lineTo (c.x + r - 2.0f, c.y + r - 2.0f);
                }
                else
                {
                    p.addRectangle (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
                }
            }
            else
            {
                p.startNewSubPath (c.x - r, c.y); p.lineTo (c.x + r, c.y);
            }

            g.strokePath (p, juce::PathStrokeType (1.2f));
        }

    private:
        int type;
    };
};
