#pragma once

#include "UI/PanelControls.h"

#include <array>
#include <functional>
#include <utility>

namespace omega::ui
{
// An upright stereo meter made of small lights behind a smoked window (docs/design-ui-family.md, "Level meter"). It is
// given the two highest peaks since it last asked, and a law from decibels to a place, so it can share a fader's scale.
// Whoever owns it calls advance() some 30 times a second while it shows. A click clears the peak it holds.
class LevelMeter : public juce::Component
{
public:
    using Peaks = std::pair<float, float>; // left and right, 1 being full scale
    LevelMeter (StatusBar&, juce::String name, std::function<Peaks()> takePeaks, std::function<float (float dB)> placeOf, bool wide = false);

    // The window over a travel from top to bottom.
    static juce::Rectangle<int> boundsFor (int centreX, int top, int bottom, bool wide);

    void advance (double seconds);
    void restart(); // forget what came while nobody looked

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { status.show (hint()); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }

private:
    static constexpr float silent = -200.0f;
    static constexpr int over = 4; // the window goes on past the travel
    struct Side
    {
        float now = silent, held = silent; // dB
        double heldFor = 0.0;
        int lit = 0, mark = -1; // lights on from the bottom; the held one
    };
    int numLights() const;
    juce::Rectangle<float> light (int side, int index) const;
    int lightAt (float dB) const; // how many lights a level reaches
    juce::String hint() const;

    StatusBar& status;
    juce::String name;
    std::function<Peaks()> take;
    std::function<float (float)> place;
    const bool wide;
    std::array<Side, 2> sides;
    float highest = silent; // since it was last cleared
};
} // namespace omega::ui
