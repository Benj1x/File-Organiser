// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    SearchQuery
    -----------
    Parses the text typed into the search field and decides whether a file
    matches it. Supported syntax (terms are combined with AND):

        beach                 filename contains "beach" (typo tolerant, see Fuzzy)
        "summer trip"         filename contains the exact phrase
        tag:holiday           file has the tag "holiday"
        tags:holiday,family   file has every listed tag
        tag:"new york"        quoted values may contain spaces
        type:image            image | video | folder | other
        ext:jpg               file extension (comma separated list allowed)
        size:>10mb            size comparisons: > >= < <= (plain value means >=)
        after:2024-01-01      modified on/after a date (YYYY, YYYY-MM or YYYY-MM-DD)
        before:2024-06        modified before a date
        modified:>2024-01-01  same as after:/before: using a comparison

    Unknown "key:value" pairs are treated as ordinary filename text.
*/

#pragma once

#include "FileEntry.h"
#include <optional>

namespace Fuzzy
{
    /** Smallest edit distance between `pattern` and any substring of `text`
        (case-insensitive). 0 means the pattern occurs verbatim. */
    int bestSubstringDistance (const juce::String& pattern, const juce::String& text);

    /** Number of typos tolerated for a search word of the given length. */
    int allowedTypos (int patternLength);

    /** True when `word` appears in `text`, allowing a few typos for longer words. */
    bool matches (const juce::String& word, const juce::String& text);
}

class SearchQuery
{
public:
    enum class Compare { AtLeast, AtMost };

    static SearchQuery parse (const juce::String& text);

    bool isEmpty() const;
    bool hasTagTerms() const { return ! tagTerms.isEmpty(); }
    bool matches (const FileFacts& file) const;

    const juce::StringArray& getTextTerms() const { return textTerms; }
    const juce::StringArray& getTagTerms() const  { return tagTerms; }

    /** Parses sizes such as "10mb", "1.5 GB" or "500" (bytes). */
    static std::optional<juce::int64> parseSize (const juce::String& text);

    /** Parses YYYY, YYYY-MM or YYYY-MM-DD (local time). When `endOfPeriod` is
        true the returned time is the first instant *after* the period. */
    static std::optional<juce::Time> parseDate (const juce::String& text, bool endOfPeriod);

private:
    struct SizeFilter { Compare compare; juce::int64 bytes; };

    void addTerm (const juce::String& token);

    juce::StringArray textTerms;
    juce::StringArray phraseTerms;
    juce::StringArray tagTerms;
    juce::StringArray extensions;
    juce::Array<FileKind> kinds;
    std::vector<SizeFilter> sizeFilters;
    std::optional<juce::Time> modifiedFrom, modifiedBefore;
};
