# FileOrganiser

FileOrganiser is intended to be a cross-platform desktop file organisation tool built with **C++** and **JUCE**.

The project is inspired by the YouTube video
[I'm a Mess, so I'm Making My Own File Organizer [TagStudio]](https://www.youtube.com/watch?v=wTQeMkYRMcw).

Instead of focusing only on traditional folder structures, visual file cards, or separate sidecar files, FileOrganiser is built around the idea of using **file metadata** to make files easier to search, organise, and understand.

## License
Copyright (C) 2025-2026 Benjamin Høj

FileOrganiser is licensed under the **GNU Affero General Public License v3.0 or later** (AGPL-3.0-or-later). See [`License`](License) for the full text. Every source file carries an `SPDX-License-Identifier: AGPL-3.0-or-later` header.

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

This choice follows from the dependencies: JUCE 8 is available under AGPLv3 (or a commercial license), and Exiv2 and Poppler are GPL-licensed. All of them can be combined with AGPLv3. Poppler's xpdf-derived code is "GPLv2 only or GPLv3 only", so FileOrganiser could not be GPL-2.0-only. If the project later uses a commercial JUCE license, the license may be reviewed again.

Builds distributed as binaries (for example the Windows zip) must be accompanied by the corresponding source code. This public repository provides it.

## Quick menu

* [Project idea](#fileOrganiser)
* [License](#license)
* [Third-party notices](#Third-party-notices)
* [Setup](#setup)
  * [Create development container](#create-development-container)
  * [Install dependencies](#install-dependencies)
  * [Development build (Linux)](#development-build-linux)
  * [Install on Bazzite / Fedora Atomic](#install-on-bazzite--fedora-atomic-or-any-distrobox-setup)
  * [Windows build](#windows-build)

* [Features](#features)
  * [File browsing](#file-browsing)
  * [Search](#search)
  * [Metadata](#metadata)
  * [User interface](#user-interface)
  * [Final refactor](#final-refactor)
* [Usage](#usage)
  * [Browsing](#browsing)
  * [Search](#search-1)
  * [Tags](#tags)
  * [AI detection](#ai-detection)
  * [Keyboard shortcuts](#keyboard-shortcuts)
* [App icon](#app-icon)
* [Tests](#tests)
* [Project structure](#project-structure)
# Third-party-notices
FileOrganiser uses the following third-party software:

| Library | Used for | License |
| --- | --- | --- |
| [JUCE](https://juce.com) | GUI framework | AGPLv3 / commercial |
| [Exiv2](https://exiv2.org) | Reading/writing metadata and tags | GPL-2.0-or-later |
| [Little CMS (lcms2)](https://www.littlecms.com) | Colour profile names | MIT |
| [Poppler](https://poppler.freedesktop.org) (optional) | PDF thumbnails | GPL-2.0-only or GPL-3.0-only (parts GPL-2.0-or-later, LGPL) |
| [FFmpeg](https://ffmpeg.org) (optional, Linux) | Video frames and cover art | LGPL-2.1-or-later, or GPL when built with GPL parts (Fedora's ffmpeg-free: GPL-3.0-or-later) |

On Linux these come from the distribution's packages. The Windows build bundles them together with their own dependencies (FreeType, libjpeg-turbo, libpng, libtiff, OpenJPEG, expat, zlib, brotli, inih, Boost and others) from vcpkg; their license notices are included in the `licenses` folder of the Windows zip.

## Setup

The Linux development environment is documented in [`setup.txt`](setup.txt).
The project is currently developed using **Distrobox** with a Fedora container.

### Create development container

```bash
distrobox create -n juce-dev -i fedora:latest
distrobox enter juce-dev
```

### Install dependencies

Inside the Distrobox container:

```bash
sudo dnf -y install \
  gcc-c++ cmake git ninja-build pkgconfig \
  alsa-lib-devel freetype-devel \
  libX11-devel libXext-devel libXrandr-devel libXinerama-devel \
  libXcursor-devel libXcomposite-devel mesa-libGL-devel \
  libatomic exiv2-devel lcms2-devel poppler-cpp-devel
```

Optional, for video frames and music cover art in thumbnails:

```bash
sudo dnf install \
  libavformat-free-devel \
  libavcodec-free-devel \
  libavutil-free-devel \
  libswscale-free-devel
```

`exiv2` and `lcms2` are required. FFmpeg and `poppler-cpp` are optional: without them, video and PDF thumbnails only come from the system thumbnail cache. CMake prints which optional parts it found.

### Development build (Linux)

Inside the Distrobox container:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j"$(nproc)"
./build/FileOrganiser_artefacts/Debug/FileOrganiser [folder]
```

For a clean build, delete `build` first.

### Install on Bazzite / Fedora Atomic (or any distrobox setup)

From the host or inside the container:

```bash
scripts/build-linux.sh
```

This makes a Release build in the container, installs it into the container's `/usr`, and uses `distrobox-export` to add **FileOrganiser (on juce-dev)** to the host's application menu. The app keeps running inside the container, so it uses the container's libraries and nothing has to be layered onto the host. Run the script again after pulling changes to update. To remove the menu entry:

```bash
distrobox enter juce-dev -- distrobox-export --app FileOrganiser --delete
```

On a regular (non-atomic) distribution you can install directly with `cmake --install build-release --component FileOrganiser --prefix /usr/local`.

### Windows build

JUCE 8 doesn't support MinGW or cross-compiling from Linux, so the Windows version is built with Visual Studio. The libraries come from [vcpkg](https://vcpkg.io), listed in [`vcpkg.json`](vcpkg.json).

**Automatic (GitHub Actions):** every push to `main` builds Windows on GitHub ([`.github/workflows/build.yml`](.github/workflows/build.yml)). Download the result from the repository's **Actions** tab: open a run and download the **FileOrganiser-windows-x64** artifact. You can also start a build by hand with **Run workflow**.

**On a Windows PC:**

1. Install Visual Studio 2022 or newer with the *Desktop development with C++* workload.
2. Install vcpkg and set `VCPKG_ROOT`:
   ```powershell
   git clone https://github.com/microsoft/vcpkg C:\vcpkg
   C:\vcpkg\bootstrap-vcpkg.bat
   setx VCPKG_ROOT C:\vcpkg
   ```
3. Clone this repository with its submodule (`git submodule update --init`), open a new *Developer PowerShell for VS* and run:
   ```powershell
   scripts\build-windows.ps1
   ```

The output is `dist\FileOrganiser-windows-x64\FileOrganiser.exe`, plus a zip to share. The first build compiles the libraries through vcpkg and takes a while; later builds reuse them.

On Windows, thumbnails for videos, PDFs and other files come from Explorer's thumbnail providers (the same previews Explorer shows), and Poppler renders PDFs when Explorer has no preview. Linux-only features are the freedesktop thumbnail cache and the D-Bus "reveal in file manager".


## Features

This checklist tracks both implemented and planned features.

### Progress 
30/30 features done

### File browsing

* [x] Browse files and folders from a selected directory
* [x] Display files in a visual interface
* [x] Navigate between folders
* [x] Show the current path using breadcrumbs
* [x] Improve breadcrumb updates in all navigation cases

### Search

* [x] Search visible files by filename
* [x] Support `tag:` and `tags:` search syntax
* [x] Search tags recursively through subdirectories
* [x] Combine filename and tag search
* [x] Add advanced filters for file type, date, size, and metadata
* [x] Add fuzzy search for partial or misspelled queries

### Metadata

* [x] Read file metadata for tag-based searching
* [x] Improve EXIF and metadata extraction
* [x] Display relevant metadata in the UI
* [x] Allow editing custom tags inside the app
* [x] Save tag metadata in a reliable local format
* [x] Detect whether an image may have been generated by AI using metadata standards such as C2PA where available

### User interface

The UI was designed with help from Figma AI Designer, allowing the project to focus more on metadata functionality while still having a colourful and polished interface.

* [x] Sidebar navigation
* [x] Top toolbar with search and sorting controls
* [x] Scrollable file layout
* [x] Improved thumbnail previews
* [x] Better empty-state and loading-state UI
* [x] Add a dedicated metadata/details panel
* [x] Fix scaling issues
* [x] Add a tag management view

### Final refactor

Before the project is considered finished, the codebase will go through a final cleanup pass.

* [x] Clean up code
* [x] Improve naming and structure
* [x] Simplify metadata and search logic
* [x] Test core workflows
* [x] Update documentation

## Usage

### Browsing

* Click a folder to open it, click a file to show its details, double-click a file to open it in its default application.
* Use the breadcrumbs, the **↑** button, the sidebar or the keyboard to move around. The sidebar's **Drives** section lists every mounted drive by its label (internal disks, USB sticks, network shares), shows free space on hover, and updates when a drive is mounted or unmounted. When the path is too long for the toolbar, the start of it collapses into **…** (click it to jump there).
* Folders load in the background: the grid appears straight away and thumbnails fill in as they are decoded. Large photos are downscaled, rotated according to their EXIF orientation, and RAW/TIFF/HEIC files show their embedded preview.
* Other files get thumbnails too. The app first reuses the thumbnails your file manager has already saved (the shared freedesktop cache in `~/.cache/thumbnails`, Linux only), then makes its own: a frame from videos (FFmpeg), cover art for music, the first page of PDFs (Poppler), the first lines of text and code files, and rendered SVGs. Files without any preview show an icon with their extension.
* Hidden files and folders (names starting with `.`) are not shown.

### Search

Type in the search field. Terms are combined, so every term has to match.

| Syntax | Meaning |
| --- | --- |
| `beach` | Filename contains "beach". Words of 4+ letters tolerate small typos (`vacaton` finds `vacation.jpg`) |
| `"summer trip"` | Filename contains the exact phrase |
| `tag:holiday` | Files tagged "holiday" (case-insensitive). **Searches all subfolders** |
| `tags:holiday,family` | Files with all of the listed tags |
| `tag:"new york"` / `tag:hol*` | Quoted tags with spaces / tag prefix |
| `type:image` | `image`, `video`, `folder` or `other` |
| `ext:jpg,png` | File extension |
| `size:>10mb`, `size:<500kb` | File size (`b`, `kb`, `mb`, `gb`, `tb`) |
| `after:2024-01-01`, `before:2024-06`, `modified:2023` | Last modified date (`YYYY`, `YYYY-MM` or `YYYY-MM-DD`) |

Example: `beach tag:holiday after:2024` finds photos named "beach" tagged "holiday" from 2024 or later, anywhere below the current folder.

Searches without a `tag:` term only filter the current folder. Tag searches stop after 2000 results.

### Tags

* Tags are stored inside the file in the standard XMP `dc:subject` field, the same field Lightroom, digiKam and darktable use, so they move with the file.
* Add tags with **+ Add** in the details panel. Click a tag to remove it.
* The **Tags** button opens the tag manager. It lists every tag in the current folder and its subfolders, with how many files use each one. From there you can show the files with a tag, rename a tag, or remove it from all of its files.
* Tags can only be written to formats Exiv2 can write (JPEG, PNG, TIFF, WebP, most RAW formats, ...). The details panel says so when a file can't hold tags.

### AI detection

The details panel checks the image's metadata for signs that it was generated or edited with AI:

* C2PA / Content Credentials manifests, and the IPTC digital source type they declare (`trainedAlgorithmicMedia`, `compositeWithTrainedAlgorithmicMedia`)
* The IPTC Extension XMP field `DigitalSourceType`
* Generation parameters embedded by Stable Diffusion front-ends (Automatic1111, ComfyUI, InvokeAI)
* Known generators named in software/creator-tool fields (Midjourney, DALL·E, Adobe Firefly, ...)

This only reads metadata. C2PA signatures are **not** verified, and missing metadata doesn't prove an image isn't AI generated.

### Keyboard shortcuts

| Key | Action |
| --- | --- |
| `Backspace` / `Alt + ↑` | Go to parent folder |
| `Ctrl + F` (`Cmd + F` on macOS) | Focus the search field |
| `Enter` in search | Search now (skip the short typing delay) |
| `Esc` | Clear the search / close the details panel |
| `F5` | Reload the current folder |

## App icon

The logo lives in [`packaging/logo.png`](packaging/logo.png). The icons used by the build (window and taskbar icon, Windows `.exe` icon, Linux icon theme sizes) are generated from it. After replacing the logo, regenerate them (needs Pillow, `pip install pillow`):

```bash
python3 scripts/make-icons.py
```

## Tests

The non-GUI core (search syntax, fuzzy matching, tag storage, AI detection and thumbnail generation) has unit tests. Build and run them inside the Distrobox container:

```bash
cmake --build build --target FileOrganiserTests
ctest --test-dir build --output-on-failure
```

The tag storage tests write a temporary JPEG, edit its tags through Exiv2 and read them back. To also test video frame extraction, point `FO_TEST_VIDEO` at a video file: `FO_TEST_VIDEO=~/Videos/clip.mp4 ctest --test-dir build`. Turn the test target off with `-DFILEORGANISER_BUILD_TESTS=OFF`.

## Project structure

| File | Responsibility |
| --- | --- |
| `src/Main.cpp` | Application start-up and main window |
| `src/MainComponent.*` | Main view: sidebar, grid, search and background loading |
| `src/TopToolbar.*` | Breadcrumbs, search field, sort selector, Tags button |
| `src/Sidebar.*`, `src/Drives.*` | Sidebar navigation and drive detection |
| `src/FileCard.*` | One tile in the file grid |
| `src/DetailsPanel.*` | Side panel with preview, tags and metadata |
| `src/TagManager.*` | Tag manager dialog |
| `src/NavItem.*`, `src/TagComponents.h`, `src/BorderlessLookAndFeel.h`, `src/AppLookAndFeel.h`, `src/ColoursPalette.h` | Small widgets and styling (AppLookAndFeel themes menus, tooltips, scrollbars and dialogs app-wide) |
| `src/FileEntry.h` | Data describing a file in the grid |
| `src/FileScanner.*` | Directory listing, recursive walking, loading thumbnails, opening/revealing files |
| `src/Thumbnailer.*` | Thumbnails for non-image files: system cache, video/audio (FFmpeg), PDF (Poppler), text, SVG |
| `src/SearchQuery.*` | Search syntax parser, filters and fuzzy matching |
| `src/Metadata.*` | Exiv2 metadata reading and XMP tag storage |
| `src/AiDetection.*` | C2PA / AI metadata detection |
| `src/PathUtils.*` | Passing file paths to Exiv2/Poppler safely on Windows |
| `tests/Tests.cpp` | Unit tests |
| `packaging/`, `scripts/`, `vcpkg.json`, `CMakePresets.json`, `.github/workflows/` | Logo and icons, desktop entry, build scripts and Windows CI |
