cmake_minimum_required(VERSION 3.16)
project(FileOrganiser VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)

add_subdirectory(JUCE)

juce_add_gui_app(FileOrganiser
    PRODUCT_NAME "FileOrganiser"
)
juce_generate_juce_header(FileOrganiser)

target_sources(FileOrganiser PRIVATE
    src/ColoursPalette.h
    src/DetailsPanel.h
    src/FileCard.h
    src/FileCard.cpp
    src/Main.cpp
    src/MainComponent.cpp
    src/MainComponent.h
    src/NavItem.cpp
    src/NavItem.h
    src/TopToolbar.cpp
    src/TopToolbar.h
    src/FileHandler.cpp
    src/FileHandler.h
    src/BorderlessLookAndFeel.h
    src/mainExif.cpp
    src/mainExif.h
    src/TagComponents.h
    # src/ffmpeg_meta.cpp
    # src/ffmpeg_meta.h
)

juce_add_binary_data(Assets SOURCES assets/folder.svg)
target_link_libraries(FileOrganiser PRIVATE Assets)

# -----------------------------------------------------------------------
# Platform‑specific dependencies
# -----------------------------------------------------------------------

if (WIN32)

    # Path to MinGW/FFmpeg sysroot; adjust to match where you unpacked it
    set(MSYS2_PREFIX ${CMAKE_SOURCE_DIR}/include/mingw64)

    target_include_directories(FileOrganiser PRIVATE ${MSYS2_PREFIX}/include)
    target_link_directories  (FileOrganiser PRIVATE ${MSYS2_PREFIX}/lib)

    # Link against MinGW FFmpeg import libraries by name
    target_link_libraries(FileOrganiser PRIVATE
        avformat
        avcodec
        avutil
        swscale
    )

    # TODO: find and link MinGW builds of Exiv2 and lcms2 here, e.g.:
    # find_library(EXIV2_LIB exiv2 PATHS ${MSYS2_PREFIX}/lib NO_DEFAULT_PATH)
    # target_link_libraries(FileOrganiser PRIVATE ${EXIV2_LIB})
    # find_library(LCMS2_LIB lcms2 PATHS ${MSYS2_PREFIX}/lib NO_DEFAULT_PATH)
    # target_link_libraries(FileOrganiser PRIVATE ${LCMS2_LIB})

else()

    # Non‑Windows builds use pkg‑config for third‑party deps

    # Exiv2
    find_package(Exiv2 QUIET CONFIG)
    if(Exiv2_FOUND)
        if(TARGET Exiv2::exiv2)
            target_link_libraries(FileOrganiser PRIVATE Exiv2::exiv2)
        elseif(TARGET Exiv2::exiv2lib)
            target_link_libraries(FileOrganiser PRIVATE Exiv2::exiv2lib)
        else()
            message(FATAL_ERROR "Exiv2 found, but expected imported target missing.")
        endif()
    else()
        pkg_check_modules(EXIV2 REQUIRED exiv2)
        target_include_directories(FileOrganiser PRIVATE ${EXIV2_INCLUDE_DIRS})
        target_link_libraries(FileOrganiser PRIVATE ${EXIV2_LIBRARIES})
    endif()

    # lcms2
    pkg_check_modules(LCMS2 REQUIRED lcms2)
    target_include_directories(FileOrganiser PRIVATE ${LCMS2_INCLUDE_DIRS})
    target_link_libraries(FileOrganiser PRIVATE ${LCMS2_LIBRARIES})

    # FFmpeg
    pkg_check_modules(AVFORMAT REQUIRED libavformat)
    pkg_check_modules(AVCODEC  REQUIRED libavcodec)
    pkg_check_modules(AVUTIL   REQUIRED libavutil)
    pkg_check_modules(SWSCALE  REQUIRED libswscale)

    # GTK / WebKit / CURL
    pkg_check_modules(GTK3       REQUIRED gtk+-3.0)
    pkg_check_modules(CURL       REQUIRED libcurl)
    pkg_check_modules(WEBKIT2GTK REQUIRED webkit2gtk-4.0)

    target_include_directories(FileOrganiser PRIVATE
        ${AVFORMAT_INCLUDE_DIRS}
        ${AVCODEC_INCLUDE_DIRS}
        ${AVUTIL_INCLUDE_DIRS}
        ${SWSCALE_INCLUDE_DIRS}
        ${LCMS2_INCLUDE_DIRS}
        ${GTK3_INCLUDE_DIRS}
        ${CURL_INCLUDE_DIRS}
        ${WEBKIT2GTK_INCLUDE_DIRS}
    )

    target_link_libraries(FileOrganiser PRIVATE
        ${AVFORMAT_LIBRARIES}
        ${AVCODEC_LIBRARIES}
        ${AVUTIL_LIBRARIES}
        ${SWSCALE_LIBRARIES}
        ${LCMS2_LIBRARIES}
        ${GTK3_LIBRARIES}
        ${CURL_LIBRARIES}
        ${WEBKIT2GTK_LIBRARIES}
    )

endif()

# -----------------------------------------------------------------------
# Always link JUCE modules
# -----------------------------------------------------------------------
target_link_libraries(FileOrganiser PRIVATE
    juce::juce_gui_extra
    juce::juce_gui_basics
    juce::juce_graphics
    juce::juce_events
    juce::juce_data_structures
    juce::juce_core
)
