#pragma once

#include "Audio/VolcaModularParams.h"

#include <UI/NoteKeyEditor.h>

namespace omega::volcamodular
{
class VolcaModularProcessor;

// The Volca Modular's front panel: its pins are the patch bay's jacks. After SCALE, TONIC or MICROTUNING the keys choose what is
// printed under them until FUNC is pressed; while tuning, the last knob on the right is for the key pressed last.
class VolcaModularEditor : public omega::ui::NoteKeyEditor
{
public:
    explicit VolcaModularEditor (VolcaModularProcessor&);

private:
    enum { scaleJob = firstJobOfProduct, tonicJob, tuneJob };

    void addKnobs();
    void addButtons();
    void addKeys();
    void showSettingsMenu();
    void randomNotes();
    void randomSteps();
    void randomTuning();

    int noteOfKey (int key) const override { return key < numKeys ? noteOfScaleKey (choiceOf ("scale"), choiceOf ("tonic"), key) : -1; }
    void pressWithFunc (int key) override;
    void pressOwnJob (int key, bool secondary) override;
    void loadOrSave (int key, bool saves) override { loadOrSaveSequence (key, saves, numSequences); }
    std::uint32_t ownJobLights() const override;
    juce::String funcHint (int key) const override;
    juce::String ownJobHint (int key) const override;
    void showOwn() override;
    juce::String moveText (int knob, float share) const override;
    juce::Colour keyColour (bool isHeld) const override;
    std::uint32_t functionsOn() const;

    VolcaModularProcessor& synth;
    juce::Random random;
    int tuned = 0; // the note being tuned, from C
};
} // namespace omega::volcamodular
