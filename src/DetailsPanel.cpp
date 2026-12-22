// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "DetailsPanel.h"
#include "ColoursPalette.h"
#include "FileScanner.h"
#include "TagComponents.h"
#include "TagMenu.h"

//==============================================================================
/** "Key        value" row; the full value is available as a tooltip. */
class DetailsPanel::InfoRow : public juce::Component,
                              public juce::SettableTooltipClient
{
public:
    static constexpr int keyWidth = 104;

    explicit InfoRow (const juce::String& keyText) : key (keyText) {}

    void setValue (const juce::String& v, juce::Colour colour = ColoursPalette::textMain)
    {
        value = v;
        valueColour = colour;
        setTooltip (v);
        repaint();
    }

    bool hasValue() const { return value.isNotEmpty(); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds();
        g.setFont (juce::FontOptions (13.0f));
        g.setColour (ColoursPalette::panelMuted);
        g.drawText (key, r.removeFromLeft (keyWidth), juce::Justification::centredLeft, true);
        g.setColour (value.isEmpty() ? ColoursPalette::textSecondary : valueColour);
        g.drawText (value.isEmpty() ? juce::String::fromUTF8 ("\xe2\x80\x94") : value, r, juce::Justification::centredLeft, true);
    }

private:
    juce::String key, value;
    juce::Colour valueColour = ColoursPalette::textMain;
};

//==============================================================================
class DetailsPanel::Content : public juce::Component
{
public:
    Content()
    {
        preview.setImagePlacement (juce::RectanglePlacement::centred);
        addAndMakeVisible (preview);

        nameLabel.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        nameLabel.setColour (juce::Label::textColourId, juce::Colours::white);
        nameLabel.setMinimumHorizontalScale (1.0f);
        addAndMakeVisible (nameLabel);

        openButton.setColour (juce::TextButton::buttonColourId, ColoursPalette::primaryButton);
        openButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        openButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible (openButton);

        revealButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
        revealButton.setColour (juce::TextButton::textColourOffId, ColoursPalette::primaryButton.brighter (0.4f));
        revealButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible (revealButton);

        for (auto* title : { &tagsTitle, &generalTitle, &imageTitle, &cameraTitle, &aiTitle })
        {
            title->setFont (juce::FontOptions (14.0f, juce::Font::bold));
            title->setColour (juce::Label::textColourId, ColoursPalette::panelMuted);
            addAndMakeVisible (title);
        }

        statusLabel.setFont (juce::FontOptions (12.0f));
        statusLabel.setColour (juce::Label::textColourId, ColoursPalette::warning);
        addChildComponent (statusLabel);

        noTagsLabel.setFont (juce::FontOptions (13.0f));
        noTagsLabel.setColour (juce::Label::textColourId, ColoursPalette::textSecondary);
        addChildComponent (noTagsLabel);

        addAndMakeVisible (addChip);
        addAndMakeVisible (existingChip);

        for (auto* row : allRows())
            addAndMakeVisible (row);

        aiNote.setFont (juce::FontOptions (12.0f));
        aiNote.setColour (juce::Label::textColourId, ColoursPalette::textSecondary);
        aiNote.setJustificationType (juce::Justification::topLeft);
        aiNote.setText ("Based on embedded metadata only. C2PA signatures are not verified, "
                        "and missing metadata doesn't mean an image isn't AI generated.",
                        juce::dontSendNotification);
        addAndMakeVisible (aiNote);
    }

    std::vector<InfoRow*> allRows()
    {
        return { &location, &created, &modified, &size,
                 &dimensions, &colourProfile, &software, &dateTaken,
                 &camera, &lens, &iso, &exposure, &aperture, &focal,
                 &aiVerdict };
    }

