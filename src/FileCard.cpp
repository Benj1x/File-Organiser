// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "FileCard.h"
#include "BinaryData.h"
#include "ColoursPalette.h"
#include "FileScanner.h"

namespace
{
    const juce::Drawable* getFolderIcon()
    {
        static std::unique_ptr<juce::Drawable> icon = []
        {
            auto xml = juce::XmlDocument::parse (juce::String::fromUTF8 (BinaryData::folder_svg, BinaryData::folder_svgSize));
            return xml != nullptr ? juce::Drawable::createFromSVG (*xml) : nullptr;
        }();
        return icon.get();
    }

    void drawDocumentPlaceholder (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& label, bool isVideo)
    {
        auto page = area.withSizeKeepingCentre (juce::jmin (area.getWidth(), area.getHeight() * 0.78f), area.getHeight());
        page = page.reduced (page.getWidth() * 0.12f, area.getHeight() * 0.06f);

        g.setColour (ColoursPalette::searchBoxBackground);
        g.fillRoundedRectangle (page, 6.0f);
        g.setColour (ColoursPalette::searchBoxOutline);
        g.drawRoundedRectangle (page, 6.0f, 1.0f);

        if (isVideo)
        {
            const auto c = page.getCentre();
            const float s = page.getWidth() * 0.18f;
            juce::Path play;
            play.addTriangle (c.x - s * 0.8f, c.y - s, c.x - s * 0.8f, c.y + s, c.x + s, c.y);
            g.setColour (ColoursPalette::highlight);
            g.fillPath (play);
        }

        if (label.isNotEmpty())
        {
            g.setColour (ColoursPalette::textSecondary);
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.drawFittedText (label.toUpperCase(), page.removeFromBottom (page.getHeight() * 0.3f).toNearestInt(),
                              juce::Justification::centred, 1);
        }
    }
}

FileCard::FileCard (FileEntryPtr e)
    : juce::Button ("FileCard"), entry (std::move (e)), subtitle (entry->getSizeText())
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setWantsKeyboardFocus (true);
    setTooltip (entry->getPath());

    onClick = [this]
    {
        if (entry->kind == FileKind::Folder)
        {
            if (onEnterFolder) onEnterFolder (entry->file);
        }
        else if (onOpenDetails)
        {
            onOpenDetails (entry);
        }
    };
}

void FileCard::setSubtitle (const juce::String& text)
{
    subtitle = text;
    repaint();
}

void FileCard::mouseDown (const juce::MouseEvent& e)
{
    // A right click shows the context menu instead of clicking the card.
    if (! e.mods.isPopupMenu())
        juce::Button::mouseDown (e);
    else if (onContextMenu)
        onContextMenu (*this);
}

void FileCard::mouseUp (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        juce::Button::mouseUp (e);
}

void FileCard::mouseDoubleClick (const juce::MouseEvent&)
{
    if (entry->kind != FileKind::Folder)
        FileScanner::openWithDefaultApp (entry->file);
}

void FileCard::paintPreview (juce::Graphics& g, juce::Rectangle<float> area)
{
    if (entry->kind == FileKind::Folder)
    {
        if (auto* icon = getFolderIcon())
            icon->drawWithin (g, area.reduced (area.getWidth() * 0.08f), juce::RectanglePlacement::centred, 1.0f);
        return;
    }

    if (entry->thumbnail.isValid())
    {
        // Keep the aspect ratio and clip to rounded corners.
        const auto& img = entry->thumbnail;
        auto target = juce::RectanglePlacement (juce::RectanglePlacement::centred)
                          .appliedTo (img.getBounds().toFloat(), area);

        juce::Graphics::ScopedSaveState state (g);
        juce::Path clip;
        clip.addRoundedRectangle (target, 6.0f);
        g.reduceClipRegion (clip);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (img, target);

        if (entry->kind == FileKind::Video)
        {
            // Small play badge so videos stand out from photos.
            const auto c = target.getCentre();
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.fillEllipse (juce::Rectangle<float> (34.0f, 34.0f).withCentre (c));
            juce::Path play;
            play.addTriangle (c.x - 5.0f, c.y - 8.0f, c.x - 5.0f, c.y + 8.0f, c.x + 9.0f, c.y);
            g.setColour (juce::Colours::white);
            g.fillPath (play);
        }
        return;
    }

    if (entry->kind == FileKind::Image && ! entry->detailsLoaded)
    {
        // Still loading: a soft placeholder block.
        g.setColour (ColoursPalette::searchBoxBackground.withAlpha (0.7f));
        g.fillRoundedRectangle (area, 6.0f);
        g.setColour (ColoursPalette::textSecondary.withAlpha (0.6f));
        g.setFont (juce::FontOptions (12.0f));
        g.drawText ("Loading...", area, juce::Justification::centred);
        return;
    }

    drawDocumentPlaceholder (g, area, entry->getExtension(), entry->kind == FileKind::Video);
}

void FileCard::paintButton (juce::Graphics& g, bool isMouseOver, bool isDown)
{
    auto area = getLocalBounds().toFloat();
    const float corner = 8.0f;

    auto base = ColoursPalette::cardBackground;
    if (isDown)
        base = base.darker (0.15f);
    else if (isMouseOver)
        base = base.brighter (0.06f);

    g.setColour (base);
    g.fillRoundedRectangle (area, corner);

    if (hasKeyboardFocus (true))
    {
        g.setColour (ColoursPalette::highlight.withAlpha (0.6f));
        g.drawRoundedRectangle (area.reduced (1.0f), corner, 2.0f);
    }

    auto previewArea = area.removeFromTop (area.getHeight() * 0.68f).reduced (8.0f);
    paintPreview (g, previewArea);

    // Tag count badge in the top-right corner of the preview.
    if (! entry->tags.isEmpty())
    {
        const auto text = juce::String (entry->tags.size()) + (entry->tags.size() == 1 ? " tag" : " tags");
        juce::Rectangle<float> badge (0, 0, 14.0f + 6.0f * (float) text.length(), 18.0f);
        badge.setPosition (previewArea.getRight() - badge.getWidth() - 4.0f, previewArea.getY() + 4.0f);
        g.setColour (ColoursPalette::tagColour.withAlpha (0.92f));
        g.fillRoundedRectangle (badge, 9.0f);
        g.setColour (ColoursPalette::textMain);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (text, badge, juce::Justification::centred);
    }

    auto textArea = area.reduced (8.0f, 2.0f);
    g.setColour (ColoursPalette::textMain);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (entry->name, textArea.removeFromTop (20.0f), juce::Justification::centredLeft, true);

    g.setColour (ColoursPalette::textSecondary);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (subtitle, textArea.removeFromTop (16.0f), juce::Justification::centredLeft, true);
}

bool FileCard::hitTest (int x, int y)
{
    juce::Path hit;
    hit.addRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    return hit.contains ((float) x, (float) y);
}
