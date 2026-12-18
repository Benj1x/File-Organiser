// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
  ==============================================================================

    This file contains the basic startup code for a JUCE application.

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MainComponent.h"
#include "AppLookAndFeel.h"
#include "BinaryData.h"
#include "ColoursPalette.h"
#include "Metadata.h"

//==============================================================================
class FileorganiserApplication  : public juce::JUCEApplication
{
public:
    //==============================================================================
    FileorganiserApplication() {}

    const juce::String getApplicationName() override       { return ProjectInfo::projectName; }
    const juce::String getApplicationVersion() override    { return ProjectInfo::versionString; }
    bool moreThanOneInstanceAllowed() override             { return false; }

    //==============================================================================
    void initialise (const juce::String& commandLine) override
    {
        Metadata::initialise();
        juce::LookAndFeel::setDefaultLookAndFeel (&lookAndFeel);

        // Optional first argument: the folder to open.
        juce::File startDir;
        const auto args = getCommandLineParameterArray();
        if (! args.isEmpty() && juce::File::isAbsolutePath (args[0]))
            startDir = juce::File (args[0]);
        juce::ignoreUnused (commandLine);

        mainWindow.reset (new MainWindow (getApplicationName(), startDir));
    }

    void shutdown() override
    {
        mainWindow = nullptr;
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    }

    void systemRequestedQuit() override
    {
        quit();
    }

    //==============================================================================
    /*
        This class implements the desktop window that contains an instance of
        our MainComponent class.
    */
    class MainWindow    : public juce::DocumentWindow
    {
    public:
        MainWindow (juce::String name, const juce::File& startDir)
            : DocumentWindow (name,
                              ColoursPalette::background,
                              DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (false); // custom title bar, drawn by AppLookAndFeel
            setTitleBarHeight (36);
            setIcon (juce::ImageCache::getFromMemory (BinaryData::icon256_png, BinaryData::icon256_pngSize));
            setContentOwned (new MainComponent (startDir), true);
            
            setResizable (true, false); // drag any edge to resize
            setResizeLimits (640, 420, 10000, 10000);
            centreWithSize (1100, 720);

            setVisible (true);
        }

        void closeButtonPressed() override
        {
            // This is called when the user tries to close this window. Here, we'll just
            // ask the app to quit when this happens, but you can change this to do
            // whatever you need.
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

        /* Note: Be careful if you override any DocumentWindow methods - the base
           class uses a lot of them, so by overriding you might break its functionality.
           It's best to do all your work in your content component instead, but if
           you really have to override any DocumentWindow methods, make sure your
           subclass also calls the superclass's method.
        */

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

private:
    AppLookAndFeel lookAndFeel; // declared first so it outlives the window
    std::unique_ptr<MainWindow> mainWindow;
};

//==============================================================================
// This macro generates the main() routine that launches the app.
START_JUCE_APPLICATION (FileorganiserApplication)
//==============================================================================