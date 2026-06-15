#pragma once
#include "JuceHeader.h"
#include "ColoursPalette.h"
class TagsLookAndFeel : public juce::LookAndFeel_V4
{
public:

    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override{
        return juce::Font (1.0f);
    }
    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat();

        auto baseColour = ColoursPalette::sidebarBackground;
        //juce::TextButton::buttonColourId, ColoursPalette::transparent);
        if (shouldDrawButtonAsDown)
            baseColour = baseColour.darker (0.2f);
        else if (shouldDrawButtonAsHighlighted)
            baseColour = baseColour.brighter (0.1f);

        g.setColour (baseColour);
        g.fillRoundedRectangle (bounds, 6.0f);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override
    {
    auto bounds = button.getLocalBounds();
    auto font   = getTextButtonFont (button, bounds.getHeight());
    g.setFont (font);
    auto textColour = button.getToggleState()
    ? ColoursPalette::textMain                         // ON
    : ColoursPalette::textMain;//.withAlpha (0.6f);
    
    g.setColour(textColour);
    // Example: text slightly left with some padding
    auto textBounds = bounds.reduced (0, 0);
    g.drawFittedText (button.getButtonText(), textBounds,
                      juce::Justification::centredLeft, 1);
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        // Draw rounded background
        if (isAddButton)
        {
            g.setColour(juce::Colour(0x40D2C7E6)); // semi‑transparent border for add
            g.drawRoundedRectangle(bounds.reduced(0.5f), 6.0f, 1.0f);
        }
        else
        {
            g.setColour(juce::Colour(0xFF2A1E4A)); // chip background
            g.fillRoundedRectangle(bounds, 6.0f);
        }
        // Draw text
        g.setColour(isAddButton ? juce::Colour(0xFFD2C7E6) : juce::Colour(0xFFD2C7E6));
        g.setFont(13.0f);
        g.drawFittedText(text, getLocalBounds().reduced(4), juce::Justification::centred, 1);

    }
    
    void resized() override {}
};
