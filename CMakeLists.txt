cmake_minimum_required(VERSION 3.16)

project(FileOrganiser VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---- JUCE app target ----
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

# ---- Exiv2 (modern first, fallback to pkg-config) ----
find_package(Exiv2 QUIET CONFIG)

if(NOT Exiv2_FOUND)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(EXIV2 REQUIRED exiv2)
endif()

if(Exiv2_FOUND)
  if(TARGET Exiv2::exiv2)
    target_link_libraries(FileOrganiser PRIVATE Exiv2::exiv2)
  elseif(TARGET Exiv2::exiv2lib)
    target_link_libraries(FileOrganiser PRIVATE Exiv2::exiv2lib)
  else()
    message(FATAL_ERROR "Exiv2 found, but expected imported target missing.")
  endif()
else()
  target_include_directories(FileOrganiser PRIVATE ${EXIV2_INCLUDE_DIRS})
  target_link_libraries(FileOrganiser PRIVATE ${EXIV2_LIBRARIES})
endif()

# ---- GTK/WebKit/CURL via pkg-config (for JUCE WebBrowserComponent, etc.) ----
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
pkg_check_modules(CURL  REQUIRED IMPORTED_TARGET libcurl)
pkg_check_modules(WEBKIT2GTK REQUIRED IMPORTED_TARGET webkit2gtk-4.0)

# Link imported targets (this carries include dirs & libs automatically)
target_link_libraries(FileOrganiser PRIVATE
    PkgConfig::GTK3
    PkgConfig::CURL
    PkgConfig::WEBKIT2GTK
    juce::juce_gui_extra
    juce::juce_gui_basics
    juce::juce_graphics
    juce::juce_events
    juce::juce_data_structures
    juce::juce_core
)
