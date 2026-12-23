#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace omega::ui
{
// The one look every Omega control shares: dark knobs with a tick ring and a pointer.
class OmegaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OmegaLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider&) override;

    // A two- or three-position chrome bat toggle seen from above, centred on `centre`. Position 0 is
    // up; with three positions 1 is the middle (the bat points at the viewer) and 2 is down.
    static void drawToggleSwitch (juce::Graphics&, juce::Point<float> centre, int positions, int position);

    // The black panel between its walnut cheeks (cheek wide each side), filling width x height from
    // the top left. Every Omega panel and plate, at any height.
    static void drawPanelBackdrop (juce::Graphics&, int width, int height, int cheek);
    // A panel screw: a black head with a cross slot.
    static void drawScrew (juce::Graphics&, juce::Point<float> centre, float radius);
};
} // namespace omega::ui
