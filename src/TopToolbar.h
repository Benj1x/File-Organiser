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
#include "BorderlessLookAndFeel.h"

class TopToolbar : public juce::Component
{
public:
    std::function<void(const juce::String&)> onBreadcrumbClicked;

    TopToolbar();
    ~TopToolbar() override
    {
            for (auto crumbs : breadCrumbs){
                crumbs->setLookAndFeel(nullptr);
            }
    }
    void resized() override;
    void updateCrumbs(juce::String path);
    std::function<void(const juce::File dir)> onNavigate;
    juce::TextEditor searchField;

protected:


private:
    BorderlessLookAndFeel borderlessLAF;
    juce::OwnedArray<juce::TextButton> breadCrumbs;
    juce::Array<juce::String> getSubStrings(juce::juce_wchar ctlf, juce::String text);
    juce::ComboBox sortBox;
    juce::TextButton gridButton {"Grid"}, listButton {"List"};

};