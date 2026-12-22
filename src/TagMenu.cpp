// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "TagMenu.h"
#include "ColoursPalette.h"
#include "Metadata.h"

namespace
{
    /** A ticked/unticked tag row that toggles on click without closing the menu. */
    class TagToggleItem : public juce::PopupMenu::CustomComponent
    {
    public:
        TagToggleItem (FileEntryPtr e, juce::String t, std::function<void()> changed)
            : CustomComponent (false), entry (std::move (e)), tag (std::move (t)), onChanged (std::move (changed))
        {
        }

        void getIdealSize (int& idealWidth, int& idealHeight) override
        {
            getLookAndFeel().getIdealPopupMenuItemSize (getLabel(), false, -1, idealWidth, idealHeight);
        }

        void paint (juce::Graphics& g) override
        {
            getLookAndFeel().drawPopupMenuItem (g, getLocalBounds(), false, true, isItemHighlighted(),
                                                isTicked(), false, getLabel(), {}, nullptr,
                                                failed ? &ColoursPalette::warning : nullptr);
        }

        void mouseUp (const juce::MouseEvent& e) override
        {
            if (! getLocalBounds().contains (e.getPosition()))
                return;

            const bool ok = isTicked() ? Metadata::removeTag (entry->file, tag)
                                       : Metadata::addTag (entry->file, tag);
            failed = ! ok;
            if (ok)
            {
                entry->tags = Metadata::readTags (entry->file);
                if (onChanged)
                    onChanged();
            }
            repaint();
        }

    private:
        bool isTicked() const { return entry->tags.contains (tag, true); }

        juce::String getLabel() const { return failed ? tag + "  (couldn't save)" : tag; }

        FileEntryPtr entry;
        juce::String tag;
        std::function<void()> onChanged;
        bool failed = false;
    };
}

void TagMenu::show (juce::Component& target,
                    const FileEntryPtr& entry,
                    const juce::StringArray& knownTags,
                    std::function<void()> onChanged,
                    std::function<void()> onNewTag)
{
    auto tags = knownTags;
    tags.addArray (entry->tags);
    tags = Metadata::cleanTags (tags);
    tags.sortNatural();

    juce::PopupMenu menu;
    constexpr int newTagId = 1;

    if (onNewTag)
    {
        menu.addItem (newTagId, "New tag...");
        menu.addSeparator();
    }

    if (tags.isEmpty())
        menu.addItem (juce::PopupMenu::Item ("No tags seen yet").setEnabled (false));

    for (auto& tag : tags)
        menu.addCustomItem (-1, std::make_unique<TagToggleItem> (entry, tag, onChanged), nullptr, tag);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&target).withMousePosition(),
                        [onNewTag] (int result)
                        {
                            if (result == newTagId && onNewTag)
                                onNewTag();
                        });
}
