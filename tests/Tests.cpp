// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    Unit tests for the non-GUI core: search syntax and matching, fuzzy
    matching, tag storage in XMP, and AI metadata detection.

    Run:  ctest --test-dir build --output-on-failure
*/

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include <exiv2/exiv2.hpp>

#include "AiDetection.h"
#include "Drives.h"
#include "Metadata.h"
#include "SearchQuery.h"
#include "Thumbnailer.h"
#include <juce_cryptography/juce_cryptography.h>

namespace
{
    FileFacts makeFacts (const juce::String& name, FileKind kind = FileKind::Image, juce::StringArray tags = {},
                         juce::int64 size = 1000, juce::Time modified = juce::Time (2024, 2, 1, 12, 0))
    {
        FileFacts f;
        f.file = juce::File ("/photos/" + name);
        f.name = name;
        f.kind = kind;
        f.tags = tags;
        f.sizeBytes = size;
        f.modified = modified;
        return f;
    }

    juce::File writeTestJpeg (const juce::File& dir, const juce::String& name)
    {
        auto file = dir.getChildFile (name);
        juce::Image image (juce::Image::RGB, 64, 48, true);
        image.clear (image.getBounds(), juce::Colours::orange);

        juce::FileOutputStream out (file);
        juce::JPEGImageFormat jpeg;
        jpeg.writeImageToStream (image, out);
        return file;
    }
}

//==============================================================================
class FuzzyTests : public juce::UnitTest
{
public:
    FuzzyTests() : juce::UnitTest ("Fuzzy matching", "Search") {}

    void runTest() override
    {
        beginTest ("Exact substrings have distance 0");
        expectEquals (Fuzzy::bestSubstringDistance ("beach", "My Beach Photo.jpg"), 0);

        beginTest ("Typos are tolerated");
        expectEquals (Fuzzy::bestSubstringDistance ("baech", "beach.jpg"), 1); // transposition
        expect (Fuzzy::matches ("vacaton", "vacation_2024.jpg"));
        expect (Fuzzy::matches ("holliday", "holiday.png"));

        beginTest ("Short words must match exactly");
        expect (! Fuzzy::matches ("cta", "cat.jpg"));
        expect (Fuzzy::matches ("cat", "Cat.jpg"));

        beginTest ("Unrelated words don't match");
        expect (! Fuzzy::matches ("mountain", "beach.jpg"));
    }
};

//==============================================================================
class SearchQueryTests : public juce::UnitTest
{
public:
    SearchQueryTests() : juce::UnitTest ("Search query", "Search") {}

