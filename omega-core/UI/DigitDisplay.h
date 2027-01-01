#pragma once

#include "UI/PanelControls.h"

namespace omega::ui
{
// Digits made of seven bars each, four unless told otherwise, lit red behind a dark window. The wheel over it turns what it shows.
class DigitDisplay : public juce::Component
{
public:
    static constexpr int width = 138, height = 50; // the shape four are drawn for; it fills a wider or smaller one of the same shape
    static constexpr int widthOf (int digits) { return width + (digits - 4) * 28; }
    DigitDisplay (StatusBar& s, std::function<juce::String()> h, std::function<void (int)> turned, int howMany = 4) : status (s), hint (std::move (h)), onTurn (std::move (turned)), count (howMany) {}
    const juce::String& shown() const { return text; }
    void setOnLeft() { onLeft = true; } // words start at the first digit instead of ending at the last
    std::function<void()> onClick;
    void setColours (juce::Colour litBar, juce::Colour unlitBar) { lit = litBar; unlit = unlitBar; }
    // A liquid crystal display instead, dark bars on this glass: it fills any shape, and drawOver adds what else it shows.
    void setLiquid (juce::Colour glass, juce::Colour bar) { liquid = true; unlit = glass; lit = bar; }
    std::function<void (juce::Graphics&, juce::Rectangle<float> glass)> drawOver;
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
    int count;
    void paintLiquid (juce::Graphics&);
    bool onLeft = false, liquid = false;
    juce::String text;
    juce::Colour lit { colour::digitLit }, unlit { colour::digitUnlit };
};
} // namespace omega::ui
