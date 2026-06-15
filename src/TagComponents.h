/*
    DetailsPanelComponent.h

    This component implements a file details panel similar to the one shown in the
    It cotains image preview, file name, action buttons, tags
    and metadata sections.
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "ColoursPalette.h"
#include "mainExif.h"

class TagComponent : public juce::TextButton
{
public:
    TagComponent(const juce::String &tagText, bool addButton = false)
        : text(tagText), isAddButton(addButton) {}

    void paint(juce::Graphics &g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        // Draw rounded background
        if (isAddButton)
        {
            g.setColour(ColoursPalette::tagAddColour); // semi‑transparent border for add
            g.drawRoundedRectangle(bounds.reduced(0.5f), 6.0f, 1.0f);
        }
        else
        {
            g.setColour(ColoursPalette::tagColour);
            g.fillRoundedRectangle(bounds, 6.0f);
        }
        setTitle(text);

        // Draw text
        g.setColour(isAddButton ? juce::Colour(0xFFD2C7E6) : juce::Colour(0xFFD2C7E6));
        g.setFont(13.0f);
        g.drawFittedText(text, getLocalBounds().reduced(4), juce::Justification::centred, 1);
    }

    void resized() override {}

private:
    juce::String text;

    bool isAddButton;
};

// TagInputComponent: draws a rounded border and allows typing a tag.
// It calls commitCallback(text) when Return is pressed.
class TagInputComponent : public juce::Component,
                          private juce::TextEditor::Listener
{
public:
    TagInputComponent (std::function<void (const juce::String&)> commitCallback)
        : onCommit (std::move (commitCallback))
    {
        addAndMakeVisible (editor);
        editor.setColour (juce::TextEditor::backgroundColourId, juce::Colour(0u));
        editor.setColour (juce::TextEditor::outlineColourId, juce::Colour(0u));
        editor.setColour (juce::TextEditor::textColourId, juce::Colour (0xFFD2C7E6));
        editor.setMultiLine (false);
        editor.setReturnKeyStartsNewLine (false);
        // Don’t let JUCE consume return; we want the return key to trigger the callback
        editor.setEscapeAndReturnKeysConsumed (false);
        editor.addListener (this);
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (ColoursPalette::tagAddColour);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);
    }

    void resized() override
    {
        editor.setBounds (getLocalBounds().reduced (4, 2));
    }

    int getPreferredWidth() const
    {
        static const int minimumWidth = 60;
        auto font   = editor.getFont();
        auto textW  = font.getStringWidth (editor.getText());
        return juce::jmax (minimumWidth, textW + 8);
    }

private:
    // TextEditor::Listener callback for Enter/Esc
    void textEditorReturnKeyPressed (juce::TextEditor&) override
    {
        const auto text = editor.getText().trim();
        editor.clear();
        auto commitFn = onCommit;
        if (commitFn)
            commitFn (text);
    }

    void textEditorEscapeKeyPressed (juce::TextEditor&) override
    {
        if (onCommit) onCommit ({});
        editor.clear();
    }

    juce::TextEditor editor;
    std::function<void (const juce::String&)> onCommit;
};