    void runTest() override
    {
        beginTest ("Parsing");
        {
            auto q = SearchQuery::parse ("beach tag:holiday");
            expectEquals (q.getTextTerms().joinIntoString ("|"), juce::String ("beach"));
            expectEquals (q.getTagTerms().joinIntoString ("|"), juce::String ("holiday"));
            expect (q.hasTagTerms());

            expectEquals (SearchQuery::parse ("tag:\"new york\"").getTagTerms().joinIntoString ("|"), juce::String ("new york"));
            expectEquals (SearchQuery::parse ("tags:a,b").getTagTerms().size(), 2);
            expect (SearchQuery::parse ("").isEmpty());
            expect (SearchQuery::parse ("tag:").isEmpty()); // still typing
            expectEquals (SearchQuery::parse ("foo:bar").getTextTerms()[0], juce::String ("foo:bar"));
        }

        beginTest ("Combined filename and tag search");
        {
            auto photo = makeFacts ("Beach_day.jpg", FileKind::Image, { "Holiday", "family" });
            expect (SearchQuery::parse ("beach tag:holiday").matches (photo));
            expect (SearchQuery::parse ("tags:holiday,family").matches (photo));
            expect (SearchQuery::parse ("tag:hol*").matches (photo));
            expect (! SearchQuery::parse ("tag:work").matches (photo));
            expect (! SearchQuery::parse ("mountain tag:holiday").matches (photo));
            expect (SearchQuery::parse ("\"beach_day\"").matches (photo));
            expect (! SearchQuery::parse ("\"beach day\"").matches (photo));
        }

        beginTest ("Type and extension filters");
        {
            auto photo = makeFacts ("a.JPG");
            auto folder = makeFacts ("Trips", FileKind::Folder);
            expect (SearchQuery::parse ("type:image").matches (photo));
            expect (! SearchQuery::parse ("type:image").matches (folder));
            expect (SearchQuery::parse ("type:folder").matches (folder));
            expect (SearchQuery::parse ("ext:jpg").matches (photo));
            expect (SearchQuery::parse ("ext:.png,jpg").matches (photo));
            expect (! SearchQuery::parse ("ext:png").matches (photo));
        }

        beginTest ("Size filters");
        {
            auto big = makeFacts ("big.jpg", FileKind::Image, {}, 2 * 1024 * 1024);
            auto small = makeFacts ("small.jpg", FileKind::Image, {}, 500 * 1024);
            expect (SearchQuery::parse ("size:>1mb").matches (big));
            expect (! SearchQuery::parse ("size:>1mb").matches (small));
            expect (SearchQuery::parse ("size:<1mb").matches (small));
            expect (! SearchQuery::parse ("size:>1mb").matches (makeFacts ("dir", FileKind::Folder)));

            expect (SearchQuery::parseSize ("1.5 GB") == (juce::int64) (1.5 * 1024 * 1024 * 1024));
            expect (! SearchQuery::parseSize ("abc").has_value());
            expect (! SearchQuery::parseSize ("10xb").has_value());
        }

        beginTest ("Date filters");
        {
            auto march = makeFacts ("a.jpg", FileKind::Image, {}, 1, juce::Time (2024, 2, 1, 12, 0));
            auto dec2023 = makeFacts ("b.jpg", FileKind::Image, {}, 1, juce::Time (2023, 11, 31, 12, 0));
            auto may31 = makeFacts ("c.jpg", FileKind::Image, {}, 1, juce::Time (2024, 4, 31, 23, 0));
            auto june1 = makeFacts ("d.jpg", FileKind::Image, {}, 1, juce::Time (2024, 5, 1, 1, 0));

            expect (SearchQuery::parse ("after:2024-01-01").matches (march));
            expect (! SearchQuery::parse ("after:2024-01-01").matches (dec2023));
            expect (SearchQuery::parse ("before:2024-06").matches (may31));
            expect (! SearchQuery::parse ("before:2024-06").matches (june1));
            expect (SearchQuery::parse ("modified:2023").matches (dec2023));
            expect (! SearchQuery::parse ("modified:2023").matches (march));
            expect (SearchQuery::parse ("modified:>2023").matches (march));
            expect (! SearchQuery::parseDate ("2024-13", false).has_value());
        }
    }
};

//==============================================================================
class TagStorageTests : public juce::UnitTest
{
public:
    TagStorageTests() : juce::UnitTest ("Tag storage", "Metadata") {}

    void runTest() override
    {
        auto dir = juce::File::createTempFile ("fo-tests");
        dir.createDirectory();
        auto jpeg = writeTestJpeg (dir, "photo.jpg");

        beginTest ("Tags round-trip through XMP, keeping spaces");
        expect (Metadata::supportsMetadata (jpeg));
        expect (Metadata::addTag (jpeg, "Holiday"));
        expect (Metadata::addTag (jpeg, "new york"));
        expect (Metadata::addTag (jpeg, "holiday")); // duplicate, ignored
        expectEquals (Metadata::readTags (jpeg).joinIntoString ("|"), juce::String ("Holiday|new york"));

        beginTest ("Remove and rename are case-insensitive");
        expect (Metadata::removeTag (jpeg, "HOLIDAY"));
        expectEquals (Metadata::readTags (jpeg).joinIntoString ("|"), juce::String ("new york"));
        expect (Metadata::renameTag (jpeg, "New York", "NYC"));
        expectEquals (Metadata::readTags (jpeg).joinIntoString ("|"), juce::String ("NYC"));

        beginTest ("Clearing all tags");
        expect (Metadata::writeTags (jpeg, {}));
        expect (Metadata::readTags (jpeg).isEmpty());

        beginTest ("Image still decodes and metadata reads after editing");
        expect (juce::ImageFileFormat::loadFrom (jpeg).isValid());
        auto md = Metadata::read (jpeg);
        expect (md.readOk);
        expectEquals (md.dimensions, juce::String ("64 x 48"));
        expect (md.ai.verdict == AiAssessment::Verdict::NoIndicators);

        beginTest ("Unsupported files are rejected without throwing");
        auto text = dir.getChildFile ("notes.txt");
        text.replaceWithText ("hello");
        expect (! Metadata::supportsMetadata (text));
        expect (! Metadata::addTag (text, "x"));
        expect (Metadata::readTags (text).isEmpty());

        dir.deleteRecursively();
    }
};

