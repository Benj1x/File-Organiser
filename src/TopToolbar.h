/*
    TopToolbar
    ----------
    A component representing the top navigation bar. It contains breadcrumbs,
    a search field, a sorting combobox and a pair of toggle buttons for
    switching views between grid and list. The component focuses purely on
    layout and styling, leaving behaviour to the hosting component.
*/

#pragma once

#include <JuceHeader.h>
#include "ColoursPalette.h"

class TopToolbar : public juce::Component
{
public:
    TopToolbar();
    void resized() override;

private:
    juce::Label breadcrumbLabel;
    juce::TextEditor searchField;
    juce::ComboBox sortBox;
    juce::TextButton gridButton {"Grid"}, listButton {"List"};
};