// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Drives.h"
#include <algorithm>
#include <cctype>
#include <filesystem>

namespace
{
    bool isUnder (const juce::String& path, const juce::String& prefix)
    {
        return path == prefix || path.startsWith (prefix.endsWithChar ('/') ? prefix : prefix + "/");
    }

    /** /proc/mounts escapes whitespace and backslashes as 3-digit octal ("\040"). */
    juce::String unescapeOctal (const juce::String& s)
    {
        if (! s.containsChar ('\\'))
            return s;

        std::string in = s.toStdString(), out;
        for (size_t i = 0; i < in.size(); ++i)
        {
            if (in[i] == '\\' && i + 3 < in.size()
                && std::isdigit ((unsigned char) in[i + 1]) && std::isdigit ((unsigned char) in[i + 2]) && std::isdigit ((unsigned char) in[i + 3]))
            {
                out.push_back ((char) std::stoi (in.substr (i + 1, 3), nullptr, 8));
                i += 3;
            }
            else
            {
                out.push_back (in[i]);
            }
        }
        return juce::String::fromUTF8 (out.data(), (int) out.size());
    }

    /** udev encodes characters in /dev/disk/by-label names as "\x20". */
    juce::String unescapeUdev (const juce::String& s)
    {
        std::string in = s.toStdString(), out;
        for (size_t i = 0; i < in.size(); ++i)
        {
            if (in[i] == '\\' && i + 3 < in.size() && in[i + 1] == 'x'
                && std::isxdigit ((unsigned char) in[i + 2]) && std::isxdigit ((unsigned char) in[i + 3]))
            {
                out.push_back ((char) std::stoi (in.substr (i + 2, 2), nullptr, 16));
                i += 3;
            }
            else
            {
                out.push_back (in[i]);
            }
        }
        return juce::String::fromUTF8 (out.data(), (int) out.size());
    }

    juce::String describe (const juce::File& root)
    {
        auto text = root.getFullPathName();
        const auto total = root.getVolumeTotalSize();
        if (total > 0)
            text << "  -  " << juce::File::descriptionOfSizeInBytes (root.getBytesFreeOnVolume())
                 << " free of " << juce::File::descriptionOfSizeInBytes (total);
        return text;
    }

    DriveInfo makeDrive (const juce::String& label, const juce::File& root)
    {
        return { label, root, root.getFullPathName() };
    }
}

//==============================================================================
std::vector<Drives::MountEntry> Drives::parseMounts (const juce::String& text)
{
    std::vector<MountEntry> mounts;
    for (auto& line : juce::StringArray::fromLines (text))
    {
        juce::StringArray fields;
        fields.addTokens (line, " \t", {});
        fields.removeEmptyStrings();
        if (fields.size() >= 3)
            mounts.push_back ({ unescapeOctal (fields[0]), unescapeOctal (fields[1]), fields[2] });
    }
    return mounts;
}

