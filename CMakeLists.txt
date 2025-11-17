cmake_minimum_required(VERSION 3.16)

project(FileOrganiser VERSION 1.0.0)

add_subdirectory(JUCE)
juce_add_gui_app(FileOrganiser
    PRODUCT_NAME "FileOrganiser"
)
juce_generate_juce_header(FileOrganiser)

target_sources(FileOrganiser PRIVATE
    src/main.cpp
    src/FileHandler.cpp
    src/FileHandler.h
)

target_link_libraries(FileOrganiser PRIVATE Exiv2::exiv2)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
pkg_check_modules(CURL  REQUIRED IMPORTED_TARGET libcurl)
pkg_check_modules(WEBKIT2GTK REQUIRED webkit2gtk-4.0)

find_package(Exiv2 QUIET CONFIG)     # looks for Exiv2Config.cmake

if (NOT TARGET Exiv2::exiv2)
  # Fall back to pkg-config (works great on Fedora/Bazzite)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(EXIV2 REQUIRED IMPORTED_TARGET exiv2)

  # Create a compatible alias so the rest of the CMake stays the same
  add_library(Exiv2::exiv2 INTERFACE IMPORTED)
  target_link_libraries(Exiv2::exiv2 INTERFACE PkgConfig::EXIV2)
endif()

target_include_directories(FileOrganiser PRIVATE
    ${GTK3_INCLUDE_DIRS}
    ${CURL_INCLUDE_DIRS}
    ${WEBKIT2GTK_INCLUDE_DIRS}
)

target_link_directories(FileOrganiser PRIVATE
    ${GTK3_LIBRARY_DIRS}
    ${CURL_LIBRARY_DIRS}
    ${WEBKIT2GTK_LIBRARY_DIRS}
)

target_compile_options(FileOrganiser PRIVATE
    ${GTK3_CFLAGS_OTHER}
    ${CURL_CFLAGS_OTHER}
    ${WEBKIT2GTK_CFLAGS_OTHER}
)

target_link_libraries(FileOrganiser PRIVATE
    Exiv2::exiv2
    ${GTK3_LIBRARIES}
    ${CURL_LIBRARIES}
    ${WEBKIT2GTK_LIBRARIES}
    juce::juce_gui_extra
    juce::juce_gui_basics
    juce::juce_graphics
    juce::juce_events
    juce::juce_data_structures
    juce::juce_core
)
