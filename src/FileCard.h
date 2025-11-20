#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
//#include <ColoursPalette.h>

class FileCard : public juce::Button
{
public:
    enum class Type { Image, Video, Folder };

    FileCard (juce::String name, juce::String sizeText, Type type);

    void paintButton (juce::Graphics& g, bool isMouseOver, bool isDown) override;
    bool hitTest (int x, int y) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

private:
    juce::String filename, filesize;
    Type fileType;
};
