#include "MainComponent.h"
#include "FileHandler.h"
#include "TopToolbar.h"


MainComponent::MainComponent()
{
    // ----- Sidebar data -----
    quickAccessItems.clear();
    
    juce::File homeDir = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
    quickAccessItems.add(new NavItem("Home", 
        [this, homeDir] {
            loadFiles(homeDir, fileCards);
            if(onNavigate)
                onNavigate(homeDir.getFullPathName());
            reloadUI(fileCards);
         }));


    juce::File desktopDir = juce::File::getSpecialLocation(juce::File::userDesktopDirectory);
    quickAccessItems.add(new NavItem("Desktop", 
        [this, desktopDir] {
            loadFiles(desktopDir, fileCards);
            __raise source.Navigated(desktopDir.getFullPathName());
            reloadUI(fileCards);
         }));
        
    juce::File docDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    quickAccessItems.add(new NavItem(docDir.getFileName(), 
        [this, docDir] {
            loadFiles(docDir, fileCards);
            __raise source.Navigated(docDir.getFullPathName());
            reloadUI(fileCards);
         }));

    //quickAccessItems.add(new NavItem("Downloads",juce::File::));
    std::vector<std::unique_ptr<NavItem>> test;

    //quickAccessItems.add(new NavItem("Favorites", 12));

    drivesItems.clear();
    juce::Array<juce::File> rootDirs;
    juce::File::findFileSystemRoots (rootDirs);
    for (auto& root : rootDirs)
    {
        juce::String displayName = root.getVolumeLabel();
        if (displayName.isEmpty()){
            displayName = root.getFullPathName();
            }
        drivesItems.add(new NavItem(displayName, 
        [this, root] {
            loadFiles(root, fileCards);
            __raise source.Navigated(root.getFullPathName());
            reloadUI(fileCards);
         }));
    }

    libraryItems.clear();
    juce::File picturesDir = juce::File::getSpecialLocation(juce::File::userPicturesDirectory);
    libraryItems.add(new NavItem(picturesDir.getFileName(), 
        [this, picturesDir] {
            loadFiles(picturesDir, fileCards);
            __raise source.Navigated(picturesDir.getFullPathName());
            reloadUI(fileCards);
         }));

    juce::File moviesDir = juce::File::getSpecialLocation(juce::File::userMoviesDirectory);
    libraryItems.add(new NavItem(moviesDir.getFileName(), 
        [this, moviesDir] {
            loadFiles(moviesDir, fileCards);
            __raise source.Navigated(moviesDir.getFullPathName());
            reloadUI(fileCards);

         }));
    
    juce::File musicDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    libraryItems.add(new NavItem(musicDir.getFileName(), 
        [this, musicDir] {
            loadFiles(musicDir, fileCards);
            __raise source.Navigated(musicDir.getFullPathName());
            reloadUI(fileCards);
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


    loadFiles(picturesDir, fileCards);
    __raise source.Navigated(picturesDir.getFullPathName());
    
    for (auto *card : fileCards)
        addAndMakeVisible(card);
    // ----- Details side panel (keeps placeholder UI; we only open/close it) -----
    DetailsPanelComponent *details = nullptr; // non-owning pointer we keep
    {
        auto owned = std::make_unique<DetailsPanelComponent>();
        details = owned.get();                     // keep raw pointer BEFORE release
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
        std::cout << "hit0" << std::endl;
        details->setInfo(path, name, image, resolution, created, edited, filesize);
        detailsPanel.showOrHide(true);
    };

    auto sharedFolder = [this](const juce::String &path)
    {   
        juce::File file = juce::File(path);
        loadFiles(file, fileCards);
        __raise source.Navigated(path);
        reloadUI(fileCards);
    };

    // Give each card a path + the shared handler
    for (auto *card : fileCards)
    {
        card->onFolder = sharedFolder;
        card->onOpen = sharedOpen;
    }

    setSize(1000, 650);
}

void MainComponent::reloadUI(juce::OwnedArray<FileCard>& fileCards){    
    
    for (auto *card : fileCards)
        addAndMakeVisible(card);

    DetailsPanelComponent *details = nullptr; // non-owning pointer we keep
    {
        auto owned = std::make_unique<DetailsPanelComponent>();
        details = owned.get();                     // keep raw pointer BEFORE release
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
        // If you later add DetailsPanelComponent::setSelectedPath, call it here via 'details'
        details->setInfo(path, name, image, resolution, created, edited, filesize);
        detailsPanel.showOrHide(true);
    };
    auto sharedFolder = [this, &fileCards](const juce::String &path)
    {   
        std::cout << "hit1" << std::endl;
        juce::File file = juce::File(path);
        loadFiles(file, fileCards);
        __raise source.Navigated(path);
        reloadUI(fileCards);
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

    const int cardWidth = 160;
    const int cardHeight = 180;
    const int gapX = 20;
    const int gapY = 20;
    int cols = juce::jmax(1, (contentArea.getWidth() + gapX) / (cardWidth + gapX));
    int x = contentArea.getX();
    int yCard = contentArea.getY();
    int col = 0;

    for (auto *card : fileCards)
    {
        card->setBounds(x + col * (cardWidth + gapX), yCard, cardWidth, cardHeight);
        col++;
        if (col >= cols)
        {
            col = 0;
            yCard += cardHeight + gapY;
        }
    }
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