//==============================================================================
class AiDetectionTests : public juce::UnitTest
{
public:
    AiDetectionTests() : juce::UnitTest ("AI detection", "Metadata") {}

    static AiAssessment assess (const std::string& bytes)
    {
        return AiDetection::assessBytes (bytes.data(), bytes.size());
    }

    void runTest() override
    {
        using V = AiAssessment::Verdict;
        using namespace std::string_literals;

        beginTest ("C2PA manifest declaring AI generation");
        {
            auto r = assess ("\xff\xeb..jumb....jumdc2pa\x00\x11....c2pa\0claim_generator OpenAI "
                             "http://cv.iptc.org/newscodes/digitalsourcetype/trainedAlgorithmicMedia"s);
            expect (r.hasContentCredentials);
            expect (r.verdict == V::AiGenerated);
        }

        beginTest ("Composite (AI edited) is not reported as generated");
        {
            auto r = assess ("digitalsourcetype/compositeWithTrainedAlgorithmicMedia");
            expect (r.verdict == V::AiEdited);
            expect (! r.hasContentCredentials);
        }

        beginTest ("Stable Diffusion PNG parameters");
        {
            auto r = assess ("\x89PNG....tEXtparameters\0a cat, Steps: 20, Sampler: Euler"s);
            expect (r.verdict == V::AiGenerated);
        }

        beginTest ("No indicators");
        expect (assess ("just some ordinary bytes with no markers").verdict == V::NoIndicators);
        expect (AiDetection::assessMetadataValues ({ "Adobe Photoshop 25.0", "Canon EOS R5" }).verdict == V::NoIndicators);

        beginTest ("Metadata values");
        expect (AiDetection::assessMetadataValues ({ "Steps: 20, Sampler: Euler a, CFG scale: 7" }).verdict == V::AiGenerated);
        expect (AiDetection::assessMetadataValues ({ "Midjourney" }).verdict == V::AiGenerated);

        beginTest ("End to end: IPTC DigitalSourceType in a real JPEG");
        {
            auto dir = juce::File::createTempFile ("fo-ai-tests");
            dir.createDirectory();
            auto jpeg = writeTestJpeg (dir, "generated.jpg");

            auto image = Exiv2::ImageFactory::open (jpeg.getFullPathName().toStdString());
            image->readMetadata();
            image->xmpData()["Xmp.iptcExt.DigitalSourceType"] =
                "http://cv.iptc.org/newscodes/digitalsourcetype/trainedAlgorithmicMedia";
            image->writeMetadata();

            auto md = Metadata::read (jpeg);
            expect (md.ai.verdict == V::AiGenerated);
            expect (! md.ai.reasons.isEmpty());

            dir.deleteRecursively();
        }
    }
};


//==============================================================================
class ThumbnailerTests : public juce::UnitTest
{
public:
    ThumbnailerTests() : juce::UnitTest ("Thumbnails", "Metadata") {}

    static juce::uint32 crc32 (const void* data, size_t size)
    {
        juce::uint32 crc = 0xffffffffu;
        auto* p = static_cast<const juce::uint8*> (data);
        for (size_t i = 0; i < size; ++i)
        {
            crc ^= p[i];
            for (int k = 0; k < 8; ++k)
                crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
        }
        return crc ^ 0xffffffffu;
    }

    /** Writes a PNG with a Thumb::MTime text chunk, like file managers do. */
    static void writeCachePng (const juce::File& target, juce::int64 mtime)
    {
        juce::Image img (juce::Image::ARGB, 64, 32, true);
        img.clear (img.getBounds(), juce::Colours::green);
        juce::MemoryOutputStream png;
        juce::PNGImageFormat().writeImageToStream (img, png);

        juce::MemoryBlock chunk;
        const std::string body = "tEXtThumb::MTime" + std::string (1, '\0') + std::to_string (mtime);
        const auto length = juce::ByteOrder::swapIfLittleEndian ((juce::uint32) body.size() - 4);
        const auto crc = juce::ByteOrder::swapIfLittleEndian (crc32 (body.data(), body.size()));
        chunk.append (&length, 4);
        chunk.append (body.data(), body.size());
        chunk.append (&crc, 4);

        juce::MemoryBlock out (png.getData(), 33); // signature + IHDR
        out.append (chunk.getData(), chunk.getSize());
        out.append (static_cast<const char*> (png.getData()) + 33, png.getDataSize() - 33);
        target.getParentDirectory().createDirectory();
        target.replaceWithData (out.getData(), out.getSize());
    }

