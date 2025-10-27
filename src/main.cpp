// Main.cpp
#include <juce_gui_extra/juce_gui_extra.h>

struct ThemedLnF : juce::LookAndFeel_V4 {
  ThemedLnF() {
    setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xFF1E2024));
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF2E7D32));
    setColour(juce::TextButton::textColourOnId, juce::Colours::white);
  }
};

struct MainComp : juce::Component {
  juce::TextButton btn{"Hello"};
  MainComp() { addAndMakeVisible(btn); setSize(400, 200); } // set a size so the window knows how big to be
  void resized() override { btn.setBounds(getLocalBounds().reduced(20)); }
};

class MainWindow : public juce::DocumentWindow {
  ThemedLnF lnf;
public:
  MainWindow() : DocumentWindow("MyJuceApp",
                                juce::Colours::black,
                                allButtons)
  {
    juce::LookAndFeel::setDefaultLookAndFeel(&lnf);
    setUsingNativeTitleBar(true);
    setContentOwned(new MainComp(), true); // let the window own the component
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
  }

  ~MainWindow() override {
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr); // avoid dangling LnF ptr
  }

  void closeButtonPressed() override {
    juce::JUCEApplication::getInstance()->systemRequestedQuit();
  }
};

class App : public juce::JUCEApplication {
public:
  const juce::String getApplicationName() override    { return "MyJuceApp"; }
  const juce::String getApplicationVersion() override { return "1.0.0"; } // <-- REQUIRED
  bool moreThanOneInstanceAllowed() override          { return true; }    // optional

  void initialise(const juce::String&) override {
    mainWindow = std::make_unique<MainWindow>(); // keep it alive
  }

  void shutdown() override {
    mainWindow = nullptr; // clean up
  }

private:
  std::unique_ptr<MainWindow> mainWindow; // <-- own your window
};

START_JUCE_APPLICATION(App)
