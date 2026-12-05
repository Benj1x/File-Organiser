// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "FileScanner.h"
#include "Metadata.h"

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <thread>

#if JUCE_LINUX || JUCE_BSD
 #include <spawn.h>
 #include <sys/wait.h>
 extern char** environ;
#endif

namespace fs = std::filesystem;

namespace
{
    /** Native path conversion that keeps non-ASCII names intact on Windows. */
    fs::path toFsPath (const juce::File& f)
    {
       #if JUCE_WINDOWS
        return fs::path (f.getFullPathName().toWideCharPointer());
       #else
        return fs::path (f.getFullPathName().toStdString());
       #endif
    }

    juce::File toJuceFile (const fs::path& p)
    {
        const auto u8 = p.u8string();
        return juce::File (juce::String::fromUTF8 (reinterpret_cast<const char*> (u8.data()), (int) u8.size()));
    }

    bool isHiddenName (const fs::path& p)
    {
        const auto name = p.filename().u8string();
        return ! name.empty() && name[0] == u8'.';
    }

    bool hasExtension (const juce::File& file, std::initializer_list<const char*> extensions)
    {
        const auto ext = file.getFileExtension().trimCharactersAtStart (".").toLowerCase();
        return std::any_of (extensions.begin(), extensions.end(), [&] (const char* e) { return ext == e; });
    }

   #if JUCE_LINUX || JUCE_BSD
    /** Starts a program without going through a shell. Returns its pid or -1. */
    pid_t spawn (const juce::StringArray& args)
    {
        std::vector<std::string> storage;
        for (auto& a : args)
            storage.push_back (a.toStdString());

        std::vector<char*> argv;
        for (auto& s : storage)
            argv.push_back (s.data());
        argv.push_back (nullptr);

        pid_t pid = -1;
        if (posix_spawnp (&pid, argv[0], nullptr, nullptr, argv.data(), environ) != 0)
            return -1;
        return pid;
    }

    /** Waits for a child in the background (so it doesn't linger as a zombie)
        and optionally runs a fallback if it fails. */
    void reapInBackground (pid_t pid, std::function<void()> onFailure = {})
    {
        std::thread ([pid, onFailure = std::move (onFailure)]
        {
            int status = 0;
            const bool ok = waitpid (pid, &status, 0) == pid && WIFEXITED (status) && WEXITSTATUS (status) == 0;
            if (! ok && onFailure)
                onFailure();
        }).detach();
    }

    void xdgOpen (const juce::File& target)
    {
        auto pid = spawn ({ "xdg-open", target.getFullPathName() });
        if (pid > 0)
            reapInBackground (pid);
    }
   #endif
}

//==============================================================================
FileKind FileScanner::classify (const juce::File& file)
{
    if (file.isDirectory())
        return FileKind::Folder;

    if (hasExtension (file, { "jpg", "jpeg", "jpe", "png", "gif", "bmp", "webp", "tif", "tiff", "heic", "heif", "avif",
                              "dng", "cr2", "cr3", "nef", "arw", "orf", "rw2", "raf", "pef", "srw", "psd", "exv" }))
        return FileKind::Image;

    if (hasExtension (file, { "mp4", "m4v", "mov", "mkv", "avi", "webm", "wmv", "flv", "mpg", "mpeg", "3gp" }))
        return FileKind::Video;

    return FileKind::Other;
}

FileEntryPtr FileScanner::makeEntry (const juce::File& file)
{
    auto e = std::make_shared<FileEntry>();
    e->file = file;
    e->kind = classify (file);
    e->name = file.getFileName();
    e->sizeBytes = e->kind == FileKind::Folder ? 0 : file.getSize();
    e->created = file.getCreationTime();
    e->modified = file.getLastModificationTime();
    // Everything except folders gets a thumbnail loaded in the background.
    e->detailsLoaded = e->kind == FileKind::Folder;
    return e;
}

FileScanner::DetailsResult FileScanner::loadDetails (const juce::File& file, FileKind kind)
{
    DetailsResult result;
    if (kind == FileKind::Folder)
        return result;

    if (kind != FileKind::Image)
    {
        auto thumb = Thumbnailer::create (file, thumbnailSize);
        result.thumbnail = thumb.image;
        result.deferredThumbnail = thumb.deferred;
        return result;
    }

    // JUCE decodes JPEG/PNG/GIF itself; for anything else ask Exiv2 for an embedded preview.
    const bool juceCanDecode = hasExtension (file, { "jpg", "jpeg", "jpe", "png", "gif" });
    const auto info = Metadata::readForThumbnail (file, ! juceCanDecode);
    result.tags = info.tags;

    auto image = juceCanDecode ? juce::ImageFileFormat::loadFrom (file) : juce::Image();
    int fullW = image.getWidth(), fullH = image.getHeight();

    if (! image.isValid() && info.embeddedPreview.getSize() > 0)
        image = juce::ImageFileFormat::loadFrom (info.embeddedPreview.getData(), info.embeddedPreview.getSize());

    if (info.pixelWidth > 0 && info.pixelHeight > 0)
    {
        fullW = info.pixelWidth;
        fullH = info.pixelHeight;
    }

    if (image.isValid())
        result.thumbnail = Thumbnailer::applyOrientation (Thumbnailer::downscale (image, thumbnailSize), info.orientation);
    else
        result.thumbnail = Thumbnailer::fromSystemCache (file, thumbnailSize); // e.g. HEIC without a preview

    if (fullW > 0 && fullH > 0)
    {
        if (info.orientation >= 5 && info.orientation <= 8)
            std::swap (fullW, fullH);
        result.resolution = juce::String (fullW) + " x " + juce::String (fullH);
    }

    return result;
}