    void runTest() override
    {
        auto dir = juce::File::createTempFile ("fo-thumb-tests");
        dir.createDirectory();

       #if JUCE_LINUX || JUCE_BSD
        // The freedesktop thumbnail cache only exists on Linux/BSD, and the
        // POSIX paths below would be rewritten as C:\tmp\... on Windows.
        beginTest ("Cache key uses Qt/GLib style URI escaping");
        {
            auto f = juce::File (juce::String::fromUTF8 ("/tmp/a b/\xc3\xa6 (1).png"));
            expectEquals (Thumbnailer::systemCacheFileName (f),
                          juce::MD5 (juce::String ("file:///tmp/a%20b/%C3%A6%20(1).png").toUTF8()).toHexString() + ".png");
        }

        beginTest ("System cache hit, stale entries ignored");
        {
            auto doc = dir.getChildFile ("report.odt");
            doc.replaceWithText ("not really an odt");
            const auto mtime = doc.getLastModificationTime().toMilliseconds() / 1000;

            auto cache = dir.getChildFile ("cache");
            setenv ("XDG_CACHE_HOME", cache.getFullPathName().toRawUTF8(), 1);
            auto entry = cache.getChildFile ("thumbnails/large").getChildFile (Thumbnailer::systemCacheFileName (doc));

            writeCachePng (entry, mtime);
            auto image = Thumbnailer::fromSystemCache (doc, 512);
            expect (image.isValid());
            expectEquals (image.getWidth(), 64);

            writeCachePng (entry, mtime - 100); // file changed since the thumbnail was made
            expect (! Thumbnailer::fromSystemCache (doc, 512).isValid());
            unsetenv ("XDG_CACHE_HOME");
        }
       #endif

        beginTest ("Text and SVG previews are deferred to the message thread");
        {
            auto md = dir.getChildFile ("notes.md");
            md.replaceWithText ("# Title\nSome text\n");
            auto r = Thumbnailer::create (md, 512);
            expect (r.deferred.type == Thumbnailer::Deferred::Type::Text);
            expect (r.deferred.content.contains ("Some text"));

            auto svg = dir.getChildFile ("icon.svg");
            svg.replaceWithText ("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 10 10\"><rect width=\"10\" height=\"10\"/></svg>");
            expect (Thumbnailer::create (svg, 512).deferred.type == Thumbnailer::Deferred::Type::Svg);
        }

        beginTest ("Binary files get no preview");
        {
            auto bin = dir.getChildFile ("data.txt");
            const char bytes[] = { 'a', 0, 'b', 0, 'c' };
            bin.replaceWithData (bytes, sizeof (bytes));
            auto r = Thumbnailer::create (bin, 512);
            expect (! r.image.isValid());
            expect (r.deferred.type == Thumbnailer::Deferred::Type::None);
        }

        if (Thumbnailer::isPdfSupported())
        {
            beginTest ("PDF first page is rendered with the page's aspect ratio");
            auto pdf = dir.getChildFile ("page.pdf");
            pdf.replaceWithText ("%PDF-1.4\n"
                                 "1 0 obj <</Type/Catalog/Pages 2 0 R>> endobj\n"
                                 "2 0 obj <</Type/Pages/Kids[3 0 R]/Count 1>> endobj\n"
                                 "3 0 obj <</Type/Page/Parent 2 0 R/MediaBox[0 0 200 100]>> endobj\n"
                                 "trailer <</Root 1 0 R>>\n%%EOF\n");
            auto image = Thumbnailer::fromPdf (pdf, 512);
            expect (image.isValid());
            expectEquals (image.getWidth(), 512);
            expectEquals (image.getHeight(), 256);
            expect (image.getPixelAt (100, 100).getBrightness() > 0.9f); // white paper
        }

        // Optional: FO_TEST_VIDEO=/path/to/video.mp4 checks frame extraction on a real file.
        if (auto* video = std::getenv ("FO_TEST_VIDEO"))
        {
            beginTest ("Video frame extraction");
            auto image = Thumbnailer::fromMedia (juce::File (juce::String::fromUTF8 (video)), 512);
            expect (image.isValid());
            expect (juce::jmax (image.getWidth(), image.getHeight()) <= 512);
        }

        dir.deleteRecursively();
    }
};

