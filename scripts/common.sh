# SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
# SPDX-License-Identifier: AGPL-3.0-or-later
# Shared helpers for the build scripts. Runs commands inside the juce-dev
# distrobox when called from the host (override the box name with BOX=...).
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."

BOX="${BOX:-juce-dev}"

in_box() {
    if [ -f /run/.containerenv ] || [ -n "${CONTAINER_ID:-}" ]; then
        bash -euo pipefail -c "$1"
    else
        distrobox enter "$BOX" -- bash -euo pipefail -c "cd '$PWD' && $1"
    fi
}
