#include <iostream>
#include <ctime>
#include <fstream>
#include <exiv2/exiv2.hpp>
#include <filesystem>
#include <juce_graphics/juce_graphics.h>
#include "string.h"
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include "FileHandler.h"

namespace fs = std::filesystem;

void openFileOs(std::string path)
{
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
void revealFileOs(std::string path)
{
    juce::File file(path);

    file.revealToUser();

    return;
}

void loadFiles(juce::File test, juce::OwnedArray<FileCard> &fileCards)
{

    juce::Array<juce::Image> files;
    std::cout << "Called " << test.getFullPathName().toStdString() << std::endl;

    std::string path = juce::File::getSpecialLocation(juce::File::userPicturesDirectory).getFileName().toStdString();

    path = test.getFullPathName().toStdString();

    std::vector<fs::directory_entry> entries;

    for (const auto &entry : fs::directory_iterator(path))
    {
        if (entry.is_regular_file() || entry.is_directory())
            entries.push_back(entry);
    }

    std::vector<std::jthread> workers;
    const auto hardware_threads = std::thread::hardware_concurrency();
    const auto max_workers = hardware_threads == 0 ? 1U : hardware_threads;
    const auto worker_count = std::min<std::size_t>(static_cast<std::size_t>(max_workers), entries.size());

    std::atomic<std::size_t> index = 0;
    std::mutex fileCardsMutex;

    workers.reserve(worker_count);

    for (std::size_t worker = 0; worker < worker_count; ++worker)
    {
        workers.emplace_back([&]()
                             {
        while (true)
        {
            const auto currentIndex = index.fetch_add(1);

            if (currentIndex >= entries.size())
                break;

            const auto& entry = entries[currentIndex];

            juce::File file(entry.path().string());

            if (file.isDirectory())
            {
                auto* card = new FileCard(
                    file.getFileName().toStdString(),
                    resoloution(file.getSize()),
                    file.getFullPathName().toStdString(),
                    "This is a directory",
                    file.getCreationTime().toString(true, true, true, true),
                    file.getLastModificationTime().toString(true, true, true, true),
                    FileCard::Type::Folder,
                    std::nullopt
                );

                {
                    std::lock_guard<std::mutex> lock(fileCardsMutex);
                    fileCards.add(card);
                }

                continue; //skip image loading
            }

            juce::Image img = juce::ImageFileFormat::loadFrom(file);

            if (img.isValid())
            {
                auto* card = new FileCard(
                    file.getFileName().toStdString(),
                    resoloution(file.getSize()),
                    file.getFullPathName().toStdString(),
                    std::to_string(img.getWidth()) + "x" + std::to_string(img.getHeight()),
                    file.getCreationTime().toString(true, true, true, true),
                    file.getLastModificationTime().toString(true, true, true, true),
                    FileCard::Type::Image,
                    img
                );

                {
                    std::lock_guard<std::mutex> lock(fileCardsMutex);
                    fileCards.add(card);
                }
            }
        } });
    }
    // auto img = Exiv2::ImageFactory::open(entry.path());
    // fileCards.add(new FileCard("Forest_Walk.mp4", "156 MB"/*, FileCard::Type::Video*/));
}

// TODO: change name
juce::String resoloution(juce::int64 size)
{
    return juce::File::descriptionOfSizeInBytes(size);
}