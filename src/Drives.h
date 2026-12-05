// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    Drives
    ------
    Finds the drives to list in the sidebar.

      Linux   - parses /proc/self/mounts: block devices (internal disks, USB
                sticks, SD cards) and network shares. System mounts, snaps,
                container plumbing (/run/host...) and bind-mounted files are
                skipped, every device is listed once, and names come from the
                filesystem label (/dev/disk/by-label). The disk holding the
                home folder is represented by the "Root" entry.
      macOS   - "/" plus the volumes in /Volumes.
      Windows - the drive letters.
*/

#pragma once

#include <juce_core/juce_core.h>
#include <functional>
#include <map>
#include <vector>

struct DriveInfo
{
    juce::String label;
    juce::File root;
    juce::String description; // path and free space, used as tooltip
};

namespace Drives
{
    std::vector<DriveInfo> find();

    /** Cheap fingerprint of the mounted drives; changes when something is (un)mounted. */
    juce::String mountSignature();

    //==========================================================================
    // Exposed for unit tests

    struct MountEntry
    {
        juce::String source, target, fsType;
    };

    /** Parses /proc/mounts-style text, decoding escapes such as "\040" (space). */
    std::vector<MountEntry> parseMounts (const juce::String& text);

    /** Picks the user-visible drives from a mount table. `labels` maps a device
        path to its filesystem label, `homeDir` identifies the system disk and
        `isDirectory` checks mount targets (bind-mounted files are skipped). */
    std::vector<DriveInfo> drivesFromMounts (const std::vector<MountEntry>& mounts,
                                             const std::map<juce::String, juce::String>& labels,
                                             const juce::String& homeDir,
                                             const std::function<bool (const juce::String&)>& isDirectory);
}