    /** Positions all children for the given width and returns the needed height. */
    int layout (int width)
    {
        const int margin = 12;
        auto area = juce::Rectangle<int> (margin, margin, juce::jmax (100, width - 2 * margin), 100000);

        auto take = [&area] (int h) { return area.removeFromTop (h); };
        auto gap = [&area] (int h) { area.removeFromTop (h); };

        preview.setBounds (take (juce::jlimit (140, 280, (int) (area.getWidth() * 0.65f))));
        gap (8);
        nameLabel.setBounds (take (24));
        gap (6);

        auto buttons = take (32);
        const int buttonW = (buttons.getWidth() - 8) / 2;
        openButton.setBounds (buttons.removeFromLeft (buttonW));
        buttons.removeFromLeft (8);
        revealButton.setBounds (buttons);
        gap (14);

        // Tags: chips flow left-to-right and wrap onto new rows.
        tagsTitle.setBounds (take (20));
        gap (4);
        {
            const int rowH = 26, spacing = 6;
            int x = area.getX(), y = area.getY();

            auto place = [&] (juce::Component& c, int w)
            {
                w = juce::jmin (w, area.getWidth());
                if (x > area.getX() && x + w > area.getRight())
                {
                    x = area.getX();
                    y += rowH + spacing;
                }
                c.setBounds (x, y, w, rowH);
                x += w + spacing;
            };

            for (auto* chip : chips)
                place (*chip, chip->getPreferredWidth());

            if (tagInput != nullptr)
                place (*tagInput, tagInput->getPreferredWidth());

            if (addChip.isVisible())
                place (addChip, addChip.getPreferredWidth());

            if (existingChip.isVisible())
                place (existingChip, existingChip.getPreferredWidth());

            if (noTagsLabel.isVisible())
                place (noTagsLabel, area.getRight() - x);

            area.setTop (y + rowH);
        }

        if (statusLabel.isVisible())
        {
            gap (4);
            statusLabel.setBounds (take (18));
        }
        gap (14);

        auto section = [&] (juce::Label& title, std::initializer_list<InfoRow*> rows, bool hideEmpty)
        {
            bool any = false;
            for (auto* r : rows)
                any = any || r->hasValue();

            const bool show = any || ! hideEmpty;
            title.setVisible (show);
            if (show)
                title.setBounds (take (20));

            for (auto* r : rows)
            {
                const bool rowVisible = show && (r->hasValue() || ! hideEmpty);
                r->setVisible (rowVisible);
                if (rowVisible)
                    r->setBounds (take (20));
            }

            if (show)
                gap (12);
        };

        section (generalTitle, { &location, &created, &modified, &size }, false);
        section (imageTitle, { &dimensions, &colourProfile, &software, &dateTaken }, true);
        section (cameraTitle, { &camera, &lens, &iso, &exposure, &aperture, &focal }, true);

        aiTitle.setVisible (aiVisible);
        aiVerdict.setVisible (aiVisible);
        aiNote.setVisible (aiVisible);
        for (auto* l : aiReasons)
            l->setVisible (aiVisible);

        if (aiVisible)
        {
            aiTitle.setBounds (take (20));
            aiVerdict.setBounds (take (20));
            for (auto* l : aiReasons)
                l->setBounds (take (18).withTrimmedLeft (InfoRow::keyWidth));
            gap (4);
            aiNote.setBounds (take (48));
        }

        return area.getY() + margin;
    }

    void setAiReasons (const juce::StringArray& reasons)
    {
        aiReasons.clear();
        for (auto& r : reasons)
        {
            auto* l = aiReasons.add (new juce::Label ({}, juce::String::fromUTF8 ("\xe2\x80\xa2 ") + r));
            l->setFont (juce::FontOptions (12.0f));
            l->setColour (juce::Label::textColourId, ColoursPalette::textMain);
            l->setMinimumHorizontalScale (1.0f);
            l->setTooltip (r);
            addAndMakeVisible (l);
        }
    }

    juce::ImageComponent preview;
    juce::Label nameLabel;
    juce::TextButton openButton { "Open" }, revealButton { "Reveal" };
    juce::Label tagsTitle { {}, "Tags" }, generalTitle { {}, "General" }, imageTitle { {}, "Image Properties" },
                cameraTitle { {}, "Camera" }, aiTitle { {}, "AI Detection" };

