// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    Metadata
    --------
    Reading and writing image metadata through Exiv2.

    Tags are stored in the standard XMP "dc:subject" bag inside the file itself,
    so they travel with the file and are understood by other tools
    (Lightroom, digiKam, darktable, ...).

    Call Metadata::initialise() once at start-up before using these functions
    from several threads (Exiv2's XMP parser needs one-time initialisation).
*/

#pragma once

#include <juce_core/juce_core.h>
#include "AiDetection.h"

struct ImageMetadata
{
    bool readOk = false;

    // Image properties
    juce::String dimensions, colourProfile, software, dateTaken;

    // Camera / EXIF
    juce::String camera, lens, iso, exposureTime, aperture, focalLength;

    juce::StringArray tags;
    AiAssessment ai;
};

/** The cheap subset of metadata needed while building thumbnails. */
struct ThumbnailInfo
{
    juce::StringArray tags;
    int orientation = 1;               // EXIF orientation (1 = upright)
    int pixelWidth = 0, pixelHeight = 0;
    juce::MemoryBlock embeddedPreview; // largest embedded preview (RAW/TIFF/HEIC...), if requested
};

namespace Metadata
{
    void initialise();

    /** True for files Exiv2 can open (and therefore can hold tags). */
    bool supportsMetadata (const juce::File& file);

    /** Reads everything shown in the details panel, including AI detection. */
    ImageMetadata read (const juce::File& file);

    /** Reads tags, orientation and size; optionally extracts the largest embedded preview. */
    ThumbnailInfo readForThumbnail (const juce::File& file, bool wantEmbeddedPreview);

    /** Tags (XMP dc:subject) of a file; empty when unsupported or untagged. */
    juce::StringArray readTags (const juce::File& file);

    /** Replaces all tags of a file. Duplicates (ignoring case) and blanks are dropped.
        Returns false if the file couldn't be written. */
    bool writeTags (const juce::File& file, const juce::StringArray& tags);

    bool addTag (const juce::File& file, const juce::String& tag);
    bool removeTag (const juce::File& file, const juce::String& tag);

    /** Renames a tag (case-insensitive match). Merges if the new name already exists. */
    bool renameTag (const juce::File& file, const juce::String& oldName, const juce::String& newName);

    /** Normalises a tag list: trims, drops blanks and case-insensitive duplicates. */
    juce::StringArray cleanTags (const juce::StringArray& tags);
}
