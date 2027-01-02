#include "UI/TopBar.h"
#include "UI/EditorBase.h"
#include "UI/OmegaLookAndFeel.h"
#include "UI/Theme.h"

namespace omega::ui
{
TopBar::TopBar (ProcessorBase& p, StatusBar& status) : presets (p.getPresets(), status), processor (p), outputs ({}, status)
{
    setInterceptsMouseClicks (false, true);
    presets.setBounds (selectorBounds (size::topBarHeight));
    addAndMakeVisible (presets);

    // The standalone app has one output, the sound card's.
    if (p.numSeparateOutputs() == 0 || p.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
        return;
    outputs.onClick = [this] { processor.setSeparateOutputs (! processor.usesSeparateOutputs()); timerCallback(); };
    outputs.setHint ([this]
    {
        return processor.usesSeparateOutputs() ? "OUTPUTS:  each sound goes to its own output, where the DAW has that output on; the rest stay in the mix  |  click for one mix"
                                               : "OUTPUTS:  one mix  |  click to give each sound an output of its own, and switch those outputs on in the DAW";
    });
    outputs.setBounds (size::outputsX, (size::topBarHeight - size::presetBarHeight) / 2, size::outputsWidth, size::presetBarHeight);
    addAndMakeVisible (outputs);
    timerCallback();
    startTimerHz (5);
}

void TopBar::timerCallback()
{
    outputs.setText (processor.usesSeparateOutputs() ? "OUTPUTS: SEPARATE" : "OUTPUTS: MIX");
    outputs.setLit (processor.usesSeparateOutputs());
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
