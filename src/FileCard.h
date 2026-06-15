#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>
#include "BinaryData.h"


class FileCard : public juce::Button
{
public:
    enum class Type { Image, Video, Folder };
    //look for a more elegant way of storing this info, maybe pass it as a struct?
    FileCard(juce::String name, juce::String sizeText, juce::String path, juce::String resolution, juce::String created, juce::String edited, Type type, std::optional<juce::Image> image = std::nullopt);
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isDown) override;
    bool hitTest (int x, int y) override;

    // Provide/open data
    const juce::String& getFilePath() const { return filePath; }
    const juce::File getFile() const { return juce::File(filePath); }
    //Handlers
    std::function<void(const juce::String& path, juce::String& name, juce::Image& image, juce::String& resolution, juce::String& created, juce::String& edited, juce::String& filesize)> onOpen;
    std::function<void(const juce::String& path)> onFolder;    

    const Type getFileType(){return fileType;}
    bool nameMatchesSearch(const juce::String& query) const;
    bool tagMatchesSearch(const juce::String& query) const;
private:
    juce::String filename, filesize, res, created, edited;
    juce::String filePath;   // per-card info
    std::optional<juce::Image> tempThumbnail;
    juce::Image thumbnail;
    Type fileType;
};
