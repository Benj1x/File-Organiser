// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "SearchQuery.h"
#include <algorithm>

namespace
{
    std::u32string toLowerU32 (const juce::String& s)
    {
        std::u32string out;
        out.reserve ((size_t) s.length());
        for (auto c : s.toLowerCase())
            out.push_back ((char32_t) c);
        return out;
    }

    // Splits on whitespace, but keeps "quoted parts" (including the quotes) together.
    juce::StringArray tokenize (const juce::String& text)
    {
        juce::StringArray tokens;
        juce::String current;
        bool inQuotes = false;

        for (auto c : text)
        {
            if (c == '"')
                inQuotes = ! inQuotes;

            if (! inQuotes && juce::CharacterFunctions::isWhitespace (c))
            {
                if (current.isNotEmpty())
                    tokens.add (current);
                current.clear();
                continue;
            }

            current += c;
        }

        if (current.isNotEmpty())
            tokens.add (current);

        return tokens;
    }

    juce::String unquote (const juce::String& s)
    {
        auto t = s.trim();
        return t.startsWithChar ('"') ? t.unquoted().trim() : t;
    }

    juce::StringArray splitList (const juce::String& value)
    {
        juce::StringArray parts;
        parts.addTokens (value, ",", "\"");
        for (auto& p : parts)
            p = unquote (p);
        parts.removeEmptyStrings();
        return parts;
    }

    // Strips a leading comparison operator and returns it ("" when none).
    juce::String takeComparison (juce::String& value)
    {
        for (auto op : { ">=", "<=", ">", "<", "=" })
        {
            if (value.startsWith (op))
            {
                value = value.substring ((int) strlen (op)).trim();
                return op;
            }
        }
        return {};
    }

    std::optional<FileKind> parseKind (const juce::String& word)
    {
        auto w = word.toLowerCase();
        if (w == "image" || w == "images" || w == "photo" || w == "photos" || w == "picture" || w == "pictures")
            return FileKind::Image;
        if (w == "video" || w == "videos" || w == "movie" || w == "movies")
            return FileKind::Video;
        if (w == "folder" || w == "folders" || w == "dir" || w == "directory" || w == "directories")
            return FileKind::Folder;
        if (w == "other" || w == "file" || w == "files" || w == "document" || w == "documents")
            return FileKind::Other;
        return std::nullopt;
    }

    bool tagMatches (const juce::String& wanted, const juce::StringArray& tags)
    {
        if (wanted.endsWithChar ('*'))
        {
            auto prefix = wanted.dropLastCharacters (1);
            for (auto& t : tags)
                if (t.startsWithIgnoreCase (prefix))
                    return true;
            return false;
        }

        return tags.contains (wanted, true);
    }
}

//==============================================================================
int Fuzzy::bestSubstringDistance (const juce::String& pattern, const juce::String& text)
{
    // Optimal-string-alignment distance against the best matching substring
    // (Sellers' algorithm with transpositions).
    const auto p = toLowerU32 (pattern);
    const auto t = toLowerU32 (text);
    const auto m = p.size();

    if (m == 0)
        return 0;

    std::vector<int> prevPrev (m + 1), prev (m + 1), cur (m + 1);
    for (size_t i = 0; i <= m; ++i)
        prev[i] = (int) i;

    int best = prev[m];

    for (size_t j = 1; j <= t.size(); ++j)
    {
        cur[0] = 0; // a match may start anywhere in the text
        for (size_t i = 1; i <= m; ++i)
        {
            const int cost = p[i - 1] == t[j - 1] ? 0 : 1;
            cur[i] = std::min ({ prev[i] + 1, cur[i - 1] + 1, prev[i - 1] + cost });

            if (i > 1 && j > 1 && p[i - 1] == t[j - 2] && p[i - 2] == t[j - 1])
                cur[i] = std::min (cur[i], prevPrev[i - 2] + 1);
        }

        best = std::min (best, cur[m]);
        std::swap (prevPrev, prev);
        std::swap (prev, cur);
    }

    return best;
}

int Fuzzy::allowedTypos (int patternLength)
{
    if (patternLength < 4)
        return 0;
    if (patternLength <= 6)
        return 1;
    return 2;
}

bool Fuzzy::matches (const juce::String& word, const juce::String& text)
{
    if (text.containsIgnoreCase (word))
        return true;

    const int typos = allowedTypos (word.length());
    return typos > 0 && bestSubstringDistance (word, text) <= typos;
}

//==============================================================================
SearchQuery SearchQuery::parse (const juce::String& text)
{
    SearchQuery q;
    for (auto& token : tokenize (text))
        q.addTerm (token);
    return q;
}

