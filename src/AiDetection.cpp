// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "AiDetection.h"
#include <algorithm>
#include <cstring>
#include <functional>

namespace
{
    // IPTC digital source type codes (https://cv.iptc.org/newscodes/digitalsourcetype/).
    // Matching is case-sensitive on purpose: "trainedAlgorithmicMedia" is not a
    // substring of "compositeWithTrainedAlgorithmicMedia" (capital T).
    constexpr const char* generatedSourceType = "trainedAlgorithmicMedia";
    constexpr const char* compositeSourceType = "compositeWithTrainedAlgorithmicMedia";

    // Names of image generators that show up in Software / CreatorTool / C2PA claim generators.
    const char* const knownGenerators[] = {
        "Midjourney", "DALL-E", "DALL\xc2\xb7" "E", "Stable Diffusion", "NovelAI",
        "Adobe Firefly", "Google Imagen", "Leonardo.Ai", "NightCafe", "ComfyUI",
        "Automatic1111", "InvokeAI", "Bing Image Creator", "Microsoft Designer", "OpenAI"
    };

    // PNG text chunk keywords used by Stable Diffusion front-ends.
    const char* const generatorPngKeywords[] = { "parameters", "prompt", "workflow", "invokeai_metadata", "sd-metadata", "Dream" };

    struct Bytes
    {
        const char* data;
        size_t size;

        size_t findBytes (const char* needle, size_t needleLength, size_t from = 0) const
        {
            if (from >= size || needleLength == 0 || needleLength > size - from)
                return std::string::npos;

            const std::boyer_moore_horspool_searcher searcher (needle, needle + needleLength);
            auto it = std::search (data + from, data + size, searcher);
            return it == data + size ? std::string::npos : (size_t) (it - data);
        }

        size_t find (const char* needle, size_t from = 0) const { return findBytes (needle, std::strlen (needle), from); }
        bool contains (const char* needle) const { return find (needle) != std::string::npos; }
    };

    bool hasC2paManifest (const Bytes& bytes)
    {
        // A C2PA manifest store is a JUMBF superbox whose description box ("jumd")
        // carries the "c2pa" type UUID / label right after the box type.
        for (size_t pos = bytes.find ("jumd"); pos != std::string::npos; pos = bytes.find ("jumd", pos + 4))
        {
            const auto windowEnd = std::min (bytes.size, pos + 48);
            Bytes window { bytes.data + pos, windowEnd - pos };
            if (window.contains ("c2pa"))
                return true;
        }
        return false;
    }

    bool hasPngTextChunk (const Bytes& bytes, const char* keyword)
    {
        for (auto chunkType : { "tEXt", "iTXt", "zTXt" })
        {
            juce::String needle (chunkType);
            needle << keyword;
            auto utf8 = needle.toStdString();
            utf8.push_back ('\0'); // keyword is NUL terminated inside the chunk

            if (bytes.findBytes (utf8.data(), utf8.size()) != std::string::npos)
                return true;
        }
        return false;
    }
}

//==============================================================================
juce::String AiAssessment::getSummary() const
{
    switch (verdict)
    {
        case Verdict::AiGenerated: return "Metadata indicates an AI-generated image";
        case Verdict::AiEdited:    return "Metadata indicates AI-assisted editing";
        case Verdict::NoIndicators:
        default:                   return "No AI indicators found in metadata";
    }
}

void AiAssessment::merge (const AiAssessment& other)
{
    raiseTo (other.verdict);
    hasContentCredentials = hasContentCredentials || other.hasContentCredentials;
    for (auto& r : other.reasons)
        reasons.addIfNotAlreadyThere (r);
}

//==============================================================================
AiAssessment AiDetection::assessBytes (const void* data, size_t size)
{
    AiAssessment result;
    if (data == nullptr || size == 0)
        return result;

    const Bytes bytes { static_cast<const char*> (data), size };

    if (hasC2paManifest (bytes))
    {
        result.hasContentCredentials = true;
        result.reasons.add ("Content Credentials (C2PA) manifest found - signature not verified");

        for (auto* name : knownGenerators)
        {
            if (bytes.contains (name))
            {
                result.reasons.addIfNotAlreadyThere (juce::String ("C2PA manifest mentions ") + juce::String::fromUTF8 (name));
                result.raiseTo (AiAssessment::Verdict::AiEdited);
            }
        }
    }

    // Digital source type may live in the C2PA manifest or in the XMP packet.
    if (bytes.contains (compositeSourceType))
    {
        result.reasons.addIfNotAlreadyThere ("Digital source type: composite with AI-generated content");
        result.raiseTo (AiAssessment::Verdict::AiEdited);
    }

    if (bytes.contains (generatedSourceType))
    {
        result.reasons.addIfNotAlreadyThere ("Digital source type: trained algorithmic media (AI generated)");
        result.raiseTo (AiAssessment::Verdict::AiGenerated);
    }

    for (auto* keyword : generatorPngKeywords)
    {
        if (hasPngTextChunk (bytes, keyword))
        {
            result.reasons.addIfNotAlreadyThere (juce::String ("Image generator parameters embedded (PNG \"") + keyword + "\" chunk)");
            result.raiseTo (AiAssessment::Verdict::AiGenerated);
        }
    }

    return result;
}

AiAssessment AiDetection::assessMetadataValues (const juce::StringArray& values)
{
    AiAssessment result;

    for (auto& value : values)
    {
        if (value.contains (compositeSourceType))
        {
            result.reasons.addIfNotAlreadyThere ("Digital source type: composite with AI-generated content");
            result.raiseTo (AiAssessment::Verdict::AiEdited);
        }

        if (value.contains (generatedSourceType))
        {
            result.reasons.addIfNotAlreadyThere ("Digital source type: trained algorithmic media (AI generated)");
            result.raiseTo (AiAssessment::Verdict::AiGenerated);
        }

        // Automatic1111 style parameters ("Steps: 20, Sampler: Euler a, CFG scale: 7, ...")
        if (value.contains ("Steps:") && (value.contains ("Sampler:") || value.contains ("CFG scale:")))
        {
            result.reasons.addIfNotAlreadyThere ("Stable Diffusion generation parameters found");
            result.raiseTo (AiAssessment::Verdict::AiGenerated);
        }

        for (auto* name : knownGenerators)
        {
            const auto generator = juce::String::fromUTF8 (name);
            if (value.contains (generator))
            {
                result.reasons.addIfNotAlreadyThere ("Metadata mentions " + generator);
                result.raiseTo (AiAssessment::Verdict::AiGenerated);
            }
        }
    }

    return result;
}

AiAssessment AiDetection::assessFile (const juce::File& file, size_t maxBytes)
{
    const auto length = juce::jmin ((juce::int64) maxBytes, file.getSize());
    if (length <= 0)
        return {};

    juce::MemoryMappedFile mapped (file, juce::Range<juce::int64> (0, length), juce::MemoryMappedFile::readOnly);
    if (mapped.getData() != nullptr)
        return assessBytes (mapped.getData(), mapped.getSize());

    // Fall back to reading into memory if mapping isn't possible.
    juce::MemoryBlock block;
    if (auto stream = file.createInputStream())
        stream->readIntoMemoryBlock (block, (int) length);

    return assessBytes (block.getData(), block.getSize());
}
