// SPDX-FileCopyrightText: 2025-2026 Benjamin Høj
// SPDX-License-Identifier: AGPL-3.0-or-later

/*
    ColoursPalette
    ----------------
    Defines a set of colours used throughout the user interface.
*/

#pragma once

#include <JuceHeader.h>

namespace ColoursPalette
{
    static const juce::Colour background          = juce::Colour (0xFF0E0420); // dark purple
    static const juce::Colour sidebarBackground   = juce::Colour (0xFF10051F); // slightly darker
    static const juce::Colour toolbarBackground   = juce::Colour (0xFF14092A);
    static const juce::Colour cardBackground      = juce::Colour (0xFF1A0D37);
    static const juce::Colour highlight           = juce::Colour (0xFF7B33FF); // purple accent
    static const juce::Colour titleBar            = juce::Colour (0xFF351A6E); // muted accent, window title bar
    static const juce::Colour textMain            = juce::Colour (0xFFE5E5E5);
    static const juce::Colour hintText            = juce::Colour (0xFFb7b7b7);
    static const juce::Colour textSecondary       = juce::Colour (0xFF9B8CB3);
    static const juce::Colour searchBoxBackground = juce::Colour (0xFF211241);
    static const juce::Colour searchBoxOutline    = juce::Colour (0xFF2D1C5A);
    static const juce::Colour transparent         = juce::Colour::fromHSV(0.0f, 0.5f, 0.3f, 0.0f); // alpha
    static const juce::Colour tagColour           = juce::Colour(42, 30, 74); //This was supposed to be juce::Colour(41, 29, 74), but juce seems to have an issue?
    static const juce::Colour tagAddColour        = juce::Colour::fromRGBA(210, 199, 230, 64);
    static const juce::Colour tagText             = juce::Colour (0xFFD2C7E6);
    static const juce::Colour panelBackground     = juce::Colour (0xFF0E0820);
    static const juce::Colour panelTitleBar       = toolbarBackground;           // "Details" header, matches the toolbar
    static const juce::Colour panelMuted          = juce::Colour (0xFFB5ABC9);
    static const juce::Colour primaryButton       = juce::Colour (0xFF7E5BEF);
    static const juce::Colour warning             = juce::Colour (0xFFF2B33D); // AI-edited
    static const juce::Colour danger              = juce::Colour (0xFFFF6B8B); // AI-generated
    static const juce::Colour ok                  = juce::Colour (0xFF6FD3A0); // no indicators
}