#include "FileCard.h"
#include "ColoursPalette.h"
#include "mainExif.h"
#include <memory>

namespace
{
    juce::Image createImageFromSVG (const void* data, int dataSize,
                                    int width, int height)
    {
        auto svgString = juce::String::fromUTF8 (static_cast<const char*> (data),
                                                 dataSize);

        std::unique_ptr<juce::XmlElement> svgXml (juce::XmlDocument::parse (svgString));
        if (svgXml == nullptr)
            return {};

        std::unique_ptr<juce::Drawable> drawable (juce::Drawable::createFromSVG (*svgXml));
        if (drawable == nullptr)
            return {};

        juce::Image image (juce::Image::ARGB, width, height, true);
        juce::Graphics g (image);

        drawable->drawWithin (g,
                              image.getBounds().toFloat(),
                              juce::RectanglePlacement::centred,
                              1.0f);

        return image;
    }

    juce::Image getFolderIcon()
    {
        static juce::Image folderIcon = createImageFromSVG (
            BinaryData::folder_svg,
            BinaryData::folder_svgSize,
            256, 256   
        );

        return folderIcon;
    }
}


FileCard::FileCard(juce::String name, juce::String sizeText, juce::String path, juce::String resolution, juce::String createdAt, juce::String lastEdit, Type type, std::optional<juce::Image> image)
    : juce::Button("FileCard"), filename(std::move(name)), filesize(std::move(sizeText)), filePath(std::move(path)), res(std::move(resolution)), 
    created(std::move(createdAt)), edited(std::move(lastEdit)), fileType(type), tempThumbnail(std::move(image))
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setWantsKeyboardFocus(true);
    setClickingTogglesState(false);

    if (fileType == Type::Folder)
    {
        // Always use the SVG folder icon
        thumbnail = getFolderIcon();
    }
    else {
        thumbnail = *tempThumbnail;
    }

    //reusable click handler
    onClick = [this]
    {
        if (fileType == Type::Folder){
            if (onFolder) onFolder(filePath);
        } 
        else
        {
            if (onOpen) onOpen(filePath, filename, thumbnail, res, created, edited, filesize);
        }
    };
}
void FileCard::paintButton (juce::Graphics& g, bool isMouseOver, bool isDown)
{
    auto area   = getLocalBounds().toFloat();
    const float corner = 8.0f;

    // --- Card background with hover/press feedback ---
    auto base = ColoursPalette::cardBackground;
    if (isDown)           base = base.darker  (0.15f);
    else if (isMouseOver) base = base.brighter(0.06f);

    g.setColour (base);
    g.fillRoundedRectangle (area, corner);

    // --- Focus ring (keyboard tab) ---
    if (hasKeyboardFocus (true))
    {
        g.setColour (ColoursPalette::highlight.withAlpha (0.6f));
        g.drawRoundedRectangle (area.reduced (1.0f), corner, 2.0f);
    }

    // --- Preview area (≈65% height) ---
    auto previewArea = area.removeFromTop (area.getHeight() * 0.65f).reduced (6.0f);

    juce::Colour previewColour;
    // switch (fileType)
    // {
    //     case Type::Image:  previewColour = ColoursPalette::searchBoxBackground; break;
    //     case Type::Video:  previewColour = ColoursPalette::highlight.withBrightness (0.5f); break;
    //     case Type::Folder: previewColour = ColoursPalette::highlight.withBrightness (0.35f); break;
    // }

    //g.setColour (previewColour);
    //g.fillRoundedRectangle (previewArea, 6.0f);
    if (fileType == Type::Folder)
    {
        g.drawImage(thumbnail, previewArea*0.5, juce::RectanglePlacement::centred);
    } else{
        g.drawImage(thumbnail, previewArea);
    }

    // --- Icon overlay (video/play triangle or folder shape) ---
    g.setColour (ColoursPalette::highlight);
    juce::Path icon;

    // if (fileType == Type::Video)
    // {
    //     icon.addTriangle (previewArea.getCentreX() - 8,  previewArea.getCentreY() - 10,
    //                       previewArea.getCentreX() - 8,  previewArea.getCentreY() + 10,
    //                       previewArea.getCentreX() + 12, previewArea.getCentreY());
    // }
    // else if (fileType == Type::Folder)
    // {
    //     auto r = previewArea;
    //     const float h = r.getHeight() * 0.45f;
    //     icon.startNewSubPath (r.getX() + 4, r.getY() + h);
    //     icon.lineTo (r.getX() + 4,             r.getBottom() - 4);
    //     icon.lineTo (r.getRight() - 4,         r.getBottom() - 4);
    //     icon.lineTo (r.getRight() - 4,         r.getY() + h);
    //     icon.lineTo (r.getX() + r.getWidth() * 0.35f, r.getY() + h);
    //     icon.lineTo (r.getX() + r.getWidth() * 0.25f, r.getY() + 4);
    //     icon.lineTo (r.getX() + 4,             r.getY() + 4);
    //     icon.closeSubPath();
    // }

    if (! icon.isEmpty())
        g.fillPath (icon);

    // --- Text (filename + size) ---
    auto textArea = area.reduced (6.0f);
    g.setColour (ColoursPalette::textMain);
    g.setFont (14.0f);
    g.drawFittedText (filename, textArea.removeFromTop (20).toNearestInt(),
                      juce::Justification::left, 1);

    g.setColour (ColoursPalette::textSecondary);
    g.setFont (12.0f);
    g.drawFittedText (filesize, textArea.removeFromTop (16).toNearestInt(),
                      juce::Justification::left, 1);
}

bool FileCard::nameMatchesSearch(const juce::String& query) const{
    if (query.isEmpty())
        return true;

    return filename.containsIgnoreCase(query);
};

bool FileCard::tagMatchesSearch(const juce::String& query) const{
    if (query.isEmpty())
        return true;
    ExifData exif;
    //auto tags = exif.getTags(filePath); //We need to get tags of files in the dir, not on the path that in this case is nothing
    for(const auto& tag : tags){
        if (tag.containsIgnoreCase(query))
            return true;
    }
    return false;
}


bool FileCard::hitTest (int x, int y)
{
    juce::Path hit; hit.addRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    return hit.contains ((float) x, (float) y);
}
