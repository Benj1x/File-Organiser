#include "MainComponent.h"
#include "FileHandler.h"
#include "mainExif.h"
// #include "TopToolbar.h"

MainComponent::MainComponent()
{
    // ----- Sidebar data -----
    quickAccessItems.clear();

    juce::File homeDir = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
    quickAccessItems.add(new NavItem("Home",
                                     [this, homeDir]
                                     {
                                         setDirectory(homeDir);
                                     }));

    juce::File desktopDir = juce::File::getSpecialLocation(juce::File::userDesktopDirectory);
    quickAccessItems.add(new NavItem("Desktop",
                                     [this, desktopDir]
                                     {
                                         setDirectory(desktopDir);
                                     }));

    juce::File docDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    quickAccessItems.add(new NavItem(docDir.getFileName(),
                                     [this, docDir]
                                     {
                                         setDirectory(docDir);
                                     }));

    // quickAccessItems.add(new NavItem("Downloads",juce::File::));
    std::vector<std::unique_ptr<NavItem>> test;

    // quickAccessItems.add(new NavItem("Favorites", 12));

    drivesItems.clear();
    juce::Array<juce::File> rootDirs;
    juce::File::findFileSystemRoots(rootDirs);
    for (auto &root : rootDirs)
    {
        juce::String displayName = root.getVolumeLabel();
        if (displayName.isEmpty())
        {
            displayName = root.getFullPathName();
        }
        drivesItems.add(new NavItem(displayName,
                                    [this, root]
                                    {
                                        setDirectory(root);
                                    }));
    }

    libraryItems.clear();
    juce::File picturesDir = juce::File::getSpecialLocation(juce::File::userPicturesDirectory);
    libraryItems.add(new NavItem(picturesDir.getFileName(),
                                 [this, picturesDir]
                                 {
                                     setDirectory(picturesDir);
                                 }));

    juce::File moviesDir = juce::File::getSpecialLocation(juce::File::userMoviesDirectory);
    libraryItems.add(new NavItem(moviesDir.getFileName(),
                                 [this, moviesDir]
                                 {
                                     setDirectory(moviesDir);
                                 }));

    juce::File musicDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    libraryItems.add(new NavItem(musicDir.getFileName(),
                                 [this, musicDir]
                                 {
                                     setDirectory(musicDir);
                                 }));
    createNavComponents(quickAccessItems, quickAccessComponents);
    createNavComponents(drivesItems, drivesComponents);
    createNavComponents(libraryItems, libraryComponents);

    if (!quickAccessComponents.isEmpty())
        quickAccessComponents.getFirst()->setSelected(true);

    addAndMakeVisible(topToolbar);
    for (auto *c : quickAccessComponents)
        addAndMakeVisible(c);
    for (auto *c : drivesComponents)
        addAndMakeVisible(c);
    for (auto *c : libraryComponents)
        addAndMakeVisible(c);

    setDirectory(picturesDir);
    topToolbar.updateCrumbs(picturesDir.getFullPathName());

    addAndMakeVisible(filesViewport);

    filesViewport.setViewedComponent(&filesContainer, false);
    filesViewport.setScrollBarsShown(true, false);
    
    // ----- Details side panel (keeps placeholder UI; we only open/close it) -----
    DetailsPanelComponent *details = nullptr; // non-owning pointer we keep
    {
        auto owned = std::make_unique<DetailsPanelComponent>();
        details = owned.get();                    // keep raw pointer BEFORE release
        detailsPanel.setContent(owned.release()); // SidePanel takes ownership of the component
    }

    addAndMakeVisible(detailsPanel);
    detailsPanel.showOrHide(false);

    // close action uses our non-owning pointer
    // details->onClose = [this]
    // { detailsPanel.showOrHide(false); };
    // ----- One shared handler for all cards -----
    auto sharedOpen = [this, details](const juce::String &path, juce::String &name, juce::Image &image, juce::String &resolution, juce::String &created, juce::String &edited, juce::String &filesize)
    {
        details->setInfo(path, name, image, resolution, created, edited, filesize);
        detailsPanel.showOrHide(true);
    };

    auto sharedFolder = [this](const juce::String &path)
    {
        juce::File file = juce::File(path);
        topToolbar.updateCrumbs(path);
        setDirectory(juce::File(path));
    };

    // Give each card a path + the shared handler
    for (auto *card : fileCards)
    {
        card->onFolder = sharedFolder;
        card->onOpen = sharedOpen;
    }

    topToolbar.onNavigate = [this](const juce::File &dir)
    {
        topToolbar.updateCrumbs(dir.getFullPathName());
        setDirectory(dir);
    };
    
    //Probably tempoary, works, but seaches should probably also move in the UI
    topToolbar.searchField.onTextChange = [this]
    {
        auto query = topToolbar.searchField.getText();
        auto text = query;

        const bool isTag = query.startsWithIgnoreCase("tags:") || query.startsWithIgnoreCase("tag:");
        
        if (isTag)         
            query = query.fromFirstOccurrenceOf(":", false, false).trimStart();

        for (auto* card : fileCards)
        {
            const bool match = isTag
            ? tagMatchesSearch(query)
            : card->nameMatchesSearch(query);
            card->setVisible(match);
        }
        resized();
        filesContainer.repaint();
    };

    setSize(1000, 650);
}

