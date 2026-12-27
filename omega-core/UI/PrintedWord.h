#pragma once

#include "UI/PanelControls.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <utility>

namespace omega::ui
{
// A word printed on a panel that can be clicked. The panel's own painter prints it, unless it changes: then onPaint does.
class PrintedWord : public juce::Component
{
public:
    PrintedWord (StatusBar& s, std::function<juce::String()> hintToShow, std::function<void()> clicked)
        : status (s), hint (std::move (hintToShow)), onClick (std::move (clicked)) {}
    std::function<void (juce::Graphics&)> onPaint; // in the panel's own pixels

    void paint (juce::Graphics& g) override
    {
        if (! onPaint)
            return;
        g.setOrigin (-getPosition());
        onPaint (g);
    }
    void mouseEnter (const juce::MouseEvent&) override { status.show (hint()); }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }
    void mouseDown (const juce::MouseEvent&) override
    {
        if (onClick)
            onClick();
        status.show (hint());
    }

private:
    StatusBar& status;
    std::function<juce::String()> hint;
    std::function<void()> onClick;
};
} // namespace omega::ui
