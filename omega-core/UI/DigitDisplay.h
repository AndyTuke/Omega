#pragma once

#include "UI/PanelControls.h"

namespace omega::ui
{
// Four digits made of seven bars each, lit red behind a dark window. The wheel over it turns what it shows.
class DigitDisplay : public juce::Component
{
public:
    static constexpr int width = 138, height = 50; // the shape it is drawn for; it fills a wider or smaller one of the same shape
    DigitDisplay (StatusBar& s, std::function<juce::String()> h, std::function<void (int)> turned) : status (s), hint (std::move (h)), onTurn (std::move (turned)) {}
    std::function<void()> onClick;
    void setColours (juce::Colour litBar, juce::Colour unlitBar) { lit = litBar; unlit = unlitBar; }
    // Numbers, a point after any of them, and the letters seven bars can make.
    void show (const juce::String& what)
    {
        if (what == text)
            return;
        text = what;
        repaint();
    }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { status.show (hint()); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    StatusBar& status;
    std::function<juce::String()> hint;
    std::function<void (int)> onTurn;
    juce::String text;
    juce::Colour lit { colour::digitLit }, unlit { colour::digitUnlit };
};
} // namespace omega::ui
