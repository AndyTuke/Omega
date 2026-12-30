#pragma once

#include "Audio/VolcaDrumParams.h"

#include <UI/DigitDisplay.h>

namespace omega::volcadrum
{
// The window over the panel's middle: a line of letters made of bars, what the chosen layer is made of as three rows of small
// drawings, and the tube or string. A click on a drawing chooses it.
class VolcaDrumScreen : public omega::ui::DigitDisplay
{
public:
    enum Row { sourceRow, modulatorRow, shapeRow, guideRow };
    VolcaDrumScreen (omega::ui::StatusBar&, std::function<juce::String (int row, int place)> hint, std::function<void (int way)> turned, std::function<void (int row, int place)> picked);

    void showSound (int newSound, bool string)
    {
        if (newSound == sound && string == isString)
            return;
        sound = newSound;
        isString = string;
        repaint();
    }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent& e) override { mouseMove (e); }
    void mouseMove (const juce::MouseEvent&) override;

private:
    struct Spot { int row = -1, place = 0; };
    Spot spotAt (juce::Point<float>) const; // row -1: the line of letters
    juce::Rectangle<float> boxOf (int row, int place) const;

    omega::ui::StatusBar& bar;
    std::function<juce::String (int, int)> hintFor;
    std::function<void (int, int)> onPick;
    int sound = 0;
    bool isString = false;
};
} // namespace omega::volcadrum
