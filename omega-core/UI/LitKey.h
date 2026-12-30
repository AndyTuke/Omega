#pragma once

#include "UI/PanelControls.h"

#include <functional>

namespace omega::ui
{
// A flat rubber key with its signs lit from below in two colours, one for each of its meanings, and perhaps a frame of light.
// The panel's face shows the rubber itself; this is only the light. What it draws is its owner's affair.
class LitKey : public juce::Component
{
public:
    explicit LitKey (StatusBar& bar) : status (bar) {}

    std::function<void (bool secondary)> onDown;
    std::function<void()> onUp;
    std::function<void (juce::Point<int>)> onDrag; // the left button still down; where, from this key's top left corner
    std::function<juce::String()> hint;
    std::function<void (juce::Graphics&, juce::Rectangle<float> face, juce::Colour sign, juce::Colour second)> drawSigns;

    void setLight (juce::Colour frame, juce::Colour sign, juce::Colour second); // a clear frame: none

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { announce(); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }

private:
    void announce() { if (hint) status.show (hint()); }
    StatusBar& status;
    juce::Colour frame, sign, second;
    bool isDown = false;
};

// A knob that turns for ever and can be pushed: it says how far it was turned, and shows nothing itself, as the original.
class TurningKnob : public juce::Component
{
public:
    explicit TurningKnob (StatusBar& bar) : status (bar) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }

    std::function<void (int by)> onTurn;
    std::function<void()> onPush; // clicked without turning it
    std::function<juce::String()> hint;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { announce(); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }
    bool hitTest (int x, int y) override;

private:
    void announce() { if (hint) status.show (hint()); }
    void turn (int by);
    static constexpr int pixelsPerClick = 6;
    StatusBar& status;
    int turned = 0; // clicks of this drag so far
    bool hasTurned = false;
    float wheel = 0.0f;
};
} // namespace omega::ui
