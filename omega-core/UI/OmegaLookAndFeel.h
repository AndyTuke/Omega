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
};
} // namespace omega::ui