static ThumbnailerTests thumbnailerTests;

//==============================================================================
class DrivesTests : public juce::UnitTest
{
public:
    DrivesTests() : juce::UnitTest ("Drives", "Search") {}

    void runTest() override
    {
       #if JUCE_LINUX || JUCE_BSD
        // Mount-table parsing is Linux/BSD only; on Windows juce::File would
        // turn these POSIX paths into C:\var\mnt\... and the summary can't match.
        // Shaped like a Fedora Atomic host seen from inside a distrobox container.
        const juce::String mounts =
            "overlay / overlay rw 0 0\n"
            "proc /proc proc rw 0 0\n"
            "/dev/nvme0n1p3 /etc/hostname btrfs rw 0 0\n"
            "/dev/nvme0n1p3 /var/home/me btrfs rw 0 0\n"
            "/dev/nvme0n1p3 /home/me btrfs rw 0 0\n"
            "/dev/nvme0n1p3 /var/mnt btrfs rw 0 0\n"
            "/dev/nvme0n1p2 /run/host/boot ext4 rw 0 0\n"
            "/dev/nvme0n1p1 /boot/efi vfat rw 0 0\n"
            "/dev/sda1 /run/host/var/mnt/Dev btrfs rw 0 0\n"
            "/dev/sda1 /var/mnt/Dev btrfs rw 0 0\n"
            "/dev/sdb2 /var/mnt/Drev3 btrfs rw 0 0\n"
            "/dev/nvme1n1p2 /var/mnt/990 btrfs rw 0 0\n"
            "/dev/sdd1 /run/media/me/USB\\040Stick vfat rw 0 0\n"
            "/dev/loop3 /var/lib/snapd/snap/core squashfs ro 0 0\n"
            "server:/share /mnt/nas nfs4 rw 0 0\n"
            "tmpfs /tmp tmpfs rw 0 0\n";

        beginTest ("Parsing decodes escaped spaces");
        auto parsed = Drives::parseMounts (mounts);
        expectEquals ((int) parsed.size(), 16);
        expectEquals (parsed[12].target, juce::String ("/run/media/me/USB Stick"));

        beginTest ("Only user-visible drives, each listed once, named by label");
        const std::map<juce::String, juce::String> labels { { "/dev/sda1", "Dev" }, { "/dev/sdb2", "Drev3" },
                                                            { "/dev/nvme0n1p3", "fedora" } };
        auto drives = Drives::drivesFromMounts (parsed, labels, "/var/home/me",
                                                [] (const juce::String& p) { return p != "/etc/hostname"; });

        juce::StringArray summary;
        for (auto& d : drives)
            summary.add (d.label + "=" + d.root.getFullPathName());

        expectEquals (summary.joinIntoString (" | "),
                      juce::String ("Root=/ | 990=/var/mnt/990 | Dev=/var/mnt/Dev | Drev3=/var/mnt/Drev3 | "
                                    "server:/share=/mnt/nas | USB Stick=/run/media/me/USB Stick"));
       #endif
    }
};

static DrivesTests drivesTests;
static FuzzyTests fuzzyTests;
static SearchQueryTests searchQueryTests;
static TagStorageTests tagStorageTests;
static AiDetectionTests aiDetectionTests;

int main()
{
    Metadata::initialise();

    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);
    auto tests = juce::UnitTest::getTestsInCategory ("Search");
    tests.addArray (juce::UnitTest::getTestsInCategory ("Metadata"));
    runner.runTests (tests);

    // JUCE logs to the debugger on Windows, so print failures to stdout for CI logs.
    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
    {
        auto* result = runner.getResult (i);
        failures += result->failures;
        if (result->failures > 0)
            for (auto& message : result->messages)
                std::cout << result->unitTestName << " / " << result->subcategoryName << ": " << message << std::endl;
    }

    std::cout << (failures == 0 ? "All tests passed" : juce::String (failures) + " test failure(s)") << std::endl;
    return failures == 0 ? 0 : 1;
}
