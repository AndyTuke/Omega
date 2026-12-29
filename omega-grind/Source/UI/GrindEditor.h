#pragma once

#include <UI/PanelEditor.h>

#include <vector>

namespace omega::grind
{
class GrindProcessor;
enum class PanelButton;

// The Grind's front panel: two rows of sockets on grey, and under them a black plate with an orange band over each section,
// the oscillator's twenty symbols with their lamps, and the sequencer with its keys. What the original does with a key held
// down is a key here that stays down: BANK and MODEL with a right click, SHIFT with any.
class GrindEditor : public omega::ui::PanelEditor
{
public:
    explicit GrindEditor (GrindProcessor&);

private:
    void addKnobs();
    void addSwitches();
    void addLamps();
    void addSequencer();
    void addKeyboard();
    void addSockets();
    void showRoles();
    omega::ui::LedButton& key (const juce::String& hint, float x, float y, omega::ui::LedButton::Look, int height, juce::Colour);
    std::function<void()> presser (PanelButton);
    void turnStep (PanelButton up, PanelButton down, int steps);
    void setToggle (const juce::String& id, bool on);
    bool shifted (bool secondary) const;
    juce::String editedStep() const;

    GrindProcessor& synth;
    omega::ui::PanelKnob *timbreKnob = nullptr, *colourKnob = nullptr, *morphKnob = nullptr, *decayKnob = nullptr, *harmonicsKnob = nullptr, *rangeKnob = nullptr,
                         *tempoKnob = nullptr, *swingKnob = nullptr, *glideKnob = nullptr;
    juce::Component *stepLengthKnob = nullptr, *stepGlideKnob = nullptr;
    omega::ui::LedButton *bankKey = nullptr, *modelKey = nullptr;
    std::vector<std::unique_ptr<omega::ui::ButtonPulse>> pressers;
    bool bankHeld = false, modelHeld = false, patternArmed = false, bankArmed = false;
    int shiftFor = 0; // how many more turns of the timer a SHIFT that came with one click stays on
};
} // namespace omega::grind
