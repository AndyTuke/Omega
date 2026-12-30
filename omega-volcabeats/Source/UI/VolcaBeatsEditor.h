#pragma once

#include "Audio/VolcaBeatsParams.h"

#include <UI/TouchKeyEditor.h>

namespace omega::volcabeats
{
class VolcaBeatsProcessor;

// The Volca Beats' front panel. PART LEVEL and the stutter's knobs are the chosen part's, one set there at a time.
class VolcaBeatsEditor : public omega::ui::TouchKeyEditor
{
public:
    explicit VolcaBeatsEditor (VolcaBeatsProcessor&);

private:
    void addKnobs();
    void addButtons();
    void addKeys();
    void showSettingsMenu();

    void pressWithFunc (int key) override;
    void loadOrSave (int key, bool saves) override;
    juce::String funcHint (int key) const override;
    juce::String memoryHint (int key) const override { return key < numSequences ? TouchKeyEditor::memoryHint (key) : juce::String(); }
    int numParts() const override { return volcabeats::numParts; }
    juce::String partName (int p) const override { return partNames[p]; }
    juce::String muteId (int part) const override;
    int voiceNow() const override { return choiceOf ("globalStutter") != 0 ? allParts : part(); }
    std::uint32_t partsHeard() const override { return flashing; }
    void showOwn() override;
    juce::String moveText (int knob, float share) const override;
    juce::Colour keyColour (bool isHeld) const override;
    std::uint32_t lowerLights() const;

    VolcaBeatsProcessor& synth;
    std::array<omega::ui::PanelKnob*, volcabeats::numParts> levelKnobs {};
    std::array<omega::ui::PanelKnob*, 6> drumLights {}; // the clear knobs, each lit while its drum begins
    omega::ui::PanelKnob* tempoLight = nullptr;
    std::array<int, volcabeats::numParts> flashFor {};      // more turns of the timer
    std::uint32_t flashing = 0;
    int recordedPart = clap;                            // whose speed PCM SPEED is: the chosen part's, or the last one's that has one
};
} // namespace omega::volcabeats
