#include "UI/TopBar.h"
#include "UI/EditorBase.h"
#include "UI/OmegaLookAndFeel.h"
#include "UI/Theme.h"

namespace omega::ui
{
TopBar::TopBar (PresetManager& manager, StatusBar& status) : presets (manager, status)
{
    setInterceptsMouseClicks (false, true);
    presets.setBounds (selectorBounds (size::topBarHeight));
    addAndMakeVisible (presets);
}

juce::Rectangle<int> TopBar::selectorBounds (int barHeight)
{
    return { size::presetBarX, (barHeight - size::presetBarHeight) / 2, size::presetBarWidth, size::presetBarHeight };
}

void TopBar::paintBar (juce::Graphics& g, int width)
{
    OmegaLookAndFeel::drawRail (g, { 0.0f, 0.0f, (float) width, (float) size::topBarHeight });
    // Which build this is, so a test build can be told from the one before.
    g.setColour (colour::textDim);
    g.setFont (panelFont (size::versionFont, false));
    g.drawText (omega::EditorBase::versionText(), size::versionLeft, 0, width - size::cheek - 30 - size::versionLeft, size::topBarHeight, juce::Justification::centredRight, false);
}
} // namespace omega::ui
