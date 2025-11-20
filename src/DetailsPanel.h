#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class TagComponent : public juce::Component
{
public:
    TagComponent(const juce::String& tagText, bool addButton = false)
        : text(tagText), isAddButton(addButton){}

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();

        if (isAddButton)
        {
            g.setColour(juce::Colour(0x40D2C7E6));
            g.drawRoundedRectangle(bounds.reduced(0.5f), 6.0f, 1.0f);
        }
        else
        {
            g.setColour(juce::Colour(0xFF2A1E4A));
            g.fillRoundedRectangle(bounds, 6.0f);
        }

        g.setColour(isAddButton ? juce::Colour(0xFFD2C7E6) : juce::Colour(0xFFD2C7E6));
        g.setFont(13.0f);
        g.drawFittedText(text, getLocalBounds().reduced(4), juce::Justification::centred, 1);
    }

    void resized() override {}

private:
    juce::String text;
    bool isAddButton;
};

class DetailsPanelComponent : public juce::Component
{
public:
    DetailsPanelComponent()
    {
        titleLabel.setText("Details", juce::dontSendNotification);
        titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        titleLabel.setFont(juce::Font(20.0f, juce::Font::bold));
        addAndMakeVisible(titleLabel);

        closeButton.setButtonText("×");
        closeButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        closeButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        closeButton.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible(closeButton);

        addAndMakeVisible(preview);

        previewImage = juce::ImageCache::getFromMemory(BinaryData::juce_icon_png, BinaryData::juce_icon_pngSize);
        preview.setImage(previewImage);
        preview.setImagePlacement(juce::RectanglePlacement::fillDestination);

        fileNameLabel.setText("Mountain_Landscape.jpg", juce::dontSendNotification);
        fileNameLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        fileNameLabel.setFont(juce::Font(16.0f, juce::Font::mediumWeight));
        addAndMakeVisible(fileNameLabel);

        openButton.setButtonText("Open");
        openButton.setColour(juce::TextButton::buttonColourId, primaryColour);
        openButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        revealButton.setButtonText("Reveal");
        revealButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        revealButton.setColour(juce::TextButton::textColourOffId, primaryColour);
        revealButton.setColour(juce::TextButton::buttonOnColourId, primaryColour.darker(0.1f));
        addAndMakeVisible(openButton);
        addAndMakeVisible(revealButton);

        tagsTitle.setText("Tags", juce::dontSendNotification);
        tagsTitle.setColour(juce::Label::textColourId, mutedColour);
        tagsTitle.setFont(juce::Font(14.0f, juce::Font::bold));
        addAndMakeVisible(tagsTitle);

        generalTitle.setText("General", juce::dontSendNotification);
        generalTitle.setColour(juce::Label::textColourId, mutedColour);
        generalTitle.setFont(juce::Font(14.0f, juce::Font::bold));
        addAndMakeVisible(generalTitle);

        imagePropsTitle.setText("Image Properties", juce::dontSendNotification);
        imagePropsTitle.setColour(juce::Label::textColourId, mutedColour);
        imagePropsTitle.setFont(juce::Font(14.0f, juce::Font::bold));
        addAndMakeVisible(imagePropsTitle);

        exifTitle.setText("EXIF Data", juce::dontSendNotification);
        exifTitle.setColour(juce::Label::textColourId, mutedColour);
        exifTitle.setFont(juce::Font(14.0f, juce::Font::bold));
        addAndMakeVisible(exifTitle);

        tagNature = std::make_unique<TagComponent>("Nature");
        tagPhoto = std::make_unique<TagComponent>("Photography");
        tagAdd = std::make_unique<TagComponent>("+ Add", true);
        addAndMakeVisible(*tagNature);
        addAndMakeVisible(*tagPhoto);
        addAndMakeVisible(*tagAdd);

        setupInfoLabel(locationLabel, "/Users/Photos/Mountain_Landscape.jpg");
        setupInfoLabel(createdLabel, "Oct 28, 2025");
        setupInfoLabel(modifiedLabel, "Nov 15, 2025");
        setupInfoLabel(sizeLabel, "4.2 MB");

        setupInfoLabel(dimensionsLabel, "4032 x 3024");
        setupInfoLabel(colorProfileLabel, "sRGB IEC61966-2.1");

        setupInfoLabel(cameraLabel, "Canon EOS R5");
        setupInfoLabel(lensLabel, "RF 24-70mm f/2.8L IS USM");
        setupInfoLabel(isoLabel, "100");
        setupInfoLabel(shutterLabel, "1/250");
        setupInfoLabel(apertureLabel, "f/8");
        setupInfoLabel(focalLabel, "35mm");

        addAndMakeVisible(locationLabel);
        addAndMakeVisible(createdLabel);
        addAndMakeVisible(modifiedLabel);
        addAndMakeVisible(sizeLabel);

        addAndMakeVisible(dimensionsLabel);
        addAndMakeVisible(colorProfileLabel);

        addAndMakeVisible(cameraLabel);
        addAndMakeVisible(lensLabel);
        addAndMakeVisible(isoLabel);
        addAndMakeVisible(shutterLabel);
        addAndMakeVisible(apertureLabel);
        addAndMakeVisible(focalLabel);

        setColour(juce::Component::backgroundColourId, juce::Colour(0xFF0E0820));
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(10);

        auto headerArea = area.removeFromTop(30);
        titleLabel.setBounds(headerArea.removeFromLeft(area.proportionOfWidth(0.7f)));
        closeButton.setBounds(headerArea);

        auto previewArea = area.removeFromTop(180);
        preview.setBounds(previewArea);

        fileNameLabel.setBounds(area.removeFromTop(24));

        auto actionsArea = area.removeFromTop(32);
        auto buttonWidth = (actionsArea.getWidth() - 6) / 2;
        openButton.setBounds(actionsArea.removeFromLeft(buttonWidth));
        actionsArea.removeFromLeft(6);
        revealButton.setBounds(actionsArea.removeFromLeft(buttonWidth));

        area.removeFromTop(8);

        tagsTitle.setBounds(area.removeFromTop(20));
        auto tagsArea = area.removeFromTop(28);
        auto chipW = 80;
        tagNature->setBounds(tagsArea.removeFromLeft(chipW));
        tagsArea.removeFromLeft(6);
        tagPhoto->setBounds(tagsArea.removeFromLeft(chipW));
        tagsArea.removeFromLeft(6);
        tagAdd->setBounds(tagsArea.removeFromLeft(60));

        area.removeFromTop(6);

        generalTitle.setBounds(area.removeFromTop(20));
        locationLabel.setBounds(area.removeFromTop(18));
        createdLabel.setBounds(area.removeFromTop(18));
        modifiedLabel.setBounds(area.removeFromTop(18));
        sizeLabel.setBounds(area.removeFromTop(18));

        area.removeFromTop(10);

        imagePropsTitle.setBounds(area.removeFromTop(20));
        dimensionsLabel.setBounds(area.removeFromTop(18));
        colorProfileLabel.setBounds(area.removeFromTop(18));

        area.removeFromTop(10);

        exifTitle.setBounds(area.removeFromTop(20));
        cameraLabel.setBounds(area.removeFromTop(18));
        lensLabel.setBounds(area.removeFromTop(18));
        isoLabel.setBounds(area.removeFromTop(18));
        shutterLabel.setBounds(area.removeFromTop(18));
        apertureLabel.setBounds(area.removeFromTop(18));
        focalLabel.setBounds(area.removeFromTop(18));
    }


    std::function<void()> onClose;

private:
    void setupInfoLabel(juce::Label& lbl, const juce::String& text)
    {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setColour(juce::Label::textColourId, juce::Colours::white);
        lbl.setFont(juce::Font(14.0f));
    }

    juce::Colour primaryColour = juce::Colour(0xFF7E5BEF);
    juce::Colour mutedColour   = juce::Colour(0xFFB5ABC9);

    juce::Label titleLabel;
    juce::TextButton closeButton;
    juce::ImageComponent preview;
    juce::Image previewImage;
    juce::Label fileNameLabel;
    juce::TextButton openButton, revealButton;
    juce::Label tagsTitle, generalTitle, imagePropsTitle, exifTitle;
    std::unique_ptr<TagComponent> tagNature;
    std::unique_ptr<TagComponent> tagPhoto;
    std::unique_ptr<TagComponent> tagAdd;

    juce::Label locationLabel, createdLabel, modifiedLabel, sizeLabel;

    juce::Label dimensionsLabel, colorProfileLabel;

    juce::Label cameraLabel, lensLabel, isoLabel, shutterLabel, apertureLabel, focalLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DetailsPanelComponent)
};