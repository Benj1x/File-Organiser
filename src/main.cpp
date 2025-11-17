#include <JuceHeader.h>

class MainWindowApplication : public juce::JUCEApplication
{
public:
    //...
    //==============================================================================
    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow(juce::String name) : DocumentWindow(name,
                                                       juce::Colours::lightgrey,
                                                       DocumentWindow::allButtons)
        {
            centreWithSize(300, 200);
            setResizable (true, true);
            setUsingNativeTitleBar (true);  
            setVisible(true);
        }
        void closeButtonPressed() override
        {
            juce::JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
    };

private:
    std::unique_ptr<MainWindow> mainWindow;
    void initialise(const juce::String &commandLine) override
    {
        mainWindow.reset(new MainWindow(getApplicationName()));
    }
    void shutdown() override
    {
        mainWindow = nullptr;
    }
};
START_JUCE_APPLICATION(MainWindowApplication)