FileScanner::ListResult FileScanner::listDirectory (const juce::File& dir, std::stop_token stop)
{
    ListResult result;

    if (! dir.isDirectory())
    {
        result.error = "This folder doesn't exist anymore.";
        return result;
    }

    std::error_code ec;
    fs::directory_iterator it (toFsPath (dir), ec);
    if (ec)
    {
        result.error = juce::String (ec.message());
        return result;
    }

    for (const fs::directory_iterator end; it != end; it.increment (ec))
    {
        if (ec || stop.stop_requested())
            break;

        std::error_code typeError;
        const auto& entry = *it;
        if (isHiddenName (entry.path()) || ! (entry.is_regular_file (typeError) || entry.is_directory (typeError)))
            continue;

        auto file = toJuceFile (entry.path());
       #if JUCE_WINDOWS
        if (file.isHidden()) // hidden attribute (dot files are handled above)
            continue;
       #endif
        result.entries.push_back (makeEntry (file));
    }

    return result;
}

void FileScanner::walkFiles (const juce::File& root, std::stop_token stop,
                             const std::function<bool (const juce::File&)>& visit)
{
    std::error_code ec;
    fs::recursive_directory_iterator it (toFsPath (root),
                                         fs::directory_options::skip_permission_denied, ec);
    if (ec)
        return;

    for (const fs::recursive_directory_iterator end; it != end; it.increment (ec))
    {
        if (ec || stop.stop_requested())
            return;

        const auto& entry = *it;
        std::error_code typeError;

        if (isHiddenName (entry.path()))
        {
            if (entry.is_directory (typeError))
                it.disable_recursion_pending();
            continue;
        }

        if (entry.is_regular_file (typeError) && ! visit (toJuceFile (entry.path())))
            return;
    }
}

void FileScanner::loadDetailsParallel (const std::vector<FileEntryPtr>& entries, std::stop_token stop,
                                       const std::function<void (const FileEntryPtr&, DetailsResult)>& onLoaded)
{
    if (entries.empty())
        return;

    // Full-size decodes are memory hungry, so cap the number of parallel workers.
    const auto hardware = std::max (1u, std::thread::hardware_concurrency());
    const auto workerCount = std::min<size_t> ({ (size_t) hardware, (size_t) 6, entries.size() });

    std::atomic<size_t> next { 0 };
    std::vector<std::jthread> workers;
    workers.reserve (workerCount);

    for (size_t w = 0; w < workerCount; ++w)
    {
        workers.emplace_back ([&]
        {
            for (auto i = next.fetch_add (1); i < entries.size() && ! stop.stop_requested(); i = next.fetch_add (1))
            {
                const auto& entry = entries[i];
                onLoaded (entry, loadDetails (entry->file, entry->kind));
            }
        });
    }
    // jthreads join here
}

//==============================================================================
void FileScanner::openWithDefaultApp (const juce::File& file)
{
   #if JUCE_LINUX || JUCE_BSD
    // JUCE's startAsProcess() goes through /bin/sh and would *run* executable
    // files, so call xdg-open directly instead.
    xdgOpen (file);
   #else
    file.startAsProcess();
   #endif
}

void FileScanner::revealInFileManager (const juce::File& file)
{
   #if JUCE_LINUX || JUCE_BSD
    // Ask the desktop's file manager to show (and select) the file through the
    // freedesktop FileManager1 D-Bus interface; fall back to opening the folder.
    const auto folder = file.isDirectory() ? file : file.getParentDirectory();
    const auto uri = juce::URL (file).toString (false);

    auto pid = spawn ({ "dbus-send", "--session", "--dest=org.freedesktop.FileManager1", "--type=method_call",
                        "/org/freedesktop/FileManager1", "org.freedesktop.FileManager1.ShowItems",
                        "array:string:" + uri, "string:" });

    if (pid > 0)
        reapInBackground (pid, [folder] { xdgOpen (folder); });
    else
        xdgOpen (folder);
   #else
    file.revealToUser();
   #endif
}
