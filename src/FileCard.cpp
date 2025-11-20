#include "FileCard.h"
#include "ColoursPalette.h"

FileCard::FileCard (juce::String name, juce::String sizeText, Type type)
    : juce::Button ("FileCard"),
      filename (std::move (name)),
      filesize (std::move (sizeText)),
      fileType (type)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setWantsKeyboardFocus (true);
    setClickingTogglesState (false);
    setTriggeredOnMouseDown (false);
}

void FileCard::paintButton (juce::Graphics& g, bool isMouseOver, bool isDown)
{
    auto area = getLocalBounds().toFloat();
    const float corner = 8.0f;

    auto base = ColoursPalette::cardBackground;
    if (isDown)       base = base.darker  (0.15f);
    else if (isMouseOver) base = base.brighter(0.06f);

    g.setColour (base);
    g.fillRoundedRectangle (area, corner);

    if (hasKeyboardFocus (true))
    {
        g.setColour (ColoursPalette::highlight.withAlpha (0.6f));
        g.drawRoundedRectangle (area.reduced (1.0f), corner, 2.0f);
    }

    auto previewArea = area.removeFromTop (area.getHeight() * 0.65f).reduced (6.0f);

    juce::Colour previewColour;
    switch (fileType)
    {
        case Type::Image:  previewColour = ColoursPalette::searchBoxBackground; break;
        case Type::Video:  previewColour = ColoursPalette::highlight.withBrightness (0.5f); break;
        case Type::Folder: previewColour = ColoursPalette::highlight.withBrightness (0.35f); break;
    }
    g.setColour (previewColour);
    g.fillRoundedRectangle (previewArea, 6.0f);

    g.setColour (ColoursPalette::highlight);
    juce::Path icon;

    if (fileType == Type::Video)
    {
        icon.addTriangle (previewArea.getCentreX() - 8,  previewArea.getCentreY() - 10,
                          previewArea.getCentreX() - 8,  previewArea.getCentreY() + 10,
                          previewArea.getCentreX() + 12, previewArea.getCentreY());
    }
    else if (fileType == Type::Folder)
    {
        auto r = previewArea;
        const float h = r.getHeight() * 0.45f;
        icon.startNewSubPath (r.getX() + 4, r.getY() + h);
        icon.lineTo (r.getX() + 4, r.getBottom() - 4);
        icon.lineTo (r.getRight() - 4, r.getBottom() - 4);
        icon.lineTo (r.getRight() - 4, r.getY() + h);
        icon.lineTo (r.getX() + r.getWidth() * 0.35f, r.getY() + h);
        icon.lineTo (r.getX() + r.getWidth() * 0.25f, r.getY() + 4);
        icon.lineTo (r.getX() + 4, r.getY() + 4);
        icon.closeSubPath();
    }

    if (! icon.isEmpty())
        g.fillPath (icon);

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

bool FileCard::hitTest (int x, int y)
{
    juce::Path hit; hit.addRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    return hit.contains ((float) x, (float) y);
}

std::unique_ptr<juce::AccessibilityHandler> FileCard::createAccessibilityHandler()
{
    using juce::AccessibilityHandler;
    using juce::AccessibilityRole;
    return std::make_unique<AccessibilityHandler> (*this, AccessibilityRole::button);
}
