#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace omega::ui
{
// The one look every Omega control shares: black knobs with a tick ring and a pointer, and the panel they stand on.
class OmegaLookAndFeel : public juce::LookAndFeel_V4
{
public:
    OmegaLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float position,
                           float startAngle, float endAngle, juce::Slider&) override;

    // What is printed round a knob: nothing (but the middle mark of one that goes both ways), eleven
    // marks, those with fine marks between, or the marks inside a circle. Automatic: fine round a big
    // knob, nothing round a small one. Kept in the slider's property of this name.
    enum class Scale { automatic, none, marks, fine, ring };
    static inline const juce::Identifier scaleProperty { "omegaScale" };

    // The shadow of a knob drawRotarySlider draws `outer` from its centre to the ends of its ticks.
    static void drawKnobShadow (juce::Graphics&, juce::Point<float> centre, float outer, const juce::Slider&);

    // The black panel between its walnut cheeks (cheek wide each side), filling width x height from
    // the top left. Every Omega panel and plate, at any height.
    static void drawPanelBackdrop (juce::Graphics& g, int width, int height, int cheek, bool withScrews = true);
    // The title, its rule and two subtitle lines from titleTopLeft, and the mark centred on markX
    // (its box from markY - 8, 46 high).
    static void drawPanelTitle (juce::Graphics& g, const juce::String& title, const juce::String& subTop,
                                const juce::String& subBottom, juce::Point<int> titleTopLeft, int markX, int markY);
};
} // namespace omega::ui
