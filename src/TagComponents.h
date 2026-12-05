// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    TagComponents
    -------------
    Small widgets used to show and edit tags in the details panel:

      TagChip           a rounded chip; clicking the chip removes the tag
      TagInputComponent an inline text field that commits on Return
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "ColoursPalette.h"

class TagChip : public juce::Button
{
public:
    enum class Style { Tag, Add };

    TagChip (const juce::String& tagText, Style s = Style::Tag)
        : juce::Button (tagText), text (tagText), style (s)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setTooltip (style == Style::Add ? juce::String ("Add a tag") : "Click to remove \"" + text + "\"");
    }

    const juce::String& getTagText() const { return text; }

    static juce::Font getChipFont() { return juce::Font (juce::FontOptions (13.0f)); }

    int getPreferredWidth() const
    {
        const auto label = getLabel();
        return juce::jmin (220, juce::roundToInt (juce::GlyphArrangement::getStringWidth (getChipFont(), label)) + 20);
    }

    void paintButton (juce::Graphics& g, bool isMouseOver, bool isDown) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced (0.5f);

        if (style == Style::Add)
        {
            g.setColour (isMouseOver ? ColoursPalette::tagAddColour.withAlpha (0.5f) : ColoursPalette::tagAddColour);
            g.drawRoundedRectangle (bounds, 6.0f, 1.0f);
        }
        else
        {
            auto fill = ColoursPalette::tagColour;
            if (isDown)           fill = fill.darker (0.2f);
            else if (isMouseOver) fill = fill.brighter (0.15f);
            g.setColour (fill);
            g.fillRoundedRectangle (bounds, 6.0f);
        }

        g.setColour (ColoursPalette::tagText);
        g.setFont (getChipFont());
        g.drawFittedText (getLabel(), getLocalBounds().reduced (8, 0), juce::Justification::centred, 1, 1.0f);
    }

private:
    juce::String getLabel() const
    {
        // Show a remove cross on tags so it's clear what a click does.
        return style == Style::Add ? text : text + juce::String::fromUTF8 ("  \xc3\x97");
    }

    juce::String text;
    Style style;
};

// An inline editor with a rounded border; calls onCommit(text) on Return and onCommit({}) on Escape / focus loss.
class TagInputComponent : public juce::Component
{
public:
    explicit TagInputComponent (std::function<void (const juce::String&)> commitCallback)
        : onCommit (std::move (commitCallback))
    {
        addAndMakeVisible (editor);
        editor.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
        editor.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        editor.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        editor.setColour (juce::TextEditor::textColourId, ColoursPalette::tagText);
        editor.setFont (TagChip::getChipFont());
        editor.setTextToShowWhenEmpty ("new tag", ColoursPalette::hintText);
        editor.setMultiLine (false);
        editor.setIndents (4, 4);

        editor.onReturnKey = [this] { commit (editor.getText().trim()); };
        editor.onEscapeKey = [this] { commit ({}); };
        editor.onFocusLost = [this] { commit (editor.getText().trim()); };
    }

    void focus() { editor.grabKeyboardFocus(); }

    int getPreferredWidth() const { return 140; }

    void paint (juce::Graphics& g) override
    {
        g.setColour (ColoursPalette::highlight.withAlpha (0.8f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 6.0f, 1.0f);
    }

    void resized() override { editor.setBounds (getLocalBounds().reduced (4, 1)); }

private:
    void commit (const juce::String& text)
    {
        if (committed)
            return;
        committed = true;

        // The callback usually deletes this component, so call it asynchronously
        // and only while we're still alive.
        juce::Component::SafePointer<TagInputComponent> safe (this);
        auto callback = onCommit;
        juce::MessageManager::callAsync ([safe, callback, text]
        {
            if (safe != nullptr && callback)
                callback (text);
        });
    }

    juce::TextEditor editor;
    std::function<void (const juce::String&)> onCommit;
    bool committed = false;
};
