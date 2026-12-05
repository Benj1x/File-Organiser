// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    Thumbnailer
    -----------
    Produces preview images for files that aren't plain images. Sources, in
    the order FileScanner tries them:

      1. The OS thumbnail provider:
           Linux   - the freedesktop shared cache (~/.cache/thumbnails), where
                     the file manager keeps previews of PDFs, office documents,
                     videos etc. Stale entries are ignored.
           Windows - Explorer's thumbnail providers (IShellItemImageFactory).
      2. Built-in generators:
           video  - a frame ~10% into the clip (FFmpeg, if available)
           audio  - embedded cover art (FFmpeg, if available)
           PDF    - first page (Poppler, when built with poppler-cpp)
           text   - the first lines of text/code files
           SVG    - rendered vector image
      3. Nothing; the card then draws a generic placeholder.

    Text and SVG previews must be drawn on the message thread, so the
    background step only reads the source (see Deferred) and
    renderDeferred() turns it into an image later.
*/

#pragma once

#include "FileEntry.h"

namespace Thumbnailer
{
    /** Source for previews that have to be rendered on the message thread. */
    struct Deferred
    {
        enum class Type { None, Text, Svg };
        Type type = Type::None;
        juce::String content;
    };

    struct Result
    {
        juce::Image image;
        Deferred deferred;
    };

    /** Background-thread part: everything except text/SVG rendering. */
    Result create (const juce::File& file, int maxSize);

    /** Message-thread part: renders a text or SVG preview. */
    juce::Image renderDeferred (const Deferred& deferred, int maxSize);

    /** Name of the file's entry in the freedesktop thumbnail cache: md5(file URI) + ".png". */
    juce::String systemCacheFileName (const juce::File& file);

    /** The OS thumbnail: freedesktop cache on Linux, Explorer's providers on Windows. */
    juce::Image fromSystemCache (const juce::File& file, int maxSize);

    /** A video frame, or the cover art of an audio file. */
    juce::Image fromMedia (const juce::File& file, int maxSize);

    /** The first page of a PDF (needs Poppler). */
    juce::Image fromPdf (const juce::File& file, int maxSize);

    bool isPdfSupported();

    /** Rotates/flips an image according to an EXIF orientation value (1-8). */
    juce::Image applyOrientation (const juce::Image& image, int orientation);

    /** Scales an image down so its longest side is at most maxSize. */
    juce::Image downscale (const juce::Image& image, int maxSize);
}
