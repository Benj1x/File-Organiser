// In src/main.cpp (or your JUCE Application .cpp)
#include <exiv2/exiv2.hpp>
#include <juce_gui_extra/juce_gui_extra.h>

class FileOrganiserApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "FileOrganiser"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise (const juce::String& commandLine) override
{
    juce::StringArray args;
    args.addTokens(commandLine, /* preserveQuotedStrings */ true);
    args.trim(); args.removeEmptyStrings();

    if (args.isEmpty())
    {
        juce::Logger::writeToLog("Usage: FileOrganiser <image-path>");
        return;
    }

    juce::String path = args[0];
    dumpExif(path);
    // quit(); // if you only want CLI behaviour
}


    void dumpExif(const juce::String &path)
    {
        try
        {
            auto img = Exiv2::ImageFactory::open(path.toStdString());
            if (!img)
            {
                juce::Logger::writeToLog("Exiv2: failed to open image: " + path);
                return;
            }
            img->readMetadata();
            auto &exif = img->exifData();
            if (exif.empty())
            {
                juce::Logger::writeToLog("No EXIF data.");
                return;
            }

            for (const auto &md : exif)
            {
                juce::String line = juce::String(md.key().c_str()) + " = " + md.toString().c_str();
                juce::Logger::writeToLog(line);
            }
        }
        catch (const Exiv2::Error &e)
        {
            juce::Logger::writeToLog(juce::String("Exiv2 error: ") + e.what());
        }
    }

    void shutdown() override {}
    void systemRequestedQuit() override { quit(); }
    void anotherInstanceStarted(const juce::String &) override {}
};

// This macro stays as-is:
START_JUCE_APPLICATION(FileOrganiserApplication)
