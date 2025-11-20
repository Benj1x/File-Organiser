/*
    MainComponent
    -------------
    Hosts most if not all of our components.
*/

#pragma once

#include <JuceHeader.h>
#include "ColoursPalette.h"
#include "NavItem.h"
#include "FileCard.h"
#include "TopToolbar.h"

class MainComponent : public juce::Component
{
public:
    MainComponent();
    ~MainComponent() override;
    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void resized() override;

private:

    void createNavComponents (const juce::OwnedArray<NavItem>& items, juce::OwnedArray<NavItem>& components);
    juce::Rectangle<int> getSidebarBounds() const;
    juce::Rectangle<int> getToolbarBounds() const;
    int layoutSectionLabel (const juce::String& text, int y);
    int layoutNavItems (const juce::OwnedArray<NavItem>& list, int yStart);

    struct LabelInfo
    {
        juce::Rectangle<int> bounds;
        juce::String text;
    };

    const int sidebarWidth = 180;
    const int toolbarHeight = 52;

    TopToolbar topToolbar;
    juce::OwnedArray<NavItem> quickAccessItems;
    juce::OwnedArray<NavItem> drivesItems;
    juce::OwnedArray<NavItem> libraryItems;
    juce::OwnedArray<NavItem> quickAccessComponents;
    juce::OwnedArray<NavItem> drivesComponents;
    juce::OwnedArray<NavItem> libraryComponents;
    juce::OwnedArray<FileCard> fileCards;
    juce::OwnedArray<LabelInfo> sidebarLabels;
};