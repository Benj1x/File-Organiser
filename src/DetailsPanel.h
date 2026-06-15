/*
    DetailsPanelComponent.h

    This component implements a file details panel similar to the one shown in the
    It cotains image preview, file name, action buttons, tags
    and metadata sections.
*/

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "FileHandler.h"
#include "TagComponents.h"
#include "ColoursPalette.h"
#include "mainExif.h"

class DetailsPanelComponent : public juce::Component
{
public:
    DetailsPanelComponent()
    {
        // Title label
        titleLabel.setText("Details", juce::dontSendNotification);
        titleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        titleLabel.setFont(juce::Font(20.0f, juce::Font::bold));
        addAndMakeVisible(titleLabel);

        // Preview image
        addAndMakeVisible(preview);

        preview.setImage(juce::Image());
        preview.setImagePlacement(juce::RectanglePlacement::fillDestination);

        // File name label
        fileNameLabel.setText("If you see thsi something went wrong :(", juce::dontSendNotification);
        fileNameLabel.setColour(juce::Label::textColourId, juce::Colours::white);
        fileNameLabel.setFont(juce::Font(16.0f, juce::Font::plain));
        addAndMakeVisible(fileNameLabel);

        // Action buttons
        openButton.setButtonText("Open");
        openButton.setColour(juce::TextButton::buttonColourId, primaryColour);
        openButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
        openButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        openButton.onClick = [this]()
        {
            openFileOs(locationLabel.getText().toStdString());
        };
        // This is also an option
        //     juce::File file(path);
        //     if (file.existsAsFile())
        //     file.startAsProcess();
        addAndMakeVisible(openButton);

        revealButton.setButtonText("Reveal");
        revealButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        revealButton.setColour(juce::TextButton::textColourOffId, primaryColour);
        revealButton.setColour(juce::TextButton::buttonOnColourId, primaryColour.darker(0.1f));
        revealButton.onClick = [this]()
        {
            revealFileOs(locationLabel.getText().toStdString());
        };
        addAndMakeVisible(revealButton);

        // Section titles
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

        // Tags
        tagAdd = std::make_unique<TagComponent>("+ Add", true);
        // tagAdd->onClick()
        addAndMakeVisible(*tagAdd);

        // General info labels
        setupInfoLabel(locationLabel, "If you see thsi something went wrong :(");
        setupInfoLabel(createdLabel, "00 00 00");
        setupInfoLabel(modifiedLabel, "00 00 00");
        setupInfoLabel(sizeLabel, "0 B");

        // Image properties
        setupInfoLabel(dimensionsLabel, "0000 x 0000");
        setupInfoLabel(colorProfileLabel, "");
        setupInfoLabel(softwareLabel, "");

        // EXIF data
        setupInfoLabel(cameraLabel, "Nokia 3310");
        // setupInfoLabel(lensLabel, "bober");
        setupInfoLabel(isoLabel, "000");
        setupInfoLabel(shutterLabel, "0/000");
        setupInfoLabel(apertureLabel, "x/0");
        setupInfoLabel(focalLabel, "00mm");

        // Add general info labels
        addAndMakeVisible(locationLabel);
        addAndMakeVisible(createdLabel);
        addAndMakeVisible(modifiedLabel);
        addAndMakeVisible(sizeLabel);

        addAndMakeVisible(dimensionsLabel);
        addAndMakeVisible(colorProfileLabel);
        addAndMakeVisible(softwareLabel);

        addAndMakeVisible(cameraLabel);
        addAndMakeVisible(lensLabel);
        addAndMakeVisible(isoLabel);
        addAndMakeVisible(shutterLabel);
        addAndMakeVisible(apertureLabel);
        addAndMakeVisible(focalLabel);

        // Set our desired panel colour. Component itself doesn’t have a built‑in
        // background colour id, so we store this and paint it in paint().
        backgroundColour = juce::Colour(0xFF0E0820);
    }

    void setInfo(juce::String path, juce::String name, juce::Image image, juce::String resolution, juce::String created, juce::String edited, juce::String filesize)
    {
        fileNameLabel.setText(name, juce::dontSendNotification);
        ExifData exif;

        for (auto* tag : tTags)
        removeChildComponent(tag);
        tTags.clear(true);

        // juce::Array<juce::String> tags;
        auto [software, colorProfile, camera, iso, shutter, aperature, focal, tags] = exif.dumpExif(path);

        for (const auto &tag : tags)
        {
            tTags.add(new TagComponent(tag, false));
            addAndMakeVisible(tTags.getLast());
            juce::Logger::writeToLog("Found tag: " + tag);
            auto *btn = tTags.getLast(); // keep the pointer once

            btn->onClick = [this, path, btn]()
            {
                removeComp(path, btn);
            };
        }
        setupInfoLabel(dimensionsLabel, resolution);
        setupInfoLabel(createdLabel, created);
        setupInfoLabel(modifiedLabel, edited);
        setupInfoLabel(locationLabel, path);
        setupInfoLabel(sizeLabel, filesize);
        setupInfoLabel(softwareLabel, "Software: " + software);
        setupInfoLabel(colorProfileLabel, "Color profile: " + colorProfile);
        setupInfoLabel(cameraLabel, "Camera: " + camera);
        // setupInfoLabel(lensLabel, );
        setupInfoLabel(isoLabel, "ISO speed: " + iso);
        setupInfoLabel(shutterLabel, "Shutter speed: " + shutter);
        setupInfoLabel(apertureLabel, "Aperature value: " + aperature);
        setupInfoLabel(focalLabel, "Focal length: " + focal);
        preview.setImage(image);
        // previewImage

        resized();
        repaint();
    }

