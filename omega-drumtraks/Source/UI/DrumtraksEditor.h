#pragma once

#include "Plugin/DrumtraksProcessor.h"

#include <UI/PanelEditor.h>

#include <array>

namespace omega::ui { class DigitDisplay; }

namespace omega::drumtraks
{
// The front of the drum machine (DrumtraksPrint.h has the places). A mouse has one finger, so a right-click on a drum is the
// drum with ACCENT, and a right-click on an arrow is both arrows.
class DrumtraksEditor : public omega::ui::PanelEditor
{
public:
    explicit DrumtraksEditor (DrumtraksProcessor&);

private:
    void addKnobs();
    void addDisplay();
    void addKeys();
    omega::ui::LedButton& button (float px, float py, int height, juce::Colour plastic, const juce::String& hint);
    void key (Key, float px, float py, int height, juce::Colour plastic, const juce::String& hint);
    omega::ui::PanelKnob& instrumentKnob (float px, int firstParameter, const juce::String& what);
    void tempoKey (Key, bool down);
    void stepTempo (Key);
    void refresh();

    DrumtraksProcessor& processor;
    View seen;
    std::array<omega::ui::DigitDisplay*, 2> digits {};
    std::array<omega::ui::PanelKnob*, 2> ofChosen {}; // the volume and the tuning of the drum pressed last
    Key tempoHeld = numKeys;
    int heldFor = 0; // ticks of the editor's timer
};
} // namespace omega::drumtraks
