#pragma once

#include <exiv2/exiv2.hpp>
#include <JuceHeader.h>

struct result {juce::String soft; juce::String color; juce::String cam; juce::String isoSpeed; juce::String shutterSpeed; juce::String ap; juce::String focalLength; juce::Array<juce::String> imgTags;}; 

class ExifData : public juce::Component
{
public:
    result dumpExif(const juce::String &path);
    int removeTag(const juce::String &path, juce::String tagToRemove);
    int writeTags(const juce::String &path, juce::String tagToWrite);
    juce::Array<juce::String> getTags(const juce::String &path);
    juce::Array<juce::String> getTagsInDirectory(const juce::String &path);
    juce::Array<juce::File> findFilesWithTagRecursive(const juce::String &path/*, juce::array<juce::String> tagsToFind*/);



private:
    std::string getIccDescriptionFromMem(const unsigned char* data, size_t size);
    juce::Array<juce::String> getSubStrings(std::string text);
    juce::StringArray getTagsForFile(const juce::File& file);

    std::string getEmbeddedColorProfileName(const std::string path);
};