    juce::OwnedArray<TagChip> chips;
    TagChip addChip { "+ Add", TagChip::Style::Add };
    TagChip existingChip { "+ Existing", TagChip::Style::Add };
    std::unique_ptr<TagInputComponent> tagInput;
    juce::Label statusLabel, noTagsLabel { {}, "No tags" };

    InfoRow location { "Location" }, created { "Created" }, modified { "Modified" }, size { "Size" };
    InfoRow dimensions { "Dimensions" }, colourProfile { "Colour profile" }, software { "Software" }, dateTaken { "Date taken" };
    InfoRow camera { "Camera" }, lens { "Lens" }, iso { "ISO" }, exposure { "Exposure" }, aperture { "Aperture" }, focal { "Focal length" };
    InfoRow aiVerdict { "Result" };
    juce::OwnedArray<juce::Label> aiReasons;
    juce::Label aiNote;
    bool aiVisible = false;
};

//==============================================================================
DetailsPanel::DetailsPanel() : content (std::make_unique<Content>())
{
    viewport.setViewedComponent (content.get(), false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (8);
    addAndMakeVisible (viewport);

    content->openButton.onClick = [this] { if (entry) FileScanner::openWithDefaultApp (entry->file); };
    content->revealButton.onClick = [this] { if (entry) FileScanner::revealInFileManager (entry->file); };
    content->addChip.onClick = [this] { beginAddTag(); };
    content->existingChip.setTooltip ("Add tags already used on other files");
    content->existingChip.onClick = [this]
    {
        if (entry == nullptr)
            return;

        TagMenu::show (content->existingChip, entry, getKnownTags ? getKnownTags() : juce::StringArray(), [this]
        {
            showStatus ({});
            refreshTags();
            if (onTagsChanged)
                onTagsChanged (entry);
        });
    };
}

DetailsPanel::~DetailsPanel() = default;

void DetailsPanel::paint (juce::Graphics& g)
{
    g.fillAll (ColoursPalette::panelBackground);
}

void DetailsPanel::resized()
{
    viewport.setBounds (getLocalBounds());
    const int width = getWidth() - viewport.getScrollBarThickness();
    content->setSize (width, content->layout (width));
}

void DetailsPanel::showEntry (const FileEntryPtr& newEntry)
{
    entry = newEntry;
    if (entry == nullptr)
        return;

    auto& c = *content;
    c.tagInput.reset();
    c.statusLabel.setVisible (false);
    viewport.setViewPosition (0, 0);

    c.preview.setImage (entry->thumbnail);
    c.nameLabel.setText (entry->name, juce::dontSendNotification);
    c.nameLabel.setTooltip (entry->name);

    c.location.setValue (entry->getPath());
    c.created.setValue (entry->created.toString (true, true, false));
    c.modified.setValue (entry->modified.toString (true, true, false));
    c.size.setValue (entry->getSizeText());

    for (auto* row : { &c.dimensions, &c.colourProfile, &c.software, &c.dateTaken,
                       &c.camera, &c.lens, &c.iso, &c.exposure, &c.aperture, &c.focal })
        row->setValue ({});
    c.dimensions.setValue (entry->resolution);

    canEditTags = false;
    setTags (entry->tags);

    c.aiVisible = true;
    c.aiVerdict.setValue ("Analysing...", ColoursPalette::textSecondary);
    c.setAiReasons ({});
    resized();

    // Read the full metadata off the message thread.
    const int gen = ++generation;
    juce::Component::SafePointer<DetailsPanel> safe (this);
    const auto file = entry->file;

    loader = std::jthread ([safe, gen, file] (std::stop_token stop)
    {
        auto md = Metadata::read (file);
        if (stop.stop_requested())
            return;

        juce::MessageManager::callAsync ([safe, gen, md = std::move (md)]
        {
            if (safe != nullptr && safe->generation == gen)
                safe->applyMetadata (md);
        });
    });
}

void DetailsPanel::applyMetadata (const ImageMetadata& md)
{
    auto& c = *content;

    if (md.dimensions.isNotEmpty())
        c.dimensions.setValue (md.dimensions);
    c.colourProfile.setValue (md.colourProfile);
    c.software.setValue (md.software);
    c.dateTaken.setValue (md.dateTaken);
    c.camera.setValue (md.camera);
    c.lens.setValue (md.lens);
    c.iso.setValue (md.iso);
    c.exposure.setValue (md.exposureTime);
    c.aperture.setValue (md.aperture);
    c.focal.setValue (md.focalLength);

    const auto colour = md.ai.verdict == AiAssessment::Verdict::AiGenerated ? ColoursPalette::danger
                      : md.ai.verdict == AiAssessment::Verdict::AiEdited    ? ColoursPalette::warning
                                                                            : ColoursPalette::ok;
    c.aiVerdict.setValue (md.ai.getSummary(), colour);
    c.setAiReasons (md.ai.reasons);

    // Files Exiv2 can open can (usually) store tags.
    canEditTags = md.readOk;
    if (md.readOk)
    {
        entry->tags = md.tags;
        setTags (md.tags);
    }
    else
    {
        setTags ({});
    }

    resized();
}

void DetailsPanel::setTags (const juce::StringArray& tags)
{
    auto& c = *content;
    c.chips.clear();

    for (auto& tag : tags)
    {
        auto* chip = c.chips.add (new TagChip (tag));
        // Deferred, because removing the tag rebuilds (deletes) the chip that was clicked.
        chip->onClick = [this, tag]
        {
            juce::Component::SafePointer<DetailsPanel> safe (this);
            juce::MessageManager::callAsync ([safe, tag] { if (safe != nullptr) safe->removeTag (tag); });
        };
        c.addAndMakeVisible (chip);
    }

    c.addChip.setVisible (canEditTags && c.tagInput == nullptr);
    c.existingChip.setVisible (canEditTags);
    c.noTagsLabel.setVisible (tags.isEmpty() && ! canEditTags);
    c.noTagsLabel.setText (entry != nullptr && entry->kind == FileKind::Image ? "No tags" : "This file type can't hold tags",
                           juce::dontSendNotification);
    resized();
}

void DetailsPanel::refreshTags()
{
    if (entry != nullptr)
        setTags (entry->tags);
}

void DetailsPanel::showStatus (const juce::String& message)
{
    content->statusLabel.setText (message, juce::dontSendNotification);
    content->statusLabel.setVisible (message.isNotEmpty());
    resized();
}

void DetailsPanel::removeTag (const juce::String& tag)
{
    if (entry == nullptr)
        return;

    if (! Metadata::removeTag (entry->file, tag))
    {
        showStatus ("Couldn't update the tags of this file.");
        return;
    }

    showStatus ({});
    entry->tags = Metadata::readTags (entry->file);
    setTags (entry->tags);
    if (onTagsChanged)
        onTagsChanged (entry);
}

void DetailsPanel::beginAddTag()
{
    auto& c = *content;
    if (c.tagInput != nullptr)
    {
        c.tagInput->focus();
        return;
    }

    c.tagInput = std::make_unique<TagInputComponent> ([this] (const juce::String& text) { finishAddTag (text); });
    c.addAndMakeVisible (*c.tagInput);
    c.addChip.setVisible (false);
    resized();
    c.tagInput->focus();
}

void DetailsPanel::finishAddTag (const juce::String& tag)
{
    auto& c = *content;
    c.tagInput.reset();

    if (tag.isNotEmpty() && entry != nullptr)
    {
        if (Metadata::addTag (entry->file, tag))
        {
            showStatus ({});
            entry->tags = Metadata::readTags (entry->file);
            if (onTagsChanged)
                onTagsChanged (entry);
        }
        else
        {
            showStatus ("Couldn't write tags to this file type.");
        }
    }

    setTags (entry != nullptr ? entry->tags : juce::StringArray());
}