bool MainComponent::tagMatchesSearch(const juce::String& query) const{
    if (query.isEmpty())
        return true;

    ExifData exif;
    auto tags = exif.getTagsInDirectory(currentDirectory);//If we want to search sub dirs, this probably has to change
    for(const auto& tag : tags){
        if (tag.containsIgnoreCase(query))
            return true;
    }
    return false;
}

void MainComponent::setDirectory(const juce::File& dir)
{
    topToolbar.updateCrumbs(dir.getFullPathName());
    
    currentDirectory = dir.getFullPathName().toStdString();

    // detach old cards from UI
    for (auto* c : fileCards)
        filesContainer.removeChildComponent(c);

    // delete old cards
    fileCards.clear(true);

    // rebuild (loadFiles must NOT clear)
    loadFiles(dir, fileCards);

    DetailsPanelComponent *details = nullptr; // non-owning pointer we keep
    {
        auto owned = std::make_unique<DetailsPanelComponent>();
        details = owned.get();                    // keep raw pointer BEFORE release
        detailsPanel.setContent(owned.release()); // SidePanel takes ownership of the component
    }
    
    auto sharedOpen = [this, details](const juce::String &path, juce::String &name, juce::Image &image, juce::String &resolution, juce::String &created, juce::String &edited, juce::String &filesize)
    {
        details->setInfo(path, name, image, resolution, created, edited, filesize);
        detailsPanel.showOrHide(true);
    };

    auto sharedFolder = [this](const juce::String &path)
    {
        juce::File file = juce::File(path);
        topToolbar.updateCrumbs(path);
        setDirectory(juce::File(path));
    };
    detailsPanel.showOrHide(false);//potentially remove this, and update code so we can keep the panel in view on navigation

    for (auto* c : fileCards)
    {
        c->onOpen = sharedOpen;
        c->onFolder = sharedFolder;
        filesContainer.addAndMakeVisible(c);
    }

    resized();
    repaint();
}

void MainComponent::reloadUI(juce::OwnedArray<FileCard> &fileCards)
{

    for (auto *card : fileCards)
        addAndMakeVisible(card);

    DetailsPanelComponent *details = nullptr; // non-owning pointer we keep
    {
        auto owned = std::make_unique<DetailsPanelComponent>();
        details = owned.get();                    // keep raw pointer BEFORE release
        detailsPanel.setContent(owned.release()); // SidePanel takes ownership of the component
    }

    addAndMakeVisible(detailsPanel);
    detailsPanel.showOrHide(false);

    // close action uses our non-owning pointer
    // details->onClose = [this]
    // { detailsPanel.showOrHide(false); };

    // handlers

    auto sharedOpen = [this, details](const juce::String &path, juce::String &name, juce::Image &image, juce::String &resolution, juce::String &created, juce::String &edited, juce::String &filesize)
    {
        details->setInfo(path, name, image, resolution, created, edited, filesize);
        detailsPanel.showOrHide(true);
    };
    auto sharedFolder = [this, &fileCards](const juce::String &path)
    {
        juce::File file = juce::File(path);
        topToolbar.updateCrumbs(path);
        setDirectory(file);
    };
    for (auto *card : fileCards)
    {
        card->onFolder = sharedFolder;
        card->onOpen = sharedOpen;
    }
    resized();
    repaint();
}

