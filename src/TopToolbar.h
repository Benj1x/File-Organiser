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
#include "BorderlessLookAndFeel.cpp"

class TopToolbar : public juce::Component
{
public:
    std::function<void(const juce::String&)> onNavigate;

    TopToolbar();
    ~TopToolbar() override
    {
            bread.setLookAndFeel(nullptr);
    }
    void resized() override;

protected:

private:
    void updateCrumbs(juce::String path);
    void getSubStrings(juce::juce_wchar ctlf, juce::String text);
    juce::TextButton bread;
    juce::Label breadcrumbLabel;
    juce::TextEditor searchField;
    juce::ComboBox sortBox;
    juce::TextButton gridButton {"Grid"}, listButton {"List"};
    BorderlessLookAndFeel borderlessLAF;
};