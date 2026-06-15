#include "TopToolbar.h"

TopToolbar::TopToolbar()
{
    searchField.setColour(juce::TextEditor::backgroundColourId, ColoursPalette::searchBoxBackground);
    searchField.setColour(juce::TextEditor::outlineColourId, ColoursPalette::searchBoxOutline);
    searchField.setColour(juce::TextEditor::textColourId, ColoursPalette::textMain);
    searchField.setJustification(juce::Justification::centredLeft);
    searchField.setFont(14.0f);
    searchField.setTextToShowWhenEmpty("Search everywhere...", ColoursPalette::hintText);
    addAndMakeVisible(searchField);

    sortBox.addItem("Name", 1);
    sortBox.addItem("Date modified", 2);
    sortBox.addItem("Size", 3);
    sortBox.addItem("Tags", 4);
    sortBox.setSelectedId(1);
    sortBox.setColour(juce::ComboBox::backgroundColourId, ColoursPalette::searchBoxBackground);
    sortBox.setColour(juce::ComboBox::outlineColourId, ColoursPalette::searchBoxOutline);
    sortBox.setColour(juce::ComboBox::textColourId, ColoursPalette::textMain);
    sortBox.setColour(juce::ComboBox::arrowColourId, ColoursPalette::highlight);
    addAndMakeVisible(sortBox);

    gridButton.setColour(juce::TextButton::buttonColourId, ColoursPalette::searchBoxBackground);
    gridButton.setColour(juce::TextButton::textColourOffId, ColoursPalette::textMain);
    gridButton.setButtonText("\u25A9");
    addAndMakeVisible(gridButton);

    listButton.setColour(juce::TextButton::buttonColourId, ColoursPalette::searchBoxBackground);
    listButton.setColour(juce::TextButton::textColourOffId, ColoursPalette::textMain);
    listButton.setButtonText("\u2630");
    addAndMakeVisible(listButton);
}

void TopToolbar::resized()
{
    auto r = getLocalBounds().reduced(10);

    auto crumbArea = r.removeFromLeft((int)(r.getWidth() * 0.25f));

    // layout breadcrumb buttons horizontally
    int x = crumbArea.getX();
    const int y = crumbArea.getY();
    const int h = crumbArea.getHeight();

    for (auto* btn : breadCrumbs)
    {   
        auto& lf = btn->getLookAndFeel();
        auto font = lf.getTextButtonFont(*btn, btn->getHeight());
        auto w = (int) font.getStringWidthFloat(btn->getButtonText()) + 12;

        btn->setBounds(x, y, w, h);
        x += w;

        if (x >= crumbArea.getRight())
            break;
    }

    int reserved = 100 + 40 + 40 + 20;
    searchField.setBounds(r.removeFromLeft(r.getWidth() - reserved).reduced(10, 2));
    sortBox.setBounds(r.removeFromLeft(100).reduced(10, 2));
    gridButton.setBounds(r.removeFromLeft(40).reduced(5));
    listButton.setBounds(r.removeFromLeft(40).reduced(5));
}

void TopToolbar::updateCrumbs(juce::String path)
{
    juce::Logger::writeToLog("Updating breadcrumbs for path: " + path);
    for (auto* b : breadCrumbs)
    {
        //b->setLookAndFeel(nullptr);
        removeChildComponent(b);
    }
    breadCrumbs.clear(true);

    auto parts = getSubStrings(juce::File(path).getSeparatorChar(), path);

    juce::String accumulated;
    for (int i = 0; i < parts.size(); ++i)
    {
        const auto& part = parts.getReference(i);
        if (part.isEmpty())
            continue;

        accumulated << juce::File::getSeparatorString() << part; 
        auto* btn = breadCrumbs.add(new juce::TextButton());
        btn->setLookAndFeel(&borderlessLAF);
        btn->setMouseCursor(juce::MouseCursor::PointingHandCursor);

        juce::String display = part;
        if (i < parts.size() - 1)
            display << " > ";

        btn->setButtonText(display);
        btn->setComponentID(accumulated); // store the real path target
        std::cout << accumulated << std::endl;
        btn->onClick = [this, target = accumulated]
        {
            if (onNavigate) onNavigate(juce::File(target));
        };
        addAndMakeVisible(btn);
    }
    resized();
    repaint();
}

juce::Array<juce::String> TopToolbar::getSubStrings(juce::juce_wchar ctlf, juce::String text)
{
    juce::String t = text;
    juce::Array<juce::String> crumbs;
    std::cout << text << std::endl;
    while (!t.isEmpty())
    {
        auto pos = t.indexOfChar(ctlf);
        if (pos < 0)
        { // no more delimiters
            crumbs.add(t);
            break;
        }

        crumbs.add(t.substring(0, pos));
        t = t.substring(pos + 1);
    }
    return crumbs;
}