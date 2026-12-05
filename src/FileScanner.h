// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    FileScanner
    -----------
    Everything that touches the file system for the browser:

      * listing a directory (fast, no image decoding),
      * loading thumbnails / tags for entries in parallel,
      * walking a directory tree for recursive (tag) searches,
      * opening / revealing files with the OS.

    All scanning functions are meant to run on a background thread and stop
    early when the given stop_token is triggered.
*/

#pragma once

#include "FileEntry.h"
#include "Thumbnailer.h"
#include <functional>
#include <stop_token>
#include <vector>

namespace FileScanner
{
    constexpr int thumbnailSize = 512;

    FileKind classify (const juce::File& file);

    /** Builds an entry from cheap file-system information only (no decoding). */
    FileEntryPtr makeEntry (const juce::File& file);

    struct DetailsResult
    {
        juce::Image thumbnail;
        Thumbnailer::Deferred deferredThumbnail; // text/SVG preview, rendered on the message thread
        juce::String resolution;
        juce::StringArray tags;
    };

    /** Creates a thumbnail (and reads tags for images) for one file. Thread-safe. */
    DetailsResult loadDetails (const juce::File& file, FileKind kind);

    struct ListResult
    {
        std::vector<FileEntryPtr> entries;
        juce::String error; // non-empty when the directory couldn't be read
    };

    /** Lists the direct children of a directory (hidden files are skipped). */
    ListResult listDirectory (const juce::File& dir, std::stop_token stop);

    /** Calls `visit` for every non-hidden regular file below `root`.
        Unreadable directories are skipped. Stop by returning false. */
    void walkFiles (const juce::File& root, std::stop_token stop,
                    const std::function<bool (const juce::File&)>& visit);

    /** Loads details for `entries` using several threads. `onLoaded` is called
        from the worker threads, once per entry, with the loaded details. */
    void loadDetailsParallel (const std::vector<FileEntryPtr>& entries, std::stop_token stop,
                              const std::function<void (const FileEntryPtr&, DetailsResult)>& onLoaded);

    // OS integration
    void openWithDefaultApp (const juce::File& file);
    void revealInFileManager (const juce::File& file);
}
