#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
# SPDX-License-Identifier: AGPL-3.0-or-later
# Release build for Linux (e.g. Bazzite / Fedora Atomic).
#
# Builds inside the juce-dev distrobox, installs into the container's /usr
# and exports the app to the host, so FileOrganiser shows up in
# the desktop's application menu and runs with the container's libraries.
#
#   scripts/build-linux.sh             build, install and export
#   scripts/build-linux.sh --no-export build and install only
source "$(dirname "$0")/common.sh"

in_box '
    cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DFILEORGANISER_BUILD_TESTS=OFF
    cmake --build build-release -j"$(nproc)"
    # /usr, not /usr/local: distrobox mounts the host icons read-only over /usr/local/share/icons
    sudo cmake --install build-release --component FileOrganiser --prefix /usr
'

if [ "${1:-}" != "--no-export" ]; then
    in_box 'distrobox-export --app FileOrganiser'
    echo
    echo "FileOrganiser is now in your application menu."
    echo "To remove it from the host again: distrobox enter $BOX -- distrobox-export --app FileOrganiser --delete"
fi
