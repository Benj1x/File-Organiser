// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    FileEntry
    ---------
    Plain data describing one file or folder shown in the browser.

    FileFacts holds everything the search needs (name, kind, size, dates,
    tags); FileEntry adds the thumbnail and other display-only data.
*/

#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include <memory>

enum class FileKind
{
    Folder,
    Image,
    Video,
    Other
};

struct FileFacts
{
    juce::File file;
    FileKind kind = FileKind::Other;
    juce::String name;
    juce::int64 sizeBytes = 0;
    juce::Time created, modified;
    juce::StringArray tags;

    juce::String getPath() const { return file.getFullPathName(); }
    juce::String getExtension() const { return file.getFileExtension().trimCharactersAtStart(".").toLowerCase(); }
};

struct FileEntry : FileFacts
{
    juce::Image thumbnail;   // downscaled preview, invalid until loaded
    juce::String resolution; // "W x H" for images, empty otherwise

    // True once the background loader has filled in thumbnail, resolution and tags.
    bool detailsLoaded = false;

    juce::String getSizeText() const
    {
        return kind == FileKind::Folder ? juce::String("Folder")
                                        : juce::File::descriptionOfSizeInBytes(sizeBytes);
    }
};

using FileEntryPtr = std::shared_ptr<FileEntry>;
