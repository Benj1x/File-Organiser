#include "MainComponent.h"

MainComponent::MainComponent()
{
    quickAccessItems.clear();
    quickAccessItems.add(new NavItem("Home", -1));
    quickAccessItems.add(new NavItem("Desktop", -1));
    quickAccessItems.add(new NavItem("Downloads", -1));
    quickAccessItems.add(new NavItem("Favorites", 12));

    drivesItems.clear();
    drivesItems.add(new NavItem("Macintosh HD", -1));
    drivesItems.add(new NavItem("Applications", -1));
    drivesItems.add(new NavItem("System", -1));
    drivesItems.add(new NavItem("Users", -1));
    drivesItems.add(new NavItem("External SSD", -1));
    drivesItems.add(new NavItem("Network", -1));

    libraryItems.clear();
    libraryItems.add(new NavItem("Images", 248));
    libraryItems.add(new NavItem("Videos", 64));
    libraryItems.add(new NavItem("Documents", 90));

    createNavComponents (quickAccessItems, quickAccessComponents);
    createNavComponents (drivesItems, drivesComponents);
    createNavComponents (libraryItems, libraryComponents);

    if (! quickAccessComponents.isEmpty())
        quickAccessComponents.getFirst()->setSelected (true);

    addAndMakeVisible (topToolbar);
    for (auto* c : quickAccessComponents) addAndMakeVisible (c);
    for (auto* c : drivesComponents)     addAndMakeVisible (c);
    for (auto* c : libraryComponents)    addAndMakeVisible (c);

    // Straight ripped from figma, this is of course wrong
    fileCards.add (new FileCard ("Mountain_Landscape.jpg", "4.2 MB", FileCard::Type::Image));
    fileCards.add (new FileCard ("Ocean_Sunset.jpg",      "3.8 MB", FileCard::Type::Image));
    fileCards.add (new FileCard ("Forest_Walk.mp4",        "156 MB", FileCard::Type::Video));
    fileCards.add (new FileCard ("City_Timelapse.mp4",     "284 MB", FileCard::Type::Video));
    fileCards.add (new FileCard ("Desert_Dunes.jpg",       "5.1 MB", FileCard::Type::Image));
    fileCards.add (new FileCard ("Waterfall.jpg",          "4.7 MB", FileCard::Type::Image));
    fileCards.add (new FileCard ("Projects",               "—",      FileCard::Type::Folder));
    fileCards.add (new FileCard ("Vacation_2025",          "—",      FileCard::Type::Folder));

    for (auto* card : fileCards) addAndMakeVisible (card);

    setSize (1000, 650);
}

MainComponent::~MainComponent() = default;

void MainComponent::paint (juce::Graphics& g)
{
    g.fillAll (ColoursPalette::background);

    auto sidebarBounds = getSidebarBounds();
    g.setColour (ColoursPalette::sidebarBackground);
    g.fillRect (sidebarBounds);

    auto toolbarBounds = getToolbarBounds();
    g.setColour (ColoursPalette::toolbarBackground);
    g.fillRect (toolbarBounds);
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    auto sidebarBounds = getSidebarBounds();
    auto toolbarBounds = getToolbarBounds();

    topToolbar.setBounds (toolbarBounds);

    int y = sidebarBounds.getY() + 20;
    y = layoutSectionLabel ("Quick Access", y);
    y = layoutNavItems (quickAccessComponents, y);
    y += 10;
    y = layoutSectionLabel ("Drives", y);
    y = layoutNavItems (drivesComponents, y);
    y += 10;
    y = layoutSectionLabel ("Library", y);
    layoutNavItems (libraryComponents, y);

    auto contentArea = area;
    contentArea.removeFromLeft (sidebarWidth);
    contentArea.removeFromTop (toolbarHeight);
    contentArea.reduce (20, 20);
    const int cardWidth  = 160;
    const int cardHeight = 180;
    const int gapX = 20;
    const int gapY = 20;
    int cols = juce::jmax (1, (contentArea.getWidth() + gapX) / (cardWidth + gapX));
    int x = contentArea.getX();
    int yCard = contentArea.getY();
    int col = 0;
    for (auto* card : fileCards)
    {
        card->setBounds (x + col * (cardWidth + gapX), yCard, cardWidth, cardHeight);
        col++;
        if (col >= cols)
        {
            col = 0;
            yCard += cardHeight + gapY;
        }
    }
}

void MainComponent::paintOverChildren (juce::Graphics& g)
{
    g.setColour (ColoursPalette::textSecondary);
    g.setFont (12.0f);
    for (auto& label : sidebarLabels)
    {
        g.drawFittedText (label->text.toUpperCase(), label->bounds.reduced (12, 0), juce::Justification::centredLeft, 1);
    }
}

void MainComponent::createNavComponents (const juce::OwnedArray<NavItem>& items, juce::OwnedArray<NavItem>& components)
{
    components.clear();
    for (auto& item : items)
    {
        auto* nav = new NavItem (item->label, item->itemCount);
        components.add (nav);
    }
}

juce::Rectangle<int> MainComponent::getSidebarBounds() const
{
    return juce::Rectangle<int> (0, 0, sidebarWidth, getHeight());
}

juce::Rectangle<int> MainComponent::getToolbarBounds() const
{
    return juce::Rectangle<int> (sidebarWidth, 0, getWidth() - sidebarWidth, toolbarHeight);
}

int MainComponent::layoutSectionLabel (const juce::String& text, int y)
{
    const int labelHeight = 20;
    juce::Rectangle<int> labelBounds (0, y, sidebarWidth, labelHeight);
    sidebarLabels.add(new LabelInfo { labelBounds, text });
    return y + labelHeight;
}

int MainComponent::layoutNavItems (const juce::OwnedArray<NavItem>& list, int yStart)
{
    const int itemHeight = 28;
    for (auto* nav : list)
    {
        nav->setBounds (0, yStart, sidebarWidth, itemHeight);
        yStart += itemHeight;
    }
    return yStart;
}