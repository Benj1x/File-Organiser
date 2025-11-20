#include "TopToolbar.h"

TopToolbar::TopToolbar()
{
    breadcrumbLabel.setColour (juce::Label::textColourId, ColoursPalette::textMain);
    breadcrumbLabel.setText ("Home > Photos", juce::dontSendNotification);
    addAndMakeVisible (breadcrumbLabel);

    searchField.setColour (juce::TextEditor::backgroundColourId, ColoursPalette::searchBoxBackground);
    searchField.setColour (juce::TextEditor::outlineColourId, ColoursPalette::searchBoxOutline);
    searchField.setColour (juce::TextEditor::textColourId, ColoursPalette::textMain);
    searchField.setJustification (juce::Justification::centredLeft);
    searchField.setFont (14.0f);
    searchField.setText ("Search everywhere...");
    addAndMakeVisible (searchField);

    sortBox.addItem ("Name", 1);
    sortBox.addItem ("Date modified", 2);
    sortBox.addItem ("Size", 3);
    sortBox.addItem ("Tags", 4);
    sortBox.setSelectedId (1);
    sortBox.setColour (juce::ComboBox::backgroundColourId, ColoursPalette::searchBoxBackground);
    sortBox.setColour (juce::ComboBox::outlineColourId, ColoursPalette::searchBoxOutline);
    sortBox.setColour (juce::ComboBox::textColourId, ColoursPalette::textMain);
    sortBox.setColour (juce::ComboBox::arrowColourId, ColoursPalette::highlight);
    addAndMakeVisible (sortBox);

    gridButton.setColour (juce::TextButton::buttonColourId, ColoursPalette::searchBoxBackground);
    gridButton.setColour (juce::TextButton::textColourOffId, ColoursPalette::textMain);
    gridButton.setButtonText ("\u25A9");
    addAndMakeVisible (gridButton);

    listButton.setColour (juce::TextButton::buttonColourId, ColoursPalette::searchBoxBackground);
    listButton.setColour (juce::TextButton::textColourOffId, ColoursPalette::textMain);
    listButton.setButtonText ("\u2630");
    addAndMakeVisible (listButton);
}

void TopToolbar::resized()
{
    auto r = getLocalBounds().reduced (10);
    auto crumbWidth = (int) (r.getWidth() * 0.25f);
    breadcrumbLabel.setBounds (r.removeFromLeft (crumbWidth));
    int reserved = 100 + 40 + 40 + 20;
    searchField.setBounds (r.removeFromLeft (r.getWidth() - reserved).reduced (10, 2));
    sortBox.setBounds (r.removeFromLeft (100).reduced (10, 2));
    gridButton.setBounds (r.removeFromLeft (40).reduced (5));
    listButton.setBounds (r.removeFromLeft (40).reduced (5));
}