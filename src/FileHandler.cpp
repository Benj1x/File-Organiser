#include <iostream>
#include <ctime>
#include <fstream>
#include <exiv2/exiv2.hpp>
#include <filesystem>
#include <juce_graphics/juce_graphics.h>
#include "string.h"
#include "FileHandler.h"


namespace fs = std::filesystem;

void openFileOs(std::string path) {
    #ifdef _WIN32
        std::string command = "start \"\" \"" + path + "\"";
    #elif __APPLE__
        std::string command = "open \"" + path + "\"";
    #else
    // Linux / BSD / other Unix
    std::string command = "xdg-open \"" + path + "\"";
#endif
    std::system(command.c_str());

    return;       
}
/*
* Use JUCELIB to reveal for all, Linux/Unix does not have a standardised way (KDE+GNOME+etc. each has their own)
* FIXME: Didn't really change much, could just call it manually instead, and use XDG again
*/
void revealFileOs(std::string path) {
    juce::File file(path);
    
    file.revealToUser();

    return;       
}

void loadFiles(juce::File test, juce::OwnedArray<FileCard>& fileCards){
    juce::Array<juce::Image> files;
        std::cout << "Called " << test.getFullPathName().toStdString() << std::endl;
    fileCards.clear();
    std::string path = juce::File::getSpecialLocation(juce::File::userPicturesDirectory).getFileName().toStdString();

    path = test.getFullPathName().toStdString();
    for (const auto & entry : fs::directory_iterator(path))
    {   
        std::cout << !entry.is_regular_file() << " " << !entry.is_directory() << entry.path() << "\n\n" <<std::endl;
        if (!entry.is_regular_file() && !entry.is_directory())
            continue;

        juce::File file (entry.path().string());

        juce::Image img = juce::ImageFileFormat::loadFrom(file);
        
        if (img.isValid()){
            //make 24 hour clock optional?
            fileCards.add(new FileCard(file.getFileName().toStdString(), resoloution(file.getSize()), file.getFullPathName().toStdString(), std::to_string(img.getWidth()) + "x" + std::to_string(img.getHeight()), file.getCreationTime().toString(true, true, true, true), file.getLastModificationTime().toString(true, true, true, true), FileCard::Type::Image, img));
        }
        if (file.isDirectory())
        {
            fileCards.add(new FileCard(file.getFileName().toStdString(), resoloution(file.getSize()), file.getFullPathName().toStdString(),  "This is a directory", file.getCreationTime().toString(true, true, true, true), file.getLastModificationTime().toString(true, true, true, true), FileCard::Type::Folder, std::nullopt));
        }
        // FIXME: Make threaded, to improve performance. Make it optional also
        // if (file.isDirectory())
        // {
        //     auto children = file.findChildFiles(juce::File::TypesOfFileToFind::findFilesAndDirectories, true);
        //     for (const auto & child : children)
        //     {
        //         std::cout << child.getFileName() << std::endl;
        //         img = juce::ImageFileFormat::loadFrom(child);
        //         if (img.isValid()){
        //         //make 24 hour clock optional?
        //         fileCards.add(new FileCard(file.getFileName().toStdString(), resoloution(child.getSize()), img, child.getFullPathName().toStdString(), std::to_string(img.getWidth()) + "x" + std::to_string(img.getHeight()), child.getCreationTime().toString(true, true, true, true), child.getLastModificationTime().toString(true, true, true, true)/*, FileCard::Type::Image*/));
        //         }
        //         else 
        //         {
        //             std::cout << "Error with file: " << file.getFileName().toStdString() << std::endl; 
        //         }
        //     }    
        // } 
        else 
        {
            std::cout << "Error with file: " << file.getFileName().toStdString() << std::endl; 
        }
        //auto img = Exiv2::ImageFactory::open(entry.path());
    }
    //fileCards.add(new FileCard("Forest_Walk.mp4", "156 MB"/*, FileCard::Type::Video*/));
}

//TODO: change name
juce::String resoloution(juce::int64 size)
{
    return juce::File::descriptionOfSizeInBytes(size);
}