#pragma once

#include "Audio/VTrioParams.h"

#include <UI/NoteKeyEditor.h>

namespace omega::vtrio
{
class VTrioProcessor;

// The V-Trio's front panel. The keys play, or are the steps of, the sequence of the chosen oscillator.
class VTrioEditor : public omega::ui::NoteKeyEditor
{
public:
    explicit VTrioEditor (VTrioProcessor&);

private:
    void addKnobs();
    void addButtons();
    void addKeys();
    void showSettingsMenu();

    int lineNow() const override { return lineOf (choiceOf ("vco"), choiceOf ("group")); }
    juce::String lineName() const override;
    void pressWithFunc (int key) override;
    void loadOrSave (int key, bool saves) override { loadOrSaveSequence (key, saves, numSequences); }
    juce::String funcHint (int key) const override;
    juce::String memoryHint (int key) const override { return key < numSequences ? TouchKeyEditor::memoryHint (key) : juce::String(); }
    void showOwn() override;
    juce::String moveText (int knob, float share) const override;
    juce::Colour keyColour (bool isHeld) const override;
    std::uint32_t lowerLights() const;

    std::array<omega::ui::LedButton*, numOscillators> vcoKeys {};
};
} // namespace omega::vtrio
