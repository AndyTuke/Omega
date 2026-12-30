#pragma once

#include "UI/PanelControls.h"

#include <functional>
#include <vector>

namespace omega::ui
{
// Rows of square rubber pads, each with a frame of light in any colour. Pressed, held with the right button, or dragged
// across. The panel's face shows the rubber itself; this is only the light. What a pad means is its owner's affair.
class PadGrid : public juce::Component
{
public:
    PadGrid (StatusBar&, int columns, int rows, float padSize); // its bounds are divided evenly; a pad stands in the middle of each part

    std::function<void (int column, int row, bool secondary)> onDown;
    std::function<void (int column, int row)> onDrag; // on to another pad, the button still down
    std::function<void()> onUp;
    std::function<juce::String (int column, int row)> hint;

    void setColour (int column, int row, juce::Colour); // black: not lit

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> cell (int column, int row) const;
    bool padAt (juce::Point<int>, int& column, int& row) const;
    void announce();

    StatusBar& status;
    const int columns, rows;
    const float padSize;
    std::vector<juce::Colour> colours;
    int column = -1, row = -1; // under the mouse, or the last one pressed
    bool isDown = false;
};
} // namespace omega::ui
