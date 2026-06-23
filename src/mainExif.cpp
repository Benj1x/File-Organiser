
#include "mainExif.h"
#include <filesystem>
#include <lcms2.h>
namespace fs = std::filesystem;

result ExifData::dumpExif(const juce::String &path)
{
    juce::String software = "";
    juce::String colorProfile = "";
    juce::String camera = "";
    juce::String iso = "";
    juce::String shutter = "";
    juce::String aperture = "";
    juce::String focal = "";
    juce::Array<juce::String> tags;
    try
    {
        auto img = Exiv2::ImageFactory::open(path.toStdString());
        if (!img)
        {
            juce::Logger::writeToLog("Exiv2: failed to open image: " + path);
            result res = {"", "", "", "", "", "", "", tags};
            return res;
        }
        img->readMetadata();
        auto &exif = img->exifData();
        if (exif.empty())
        {
            juce::Logger::writeToLog("No EXIF data.");
            result res = {"", "", "", "", "", "", "", tags};
            return res;
        }
        for (const auto &md : exif)
        {
            juce::String line = juce::String(md.key().c_str()) + " = " + md.toString().c_str();
        }

        const char *softKey = "Exif.Image.Software";
        const char *colorKey = "Exif.Photo.ColorSpace";
        const char *camKey = "Exif.Image.Make";
        const char *modelKey = "Exif.Image.Model";
        const char *isoKey = "Exif.Photo.ISOSpeedRatings";
        const char *shutterKey = "Exif.Photo.ShutterSpeedValue";
        const char *apKey = "Exif.Photo.ApertureValue";
        const char *focalKey = "Exif.Photo.FocalLength";
        colorProfile = getEmbeddedColorProfileName(path.toStdString());

        // Software, camera, colorprofile, lensLabel, isoLabel, shutterLabel, apertureLabel, focalLabel;
        software = !juce::String(exif[softKey].toString()).isEmpty() ? juce::String(exif[softKey].toString()) : "Not found";
        camera = !juce::String(exif[camKey].toString()).isEmpty() ? juce::String(exif[camKey].toString()) : "Not found";
        camera << " " << juce::String(exif[modelKey].toString());
        iso = !juce::String(exif[isoKey].toString()).isEmpty() ? juce::String(exif[isoKey].toString()) : "Not found";
        shutter = !juce::String(exif[shutterKey].toString()).isEmpty() ? juce::String(exif[shutterKey].toString()) : "Not found";
        aperture = !juce::String(exif[apKey].toString()).isEmpty() ? juce::String(exif[apKey].toString()) : "Not found";
        focal = !juce::String(exif[focalKey].toString()).isEmpty() ? juce::String(exif[focalKey].toString()) : "Not found";
        tags.addArray(getTags(path));
    }
    catch (const Exiv2::Error &e)
    {
        juce::Logger::writeToLog(juce::String("Exiv2 error: ") + e.what());
    }
    result res = {software, colorProfile, camera, iso, shutter, aperture, focal, tags};
    return res;
}

int ExifData::writeTags(const juce::String &path, juce::String tagToWrite)
{
    try
    {
        auto img = Exiv2::ImageFactory::open(path.toStdString());
        if (!img)
            return 0;

        img->readMetadata();
        juce::Array<juce::String> preserve = getTags(path);
        Exiv2::XmpData &xmp = img->xmpData();

        // dc:subject is a Bag (array). Build a bag value and set it.
        Exiv2::Value::UniquePtr v = Exiv2::Value::create(Exiv2::xmpBag);
        preserve.add(tagToWrite);
        for (const auto &tags : preserve)
        {
            v->read(tags.toStdString());
        }
        xmp["Xmp.dc.subject"].setValue(v.get());

        img->setXmpData(xmp);
        img->writeMetadata();
    }
    catch (const Exiv2::Error &e)
    {
        juce::Logger::writeToLog(juce::String("Exiv2 error: ") + e.what());
        return 0;
    }
    std::cout << "Wrote \"" << tagToWrite << "\" to: " << path << std::endl;
    return 1;
}
//This logic is wrong. The filecards run the search code, not the main component. We probably want to move tag search to another place
juce::Array<juce::File> ExifData::findFilesWithTagRecursive(const juce::String &path/*, juce::array<juce::String> tagsToFind*/)
{
    std::cout << "Getting tags in directory: " << path << std::endl;
    juce::Array<juce::File> files;

    for (const auto& entry : std::filesystem::recursive_directory_iterator(path.toStdString()))
    {
        if (entry.is_regular_file())
        {
            auto img = Exiv2::ImageFactory::open(entry.path().string());

            if (!img)
                continue;

            img->readMetadata();
            auto &xmp = img->xmpData();

            const char *key = "Xmp.dc.subject";
            auto it = xmp.findKey(Exiv2::XmpKey(key));

            if (it != xmp.end() && it->count() > 0)
            {
                files.add(juce::File(entry.path().string()));
            }
        }
    }

    return files;
}