    void removeComp(juce::String path, TagComponent *tag)
    {
        ExifData exif;

        if (exif.removeTag(path, tag->getTitle()))
        {
            removeChildComponent(tag);
            tTags.remove(tTags.indexOf(tag));
            resized();
            repaint();
        }
    }

    void addTag()
    {
        // If there’s already an input field open, just focus it
        if (tagInput)
        {
            tagInput->grabKeyboardFocus();
            return;
        }

        // Create an input field. When Enter is pressed the lambda will fire.
        tagInput = std::make_unique<TagInputComponent>([this](const juce::String &text)
                                                       {
        // Remove the input when finished
        tagInput.reset();
        if (text.isNotEmpty())
        {
            ExifData exif;
            exif.writeTags(locationLabel.getText(), text);
            // Add a new TagComponent and wire up its removal callback
            auto* newTag = tTags.add (new TagComponent (text, false));
            addAndMakeVisible (newTag);
            newTag->onClick = [this, newTag]()
            {
                // Remove tag both visually and from EXIF via your existing removeComp
                removeComp (locationLabel.getText(), newTag);
            };
        }
        // Re‑layout the panel once a tag has been added or cancelled
        resized(); });

        addAndMakeVisible(*tagInput);
        tagInput->grabKeyboardFocus();
        resized(); // allocate space for the editor
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(10);
        // // Header
        // auto headerArea = area.removeFromTop(30);
        // titleLabel.setBounds(headerArea.removeFromLeft(area.proportionOfWidth(0.7f)));
        // closeButton.setBounds(headerArea);

        // Preview image
        auto previewArea = area.removeFromTop(180);
        preview.setBounds(previewArea);

        // File name
        fileNameLabel.setBounds(area.removeFromTop(24));

        // Action buttons
        auto actionsArea = area.removeFromTop(32);
        auto buttonWidth = (actionsArea.getWidth() - 6) / 2;
        openButton.setBounds(actionsArea.removeFromLeft(buttonWidth));
        actionsArea.removeFromLeft(6);
        revealButton.setBounds(actionsArea.removeFromLeft(buttonWidth));

        area.removeFromTop(8);

        // Tags section
        tagsTitle.setBounds(area.removeFromTop(20));
        auto tagsArea = area.removeFromTop(28);

        const int chipW = 80;
        for (auto *tag : tTags)
        {
            tag->setBounds(tagsArea.removeFromLeft(chipW));
            tagsArea.removeFromLeft(6);
        }

        // If we’re adding a tag, lay out the editor
        if (tagInput)
        {
            const int inputW = tagInput->getPreferredWidth();
            tagInput->setBounds(tagsArea.removeFromLeft(inputW));
            tagsArea.removeFromLeft(6);
        }

        // Now place the add button
        tagAdd->setBounds(tagsArea.removeFromLeft(60));
        tagAdd->onClick = [this]
        { addTag(); };
        area.removeFromTop(6);

        // General section
        generalTitle.setBounds(area.removeFromTop(20));
        locationLabel.setBounds(area.removeFromTop(18));
        createdLabel.setBounds(area.removeFromTop(18));
        modifiedLabel.setBounds(area.removeFromTop(18));
        sizeLabel.setBounds(area.removeFromTop(18));

        area.removeFromTop(10);
        // Image properties
        imagePropsTitle.setBounds(area.removeFromTop(20));
        dimensionsLabel.setBounds(area.removeFromTop(18));
        colorProfileLabel.setBounds(area.removeFromTop(18));
        softwareLabel.setBounds(area.removeFromTop(18));

        area.removeFromTop(10);
        // EXIF data
        exifTitle.setBounds(area.removeFromTop(20));
        cameraLabel.setBounds(area.removeFromTop(18));
        lensLabel.setBounds(area.removeFromTop(18));
        isoLabel.setBounds(area.removeFromTop(18));
        shutterLabel.setBounds(area.removeFromTop(18));
        apertureLabel.setBounds(area.removeFromTop(18));
        focalLabel.setBounds(area.removeFromTop(18));
    }

    /** Optional callback for when the close button is clicked */
    // std::function<void()> onClose;

private:
    // Colour used to fill the panel background. This is painted in paint().
    juce::Colour backgroundColour;
    // Helper to configure info labels
    void setupInfoLabel(juce::Label &lbl, const juce::String &text)
    {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setColour(juce::Label::textColourId, juce::Colours::white);
        lbl.setFont(juce::Font(14.0f));
    }

    // Colours
    juce::Colour primaryColour = juce::Colour(0xFF7E5BEF);
    juce::Colour mutedColour = juce::Colour(0xFFB5ABC9);

    // GUI components
    juce::Label titleLabel;
    // juce::TextButton closeButton;
    juce::ImageComponent preview;
    juce::Image previewImage;
    juce::Label fileNameLabel;
    juce::TextButton openButton, revealButton;
    juce::Label tagsTitle, generalTitle, imagePropsTitle, exifTitle;
    juce::OwnedArray<TagComponent> tTags;
    std::unique_ptr<TagComponent> tagAdd;
    std::unique_ptr<TagInputComponent> tagInput;

    // General labels
    juce::Label locationLabel, createdLabel, modifiedLabel, sizeLabel;

    // Image properties labels
    juce::Label dimensionsLabel, colorProfileLabel, softwareLabel;
    // EXIF labels
    juce::Label cameraLabel, lensLabel, isoLabel, shutterLabel, apertureLabel, focalLabel;

    /**
        Draws the background colour for this component. JUCE’s base Component
        doesn’t automatically fill a background, so we override paint() to
        explicitly fill with our background colour before drawing children.
    */
    void paint(juce::Graphics &g) override
    {
        g.fillAll(backgroundColour);
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DetailsPanelComponent)
};