#pragma once

#include "Plugin/ProcessorBase.h"
#include "UI/PresetBar.h"

namespace omega::ui
{
// The bar along the top of every Omega window, above the panel and never over it: the preset selector in the middle, the
// version on the right and, for a plugin of several sounds, OUTPUTS on the left, in the same places in every device and in the rack.
class TopBar : public juce::Component, private juce::Timer
{
public:
    TopBar (ProcessorBase&, StatusBar&);

    void paint (juce::Graphics& g) override { paintBar (g, getWidth()); }

    static juce::Rectangle<int> selectorBounds (int barHeight); // the preset selector's place on a bar or a rack's rail
    static void paintBar (juce::Graphics&, int width);          // the rail and the version text

    PresetBar presets;

private:
    void timerCallback() override; // a project that is loaded may change it
    ProcessorBase& processor;
    BarButton outputs; // one mix, or each sound to its own output
};
} // namespace omega::ui
