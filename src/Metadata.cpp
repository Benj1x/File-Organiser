// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Metadata.h"
#include "PathUtils.h"

#include <exiv2/exiv2.hpp>
#include <lcms2.h>
#include <mutex>

namespace
{
    constexpr const char* tagsKey = "Xmp.dc.subject";

    juce::String toJuce (const std::string& s)
    {
        return juce::String::fromUTF8 (s.data(), (int) s.size()).trim();
    }

    /** Opens a file and reads its metadata. Returns nullptr for unsupported/unreadable files. */
    Exiv2::Image::UniquePtr openImage (const juce::File& file)
    {
        if (! file.existsAsFile())
            return nullptr;

        try
        {
            auto image = Exiv2::ImageFactory::open (toLibraryPath (file));
            if (image != nullptr)
                image->readMetadata();
            return image;
        }
        catch (const std::exception&)
        {
            return nullptr;
        }
    }

    juce::StringArray tagsFrom (const Exiv2::XmpData& xmp)
    {
        juce::StringArray tags;
        auto it = xmp.findKey (Exiv2::XmpKey (tagsKey));
        if (it != xmp.end())
            for (size_t i = 0; i < it->count(); ++i)
                tags.add (toJuce (it->toString (i)));

        return Metadata::cleanTags (tags);
    }

    juce::String iccDescription (const Exiv2::DataBuf& icc)
    {
        if (icc.empty())
            return {};

        cmsHPROFILE profile = cmsOpenProfileFromMem (icc.c_data(), (cmsUInt32Number) icc.size());
        if (profile == nullptr)
            return {};

        char buffer[512] {};
        // "Description" is the name users expect, e.g. "sRGB IEC61966-2.1"
        if (! cmsGetProfileInfoASCII (profile, cmsInfoDescription, "en", "US", buffer, sizeof (buffer)))
            buffer[0] = '\0';

        cmsCloseProfile (profile);
        return juce::String (buffer).trim();
    }

    // EXIF dates look like "2024:05:01 13:37:00"; show them as "2024-05-01 13:37:00".
    juce::String formatExifDate (juce::String date)
    {
        if (date.length() >= 10 && date[4] == ':' && date[7] == ':')
            date = date.substring (0, 4) + "-" + date.substring (5, 7) + "-" + date.substring (8);
        return date;
    }

    juce::String readComment (const Exiv2::Exifdatum& d)
    {
        try
        {
            if (auto* comment = dynamic_cast<const Exiv2::CommentValue*> (&d.value()))
                return toJuce (comment->comment());
        }
        catch (const std::exception&) {}

        return toJuce (d.toString());
    }

    /** Collects free-text metadata values that may name an AI generator. */
    juce::StringArray textValuesForAiCheck (const Exiv2::Image& image)
    {
        juce::StringArray values;

        for (const auto& d : image.xmpData())
            if (d.key() != tagsKey) // the user's own tags shouldn't count as evidence
                values.add (toJuce (d.toString()));

        for (const auto& d : image.iptcData())
            values.add (toJuce (d.toString()));

        const auto& exif = image.exifData();
        for (auto key : { "Exif.Image.Software", "Exif.Image.ImageDescription", "Exif.Image.Artist",
                          "Exif.Image.Make", "Exif.Image.Model", "Exif.Photo.UserComment" })
        {
            auto it = exif.findKey (Exiv2::ExifKey (key));
            if (it != exif.end())
                values.add (readComment (*it));
        }

        values.removeEmptyStrings();
        return values;
    }
}

//==============================================================================
void Metadata::initialise()
{
    static std::once_flag once;
    std::call_once (once, []
    {
        Exiv2::XmpParser::initialize();
        Exiv2::LogMsg::setLevel (Exiv2::LogMsg::error);
    });
}

juce::StringArray Metadata::cleanTags (const juce::StringArray& tags)
{
    juce::StringArray result;
    for (auto t : tags)
    {
        t = t.trim();
        if (t.isNotEmpty() && ! result.contains (t, true))
            result.add (t);
    }
    return result;
}

bool Metadata::supportsMetadata (const juce::File& file)
{
    try
    {
        return file.existsAsFile()
            && Exiv2::ImageFactory::getType (toLibraryPath (file)) != Exiv2::ImageType::none;
    }
    catch (const std::exception&)
    {
        return false;
    }
}

juce::StringArray Metadata::readTags (const juce::File& file)
{
    if (auto image = openImage (file))
        return tagsFrom (image->xmpData());
    return {};
}