MainComponent::~MainComponent() = default;

void MainComponent::paint(juce::Graphics &g)
{
    g.fillAll(ColoursPalette::background);

    auto sidebarBounds = getSidebarBounds();
    g.setColour(ColoursPalette::sidebarBackground);
    g.fillRect(sidebarBounds);

    auto toolbarBounds = getToolbarBounds();
    g.setColour(ColoursPalette::toolbarBackground);
    g.fillRect(toolbarBounds);
}

void MainComponent::resized()
{
    sidebarLabels.clear(true);  
    auto area = getLocalBounds();
    auto sidebarBounds = getSidebarBounds();
    auto toolbarBounds = getToolbarBounds();

    topToolbar.setBounds(toolbarBounds);

    int y = sidebarBounds.getY() + 20;
    y = layoutSectionLabel("Quick Access", y);
    y = layoutNavItems(quickAccessComponents, y);
    y += 10;
    y = layoutSectionLabel("Drives", y);
    y = layoutNavItems(drivesComponents, y);
    y += 10;
    y = layoutSectionLabel("Library", y);
    layoutNavItems(libraryComponents, y);

    auto contentArea = area;
    contentArea.removeFromLeft(sidebarWidth);
    contentArea.removeFromTop(toolbarHeight);
    contentArea.reduce(20, 20);
    filesViewport.setBounds(contentArea);
    
    const int cardWidth = 160;
    const int cardHeight = 180;
    const int gapX = 20;
    const int gapY = 20;
    int cols = juce::jmax(1, (contentArea.getWidth() + gapX) / (cardWidth + gapX));
    int x = 0;
    int yCard = 0;
    int col = 0;

    for (auto *card : fileCards)
    {
        if (!card->isVisible())
            continue;

        card->setBounds(x + col * (cardWidth + gapX), yCard, cardWidth, cardHeight);
        col++;
        if (col >= cols)
        {
            col = 0;
            yCard += cardHeight + gapY;
        }
    }
    int rowsHeight = yCard + cardHeight;
    filesContainer.setSize(contentArea.getWidth(), juce::jmax(contentArea.getHeight(), rowsHeight));
}

void MainComponent::paintOverChildren(juce::Graphics &g)
{
    g.setColour(ColoursPalette::textSecondary);
    g.setFont(12.0f);
    for (auto &label : sidebarLabels)
        g.drawFittedText(label->text.toUpperCase(), label->bounds.reduced(12, 0),
                         juce::Justification::centredLeft, 1);
}

void MainComponent::createNavComponents(const juce::OwnedArray<NavItem> &items, juce::OwnedArray<NavItem> &components)
{
    components.clear();
    for (auto &item : items)
    {
        auto *nav = new NavItem(item->label, item->callback);
        components.add(nav);
    }
}

juce::Rectangle<int> MainComponent::getSidebarBounds() const
{
    return juce::Rectangle<int>(0, 0, sidebarWidth, getHeight());
}

juce::Rectangle<int> MainComponent::getToolbarBounds() const
{
    return juce::Rectangle<int>(sidebarWidth, 0, getWidth() - sidebarWidth, toolbarHeight);
}

int MainComponent::layoutSectionLabel(const juce::String &text, int y)
{
    const int labelHeight = 20;
    juce::Rectangle<int> labelBounds(0, y, sidebarWidth, labelHeight);
    sidebarLabels.add(new LabelInfo{labelBounds, text});
    return y + labelHeight;
}

int MainComponent::layoutNavItems(const juce::OwnedArray<NavItem> &list, int yStart)
{
    const int itemHeight = 28;
    for (auto *nav : list)
    {
        nav->setBounds(0, yStart, sidebarWidth, itemHeight);
        yStart += itemHeight;
    }
    return yStart;
}
