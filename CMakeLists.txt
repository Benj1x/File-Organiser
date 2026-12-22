# SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
# SPDX-License-Identifier: AGPL-3.0-or-later
cmake_minimum_required(VERSION 3.22)

project(FileOrganiser VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows builds get their libraries from vcpkg (see vcpkg.json and
# CMakePresets.json). vcpkg ships .pc files, so point pkg-config at them and
# the rest of this file works the same on every platform.
if (DEFINED VCPKG_INSTALLED_DIR AND DEFINED VCPKG_TARGET_TRIPLET)
    set(FILEORGANISER_VCPKG_ROOT "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}")
    set(ENV{PKG_CONFIG_PATH} "${FILEORGANISER_VCPKG_ROOT}/lib/pkgconfig")
    if (NOT PKG_CONFIG_EXECUTABLE)
        find_program(PKG_CONFIG_EXECUTABLE NAMES pkgconf pkg-config
                     PATHS "${VCPKG_INSTALLED_DIR}/${VCPKG_HOST_TRIPLET}/tools/pkgconf" NO_DEFAULT_PATH)
    endif()
endif()

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

add_subdirectory(JUCE)

# -----------------------------------------------------------------------
# Third-party dependencies, collected in one interface target that both the
# app and the tests link against.
#   required: exiv2, lcms2
#   optional: FFmpeg (video/audio thumbnails), poppler-cpp (PDF thumbnails)
# -----------------------------------------------------------------------
add_library(FileOrganiserDeps INTERFACE)

pkg_check_modules(EXIV2 REQUIRED IMPORTED_TARGET exiv2)
pkg_check_modules(LCMS2 REQUIRED IMPORTED_TARGET lcms2)
target_link_libraries(FileOrganiserDeps INTERFACE PkgConfig::EXIV2 PkgConfig::LCMS2 Threads::Threads)

pkg_check_modules(FFMPEG QUIET IMPORTED_TARGET libavformat libavcodec libavutil libswscale)
if (FFMPEG_FOUND)
    target_link_libraries(FileOrganiserDeps INTERFACE PkgConfig::FFMPEG)
    target_compile_definitions(FileOrganiserDeps INTERFACE FILEORGANISER_HAVE_FFMPEG=1)
else()
    message(STATUS "FFmpeg not found: video/audio thumbnails come from the OS thumbnail provider only")
endif()

pkg_check_modules(POPPLER_CPP QUIET IMPORTED_TARGET poppler-cpp)
if (POPPLER_CPP_FOUND)
    target_link_libraries(FileOrganiserDeps INTERFACE PkgConfig::POPPLER_CPP)
    target_compile_definitions(FileOrganiserDeps INTERFACE FILEORGANISER_HAVE_POPPLER=1)
else()
    message(STATUS "poppler-cpp not found: PDF thumbnails come from the OS thumbnail provider only")
endif()

if (WIN32)
    # Shell thumbnails (IShellItemImageFactory)
    target_link_libraries(FileOrganiserDeps INTERFACE ole32 shell32 uuid gdi32)
endif()

# The app doesn't use JUCE's web browser or networking, which avoids
# needing WebKitGTK/libcurl on Linux and WebView2 on Windows.
target_compile_definitions(FileOrganiserDeps INTERFACE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)

# -----------------------------------------------------------------------
# Application
# -----------------------------------------------------------------------
juce_add_gui_app(FileOrganiser
    PRODUCT_NAME "FileOrganiser"
    COMPANY_NAME "FileOrganiser"
    # Generated from packaging/logo.png by scripts/make-icons.py
    ICON_BIG "${CMAKE_SOURCE_DIR}/packaging/icon-512.png"
    ICON_SMALL "${CMAKE_SOURCE_DIR}/packaging/icon-256.png"
)
juce_generate_juce_header(FileOrganiser)

set(FILEORGANISER_CORE_SOURCES
    src/AiDetection.cpp
    src/AiDetection.h
    src/Drives.cpp
    src/Drives.h
    src/FileEntry.h
    src/Metadata.cpp
    src/Metadata.h
    src/PathUtils.cpp
    src/PathUtils.h
    src/SearchQuery.cpp
    src/SearchQuery.h
    src/Thumbnailer.cpp
    src/Thumbnailer.h
)

target_sources(FileOrganiser PRIVATE
    ${FILEORGANISER_CORE_SOURCES}
    src/AppLookAndFeel.h
    src/BorderlessLookAndFeel.h
    src/ColoursPalette.h
    src/DetailsPanel.cpp
    src/DetailsPanel.h
    src/FileCard.cpp
    src/FileCard.h
    src/FileScanner.cpp
    src/FileScanner.h
    src/Main.cpp
    src/MainComponent.cpp
    src/MainComponent.h
    src/NavItem.cpp
    src/NavItem.h
    src/Sidebar.cpp
    src/Sidebar.h
    src/TagComponents.h
    src/TagManager.cpp
    src/TagManager.h
    src/TagMenu.cpp
    src/TagMenu.h
    src/TopToolbar.cpp
    src/TopToolbar.h
)

juce_add_binary_data(Assets SOURCES assets/folder.svg packaging/icon-256.png)

target_link_libraries(FileOrganiser PRIVATE
    Assets
    FileOrganiserDeps
    juce::juce_cryptography
    juce::juce_gui_extra
    juce::juce_gui_basics
    juce::juce_graphics
    juce::juce_events
    juce::juce_data_structures
    juce::juce_core
    juce::juce_recommended_config_flags
)

if (MSVC)
    # Sources contain UTF-8 string literals.
    target_compile_options(FileOrganiserDeps INTERFACE /utf-8)
endif()

# -----------------------------------------------------------------------
# Installation / packaging
# JUCE adds install rules of its own, so always install the FileOrganiser component:
#   Linux:   cmake --install build-release --component FileOrganiser --prefix /usr
#            (installs the binary, a .desktop entry and the icon)
#   Windows: cmake --install build-windows --config Release --component FileOrganiser --prefix dist/FileOrganiser
#            (installs the .exe next to the DLLs it needs)
# See scripts/build-linux.sh, scripts/build-windows.ps1 and .github/workflows/build.yml.
# -----------------------------------------------------------------------
include(GNUInstallDirs)

if (WIN32)
    install(TARGETS FileOrganiser RUNTIME DESTINATION . COMPONENT FileOrganiser)
    # The vcpkg DLLs (exiv2, lcms2, poppler and their dependencies) and the MSVC runtime.
    if (FILEORGANISER_VCPKG_ROOT)
        install(DIRECTORY "${FILEORGANISER_VCPKG_ROOT}/bin/" DESTINATION . COMPONENT FileOrganiser
                FILES_MATCHING PATTERN "*.dll")
    endif()
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_COMPONENT FileOrganiser)
    include(InstallRequiredSystemLibraries)
    install(FILES License README.md DESTINATION . COMPONENT FileOrganiser)
    # License notices of every bundled vcpkg library (licenses/<library>.txt).
    if (FILEORGANISER_VCPKG_ROOT)
        install(CODE "
            file(GLOB notices \"${FILEORGANISER_VCPKG_ROOT}/share/*/copyright\")
            file(MAKE_DIRECTORY \"\${CMAKE_INSTALL_PREFIX}/licenses\")
            foreach (notice IN LISTS notices)
                get_filename_component(dir \"\${notice}\" DIRECTORY)
                get_filename_component(library \"\${dir}\" NAME)
                file(COPY_FILE \"\${notice}\" \"\${CMAKE_INSTALL_PREFIX}/licenses/\${library}.txt\" ONLY_IF_DIFFERENT)
            endforeach()
        " COMPONENT FileOrganiser)
    endif()
elseif (UNIX AND NOT APPLE)
    install(TARGETS FileOrganiser RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT FileOrganiser)
    install(FILES packaging/linux/fileorganiser.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
            COMPONENT FileOrganiser)
    foreach (size 16 24 32 48 64 128 256 512)
        install(FILES packaging/linux/icons/${size}.png
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
                RENAME fileorganiser.png COMPONENT FileOrganiser)
    endforeach()
endif()

# -----------------------------------------------------------------------
# Unit tests (search syntax, fuzzy matching, tag storage, AI detection,
# thumbnails, drive detection). Not built when cross-compiling.
#   cmake --build build --target FileOrganiserTests
#   ctest --test-dir build --output-on-failure
# -----------------------------------------------------------------------
option(FILEORGANISER_BUILD_TESTS "Build the FileOrganiser unit tests" ON)

if (FILEORGANISER_BUILD_TESTS AND NOT CMAKE_CROSSCOMPILING)
    enable_testing()

    juce_add_console_app(FileOrganiserTests PRODUCT_NAME "FileOrganiserTests")
    target_sources(FileOrganiserTests PRIVATE tests/Tests.cpp ${FILEORGANISER_CORE_SOURCES})
    target_include_directories(FileOrganiserTests PRIVATE src)
    target_link_libraries(FileOrganiserTests PRIVATE
        FileOrganiserDeps
        juce::juce_cryptography
        juce::juce_gui_basics
        juce::juce_graphics
        juce::juce_core
    )

    add_test(NAME FileOrganiserTests COMMAND FileOrganiserTests)
endif()