ThumbnailInfo Metadata::readForThumbnail (const juce::File& file, bool wantEmbeddedPreview)
{
    ThumbnailInfo info;
    auto image = openImage (file);
    if (image == nullptr)
        return info;

    try
    {
        info.tags = tagsFrom (image->xmpData());
        info.pixelWidth = (int) image->pixelWidth();
        info.pixelHeight = (int) image->pixelHeight();

        const auto& exif = image->exifData();
        auto orientation = Exiv2::orientation (exif);
        if (orientation != exif.end() && orientation->count() > 0)
            info.orientation = (int) orientation->toInt64();

        if (wantEmbeddedPreview)
        {
            Exiv2::PreviewManager previews (*image);
            auto list = previews.getPreviewProperties(); // sorted by size, smallest first
            if (! list.empty())
            {
                auto preview = previews.getPreviewImage (list.back());
                info.embeddedPreview.append (preview.pData(), preview.size());
            }
        }
    }
    catch (const std::exception&) {}

    return info;
}

bool Metadata::writeTags (const juce::File& file, const juce::StringArray& tags)
{
    auto image = openImage (file);
    if (image == nullptr)
        return false;

    try
    {
        auto& xmp = image->xmpData();
        auto existing = xmp.findKey (Exiv2::XmpKey (tagsKey));
        if (existing != xmp.end())
            xmp.erase (existing);

        const auto cleaned = cleanTags (tags);
        if (! cleaned.isEmpty())
        {
            auto bag = Exiv2::Value::create (Exiv2::xmpBag);
            for (auto& t : cleaned)
                bag->read (t.toStdString());
            xmp.add (Exiv2::XmpKey (tagsKey), bag.get());
        }

        image->writeMetadata();
        return true;
    }
    catch (const std::exception& e)
    {
        juce::Logger::writeToLog ("Failed to write tags to " + file.getFullPathName() + ": " + e.what());
        return false;
    }
}

bool Metadata::addTag (const juce::File& file, const juce::String& tag)
{
    auto tags = readTags (file);
    if (tags.contains (tag.trim(), true))
        return true;

    tags.add (tag);
    return writeTags (file, tags);
}

bool Metadata::removeTag (const juce::File& file, const juce::String& tag)
{
    auto tags = readTags (file);
    tags.removeString (tag.trim(), true);
    return writeTags (file, tags);
}

bool Metadata::renameTag (const juce::File& file, const juce::String& oldName, const juce::String& newName)
{
    auto tags = readTags (file);
    const int index = tags.indexOf (oldName.trim(), true);
    if (index < 0)
        return true;

    tags.set (index, newName.trim());
    return writeTags (file, tags); // writeTags merges duplicates
}

ImageMetadata Metadata::read (const juce::File& file)
{
    ImageMetadata md;
    auto image = openImage (file);

    if (image != nullptr)
    {
        md.readOk = true;
        const auto& exif = image->exifData();

        auto pretty = [&exif] (Exiv2::ExifData::const_iterator it) -> juce::String
        {
            if (it == exif.end())
                return {};
            try { return toJuce (it->print (&exif)); }
            catch (const std::exception&) { return toJuce (it->toString()); }
        };

        auto prettyKey = [&] (const char* key)
        {
            return pretty (exif.findKey (Exiv2::ExifKey (key)));
        };

        if (image->pixelWidth() > 0 && image->pixelHeight() > 0)
            md.dimensions = juce::String (image->pixelWidth()) + " x " + juce::String (image->pixelHeight());

        // Camera: models often already start with the make ("Canon" + "Canon EOS R5").
        const auto make = pretty (Exiv2::make (exif));
        const auto model = pretty (Exiv2::model (exif));
        md.camera = model.startsWithIgnoreCase (make) ? model : (make + " " + model).trim();

        md.lens = pretty (Exiv2::lensName (exif));
        md.iso = pretty (Exiv2::isoSpeed (exif));

        md.exposureTime = pretty (Exiv2::exposureTime (exif));
        if (md.exposureTime.isEmpty())
            md.exposureTime = pretty (Exiv2::shutterSpeedValue (exif));

        md.aperture = pretty (Exiv2::fNumber (exif));
        if (md.aperture.isEmpty())
            md.aperture = pretty (Exiv2::apertureValue (exif));

        md.focalLength = pretty (Exiv2::focalLength (exif));
        md.dateTaken = formatExifDate (pretty (Exiv2::dateTimeOriginal (exif)));

        md.software = prettyKey ("Exif.Image.Software");
        if (md.software.isEmpty())
        {
            auto tool = image->xmpData().findKey (Exiv2::XmpKey ("Xmp.xmp.CreatorTool"));
            if (tool != image->xmpData().end())
                md.software = toJuce (tool->toString());
        }

        md.colourProfile = iccDescription (image->iccProfile());
        if (md.colourProfile.isEmpty())
            md.colourProfile = prettyKey ("Exif.Photo.ColorSpace");

        md.tags = tagsFrom (image->xmpData());
        md.ai = AiDetection::assessMetadataValues (textValuesForAiCheck (*image));
    }

    md.ai.merge (AiDetection::assessFile (file));
    return md;
}