juce::StringArray ExifData::getTagsForFile(const juce::File& file)
{
    juce::StringArray tags;

    auto img = Exiv2::ImageFactory::open(file.getFullPathName().toStdString());
    if (!img)
        return tags;

    img->readMetadata();
    auto &xmp = img->xmpData();

    const char *key = "Xmp.dc.subject";
    auto it = xmp.findKey(Exiv2::XmpKey(key));

    if (it != xmp.end() && it->count() > 0)
    {
        tags.addArray(getSubStrings(it->toString()));
    }

    return tags;
}

juce::Array<juce::String> ExifData::getTags(const juce::String &path)
{
    juce::Array<juce::String> tags;

    auto img = Exiv2::ImageFactory::open(path.toStdString());
    if (!img)
        return tags;

    img->readMetadata();
    auto &xmp = img->xmpData();

    const char *key = "Xmp.dc.subject";
    auto it = xmp.findKey(Exiv2::XmpKey(key));

    if (it != xmp.end() && it->count() > 0)
    {
        tags = getSubStrings(it->toString());
    }

    return tags;
}

int ExifData::removeTag(const juce::String &path, juce::String tagToRemove)
{
    const juce::String &test = tagToRemove.toStdString();
    try
    {
        auto img = Exiv2::ImageFactory::open(path.toStdString());
        if (!img)
            return 0;

        juce::Array<juce::String> tags = getTags(path);
        img->readMetadata();
        Exiv2::XmpData &xmp = img->xmpData();

        tags.removeFirstMatchingValue(test);

        Exiv2::Value::UniquePtr v = Exiv2::Value::create(Exiv2::xmpBag);

        for (const auto &exTag : tags)
        {
            v->read(exTag.toStdString());
        }

        if (v->count() == 0)
        {
            auto pos = xmp.findKey(Exiv2::XmpKey("Xmp.dc.subject"));
            if (pos != xmp.end())
            { // Is subject empty? If yes, remove subject
                xmp.erase(pos);
            }
        }
        else
        {
            xmp["Xmp.dc.subject"].setValue(v.get());
        }

        img->setXmpData(xmp);
        img->writeMetadata();
    }
    catch (const Exiv2::Error &e)
    {
        juce::Logger::writeToLog(juce::String("Exiv2 error: ") + e.what());
        return 0;
    }
    return 1;
}

juce::Array<juce::String> ExifData::getSubStrings(std::string text)
{
    juce::String t = juce::String(text);
    juce::Array<juce::String> tags;
    while (!t.isEmpty())
    {
        auto pos = t.indexOf(",");
        if (pos < 0)
        { // no more delimiters
            tags.add(t);
            break;
        }

        tags.add(t.substring(0, pos));
        t = t.substring(pos + 1).removeCharacters(" ");
    }
    return tags;
}

std::string ExifData::getEmbeddedColorProfileName(const std::string path)
{
    auto image = Exiv2::ImageFactory::open(path);
    if (!image)
        return {};

    image->readMetadata();

    Exiv2::DataBuf icc = image->iccProfile();

    const std::size_t len = icc.size();
    if (len == 0)
        return {}; // no embedded ICC profile

    const unsigned char *ptr =
        reinterpret_cast<const unsigned char *>(icc.c_data()); // or icc.data()

    if (!ptr)
        return {};

    return getIccDescriptionFromMem(ptr, len);
}

std::string ExifData::getIccDescriptionFromMem(const unsigned char *data, size_t size)
{
    cmsHPROFILE prof = cmsOpenProfileFromMem(data, (cmsUInt32Number)size);
    if (!prof)
        return {};

    char buf[512]{};
    // "Description" is the typical “profile name” users expect (e.g. sRGB IEC61966-2.1)
    if (!cmsGetProfileInfoASCII(prof, cmsInfoDescription, "en", "US", buf, sizeof(buf)))
        buf[0] = '\0';

    cmsCloseProfile(prof);
    return std::string(buf);
}
