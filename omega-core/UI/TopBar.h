#pragma once

#include "UI/PresetBar.h"

namespace omega::ui
{
// The bar along the top of every Omega window, above the panel and never over it: the preset selector in the middle and
// the version on the right, in the same places in every device and in the rack.
class TopBar : public juce::Component
{
public:
    TopBar (PresetManager&, StatusBar&);

    void paint (juce::Graphics& g) override { paintBar (g, getWidth()); }

    static juce::Rectangle<int> selectorBounds (int barHeight); // the preset selector's place on a bar or a rack's rail
    static void paintBar (juce::Graphics&, int width);          // the rail and the version text

    PresetBar presets;
};
} // namespace omega::ui