void SearchQuery::addTerm (const juce::String& token)
{
    if (token.startsWithChar ('"'))
    {
        auto phrase = unquote (token);
        if (phrase.isNotEmpty())
            phraseTerms.add (phrase);
        return;
    }

    const int colon = token.indexOfChar (':');
    if (colon <= 0)
    {
        textTerms.add (token);
        return;
    }

    const auto key = token.substring (0, colon).toLowerCase();
    auto value = token.substring (colon + 1).trim();

    if (key == "tag" || key == "tags")
    {
        tagTerms.addArray (splitList (value));
    }
    else if (key == "type" || key == "kind")
    {
        for (auto& word : splitList (value))
            if (auto kind = parseKind (word))
                kinds.addIfNotAlreadyThere (*kind);
    }
    else if (key == "ext" || key == "extension")
    {
        for (auto& e : splitList (value))
            extensions.addIfNotAlreadyThere (e.trimCharactersAtStart (".").toLowerCase());
    }
    else if (key == "size")
    {
        const auto op = takeComparison (value);
        if (auto bytes = parseSize (value))
            sizeFilters.push_back ({ op.startsWith ("<") ? Compare::AtMost : Compare::AtLeast, *bytes });
    }
    else if (key == "after" || key == "since")
    {
        if (auto t = parseDate (unquote (value), false))
            modifiedFrom = t;
    }
    else if (key == "before" || key == "until")
    {
        if (auto t = parseDate (unquote (value), false))
            modifiedBefore = t;
    }
    else if (key == "modified" || key == "date")
    {
        const auto op = takeComparison (value);
        value = unquote (value);

        if (op == ">")       modifiedFrom = parseDate (value, true);
        else if (op == ">=") modifiedFrom = parseDate (value, false);
        else if (op == "<")  modifiedBefore = parseDate (value, false);
        else if (op == "<=") modifiedBefore = parseDate (value, true);
        else
        {
            auto start = parseDate (value, false);
            auto end = parseDate (value, true);
            if (start && end)
            {
                modifiedFrom = start;
                modifiedBefore = end;
            }
        }
    }
    else
    {
        // Not a filter we know (e.g. a filename containing ':'), search it as text.
        textTerms.add (token);
    }
}

bool SearchQuery::isEmpty() const
{
    return textTerms.isEmpty() && phraseTerms.isEmpty() && tagTerms.isEmpty()
        && extensions.isEmpty() && kinds.isEmpty() && sizeFilters.empty()
        && ! modifiedFrom.has_value() && ! modifiedBefore.has_value();
}

bool SearchQuery::matches (const FileFacts& f) const
{
    for (auto& word : textTerms)
        if (! Fuzzy::matches (word, f.name))
            return false;

    for (auto& phrase : phraseTerms)
        if (! f.name.containsIgnoreCase (phrase))
            return false;

    for (auto& tag : tagTerms)
        if (! tagMatches (tag, f.tags))
            return false;

    if (! kinds.isEmpty() && ! kinds.contains (f.kind))
        return false;

    if (! extensions.isEmpty() && (f.kind == FileKind::Folder || ! extensions.contains (f.getExtension())))
        return false;

    for (auto& s : sizeFilters)
    {
        if (f.kind == FileKind::Folder)
            return false;
        if (s.compare == Compare::AtLeast ? f.sizeBytes < s.bytes : f.sizeBytes > s.bytes)
            return false;
    }

    if (modifiedFrom && f.modified < *modifiedFrom)
        return false;
    if (modifiedBefore && f.modified >= *modifiedBefore)
        return false;

    return true;
}

//==============================================================================
std::optional<juce::int64> SearchQuery::parseSize (const juce::String& text)
{
    auto s = text.removeCharacters (" ").toLowerCase();
    auto number = s.initialSectionContainingOnly ("0123456789.");
    if (number.isEmpty() || ! number.containsAnyOf ("0123456789"))
        return std::nullopt;

    auto unit = s.substring (number.length());
    double multiplier = 0;

    if (unit.isEmpty() || unit == "b")                         multiplier = 1;
    else if (unit == "k" || unit == "kb" || unit == "kib")     multiplier = 1024.0;
    else if (unit == "m" || unit == "mb" || unit == "mib")     multiplier = 1024.0 * 1024.0;
    else if (unit == "g" || unit == "gb" || unit == "gib")     multiplier = 1024.0 * 1024.0 * 1024.0;
    else if (unit == "t" || unit == "tb" || unit == "tib")     multiplier = 1024.0 * 1024.0 * 1024.0 * 1024.0;
    else
        return std::nullopt;

    return (juce::int64) (number.getDoubleValue() * multiplier);
}

std::optional<juce::Time> SearchQuery::parseDate (const juce::String& text, bool endOfPeriod)
{
    juce::StringArray parts;
    parts.addTokens (text.trim(), "-/.", {});
    if (parts.isEmpty() || parts.size() > 3)
        return std::nullopt;

    for (auto& p : parts)
        if (p.isEmpty() || ! p.containsOnly ("0123456789"))
            return std::nullopt;

    const int year = parts[0].getIntValue();
    const int month = parts.size() > 1 ? parts[1].getIntValue() : 1;
    const int day = parts.size() > 2 ? parts[2].getIntValue() : 1;

    if (parts[0].length() != 4 || month < 1 || month > 12 || day < 1 || day > 31)
        return std::nullopt;

    const juce::Time start (year, month - 1, day, 0, 0, 0, 0, true);
    if (! endOfPeriod)
        return start;

    switch (parts.size())
    {
        case 1:  return juce::Time (year + 1, 0, 1, 0, 0, 0, 0, true);
        case 2:  return month == 12 ? juce::Time (year + 1, 0, 1, 0, 0, 0, 0, true)
                                    : juce::Time (year, month, 1, 0, 0, 0, 0, true);
        default: return start + juce::RelativeTime::days (1);
    }
}
