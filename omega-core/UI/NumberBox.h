#pragma once

#include "UI/PanelControls.h"

namespace omega::ui
{
// A number in a black display on a window's top bar, as the preset's name is. Drag up or down or scroll to change it (with
// Shift, finely), double-click to type it. Locked, it only shows its number.
class NumberBox : public juce::Component
{
public:
    // steps: what one step is, and one with Shift held. The unit is printed after the number.
    struct Range { double lowest, highest, step, fineStep; int decimals; const char* unit; };
    NumberBox (Range, StatusBar&);

    std::function<void (double)> onChange;           // by hand, already within the range
    std::function<void (bool started)> onGesture;    // round one or more changes
    std::function<void()> onTyped;                   // typing is over: the window takes the keyboard back
    void setHint (std::function<juce::String()> f) { hint = std::move (f); }

    void show (double value, bool isLocked); // not finite: "---"
    juce::String text() const;
    bool isTyping() const noexcept { return field != nullptr; }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void change (double wanted);
    void gesture (bool started) { if (onGesture) onGesture (started); }
    void startTyping();
    void endTyping (bool accept);
    void showHint();

    const Range range;
    StatusBar& status;
    std::function<juce::String()> hint;
    std::unique_ptr<juce::TextEditor> field; // while a number is typed
    double shown = 0.0;
    int lastY = 0;
    bool locked = false, hover = false, dragging = false;
};
} // namespace omega::ui
