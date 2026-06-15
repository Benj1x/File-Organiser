#pragma once
#include "JuceHeader.h"
#include "ColoursPalette.h"
class BorderlessLookAndFeel : public juce::LookAndFeel_V4
{
public:

    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override{
        return juce::Font (14.0f);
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
};