std::vector<DriveInfo> Drives::drivesFromMounts (const std::vector<MountEntry>& mounts,
                                                 const std::map<juce::String, juce::String>& labels,
                                                 const juce::String& homeDir,
                                                 const std::function<bool (const juce::String&)>& isDirectory)
{
    static const juce::StringArray networkFs { "nfs", "nfs4", "cifs", "smb3", "smbfs", "sshfs", "fuse.sshfs", "fuse.rclone" };
    static const juce::StringArray systemPrefixes { "/proc", "/sys", "/dev", "/run/host", "/run/user", "/boot", "/efi",
                                                    "/etc", "/sysroot", "/usr", "/var/lib", "/var/log", "/var/cache",
                                                    "/var/tmp", "/snap", "/tmp", "/ostree" };

    // The disk holding the home folder (and "/") is the system disk, shown as "Root".
    juce::StringArray systemSources;
    {
        juce::String bestTarget;
        juce::String homeSource;
        for (auto& m : mounts)
        {
            if (m.target == "/" && m.source.startsWith ("/dev/"))
                systemSources.addIfNotAlreadyThere (m.source);
            if (isUnder (homeDir, m.target) && m.target.length() > bestTarget.length())
            {
                bestTarget = m.target;
                homeSource = m.source;
            }
        }
        if (homeSource.startsWith ("/dev/"))
            systemSources.addIfNotAlreadyThere (homeSource);
    }

    // Group candidate mount points by device so every drive is listed once.
    std::map<juce::String, juce::StringArray> targetsBySource;
    std::map<juce::String, bool> isNetwork;

    for (auto& m : mounts)
    {
        const bool network = networkFs.contains (m.fsType);
        const bool block = m.source.startsWith ("/dev/") && ! m.source.startsWith ("/dev/loop") && ! m.source.startsWith ("/dev/zram");

        if ((! block && ! network) || systemSources.contains (m.source) || m.target == "/")
            continue;

        if (m.target.contains ("/.") || std::any_of (systemPrefixes.begin(), systemPrefixes.end(),
                                                     [&] (const juce::String& p) { return isUnder (m.target, p); }))
            continue;

        if (! isDirectory (m.target)) // bind-mounted files
            continue;

        targetsBySource[m.source].addIfNotAlreadyThere (m.target);
        isNetwork[m.source] = network;
    }

    std::vector<DriveInfo> drives;
    for (auto& [source, targets] : targetsBySource)
    {
        // Prefer the conventional user-facing mount locations, then the shortest path.
        auto score = [] (const juce::String& t)
        {
            const bool conventional = isUnder (t, "/media") || isUnder (t, "/run/media") || isUnder (t, "/mnt") || isUnder (t, "/var/mnt");
            return (conventional ? 0 : 100000) + t.length();
        };

        auto target = targets[0];
        for (auto& t : targets)
            if (score (t) < score (target))
                target = t;

        juce::String label;
        if (auto it = labels.find (source); it != labels.end())
            label = it->second;
        if (label.isEmpty())
            label = isNetwork[source] ? source : juce::File (target).getFileName();
        if (label.isEmpty())
            label = target;

        drives.push_back (makeDrive (label, juce::File (target)));
    }

    std::sort (drives.begin(), drives.end(), [] (const DriveInfo& a, const DriveInfo& b)
    {
        return a.label.compareNatural (b.label) < 0;
    });

    drives.insert (drives.begin(), makeDrive ("Root", juce::File ("/")));
    return drives;
}

//==============================================================================
std::vector<DriveInfo> Drives::find()
{
    std::vector<DriveInfo> drives;

   #if JUCE_LINUX || JUCE_BSD
    namespace fs = std::filesystem;

    auto mounts = parseMounts (juce::File ("/proc/self/mounts").loadFileAsString());

    // Resolve /dev/mapper/... and /dev/disk/... links to the real device node.
    auto canonicalDevice = [] (const juce::String& path)
    {
        std::error_code ec;
        auto resolved = fs::canonical (fs::path (path.toStdString()), ec);
        return ec ? path : juce::String (resolved.string());
    };

    for (auto& m : mounts)
        if (m.source.startsWith ("/dev/"))
            m.source = canonicalDevice (m.source);

    std::map<juce::String, juce::String> labels;
    std::error_code ec;
    for (fs::directory_iterator it ("/dev/disk/by-label", ec), end; ! ec && it != end; it.increment (ec))
        labels[canonicalDevice (juce::String (it->path().string()))] = unescapeUdev (juce::String (it->path().filename().string()));

    const auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
    drives = drivesFromMounts (mounts, labels, home, [] (const juce::String& p) { return juce::File (p).isDirectory(); });

   #elif JUCE_MAC
    drives.push_back (makeDrive ("Macintosh HD", juce::File ("/")));
    for (auto& volume : juce::File ("/Volumes").findChildFiles (juce::File::findDirectories, false))
        if (! (volume.isSymbolicLink() && volume.getLinkedTarget() == juce::File ("/"))) // the boot volume link
            drives.push_back (makeDrive (volume.getFileName(), volume));

   #else
    juce::Array<juce::File> roots;
    juce::File::findFileSystemRoots (roots);
    for (auto& root : roots)
    {
        auto label = root.getVolumeLabel();
        auto letter = root.getFullPathName().trimCharactersAtEnd ("\\/");
        drives.push_back (makeDrive (label.isEmpty() ? letter : label + " (" + letter + ")", root));
    }
   #endif

    for (auto& d : drives)
        d.description = describe (d.root);

    return drives;
}

juce::String Drives::mountSignature()
{
   #if JUCE_LINUX || JUCE_BSD
    return juce::String (juce::File ("/proc/self/mounts").loadFileAsString().hashCode64());
   #else
    juce::StringArray roots;
    for (auto& d : find())
        roots.add (d.root.getFullPathName());
    return roots.joinIntoString ("|");
   #endif
}
