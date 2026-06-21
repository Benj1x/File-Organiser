/*
    MainComponent
    -------------
    Hosts most if not all of our components.
*/

#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <JuceHeader.h>
#include "ColoursPalette.h"
#include "NavItem.h"
#include "FileCard.h"
#include "DetailsPanel.h"
#include "TopToolbar.h"
#include <stdio.h>

class MainComponent : public juce::Component
{
public:
    MainComponent();
    ~MainComponent() override;
    void paint (juce::Graphics& g) override;
    void paintOverChildren (juce::Graphics& g) override;
    void resized() override;
    void reloadUI(juce::OwnedArray<FileCard>& fileCards);

private:
    void setDirectory(const juce::File& dir);
    void createNavComponents (const juce::OwnedArray<NavItem>& items, juce::OwnedArray<NavItem>& components);
    juce::Rectangle<int> getSidebarBounds() const;
    juce::Rectangle<int> getToolbarBounds() const;
    int layoutSectionLabel (const juce::String& text, int y);
    int layoutNavItems (const juce::OwnedArray<NavItem>& list, int yStart);
    bool tagMatchesSearch(const juce::String& query) const; 
    struct LabelInfo
    {
        juce::Rectangle<int> bounds;
        juce::String text;
    };

    const int sidebarWidth = 180;
    const int toolbarHeight = 52;
    std::string currentDirectory;

    TopToolbar topToolbar;
    juce::OwnedArray<NavItem> quickAccessItems;
    juce::OwnedArray<NavItem> drivesItems;
    juce::OwnedArray<NavItem> libraryItems;
    juce::OwnedArray<NavItem> quickAccessComponents;
    juce::OwnedArray<NavItem> drivesComponents;
    juce::OwnedArray<NavItem> libraryComponents;
    juce::OwnedArray<FileCard> fileCards;
    juce::OwnedArray<LabelInfo> sidebarLabels;
    juce::Viewport filesViewport;
    juce::Component filesContainer;
    DetailsPanelComponent* details = nullptr;
    juce::SidePanel detailsPanel { "Details", 360, false }; // slides from right
};