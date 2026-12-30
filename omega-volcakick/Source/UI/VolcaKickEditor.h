#pragma once

#include "Audio/VolcaKickParams.h"

#include <UI/NoteKeyEditor.h>

namespace omega::volcakick
{
class VolcaKickProcessor;

// The Volca Kick's front panel. After TOUCH FX the keys change what plays for as long as they are held down.
class VolcaKickEditor : public omega::ui::NoteKeyEditor
{
public:
    explicit VolcaKickEditor (VolcaKickProcessor&);
    ~VolcaKickEditor() override;

private:
    enum { reverseJob = firstJobOfProduct, effectsJob };

    void addKnobs();
    void addButtons();
    void addKeys();
    void showSettingsMenu();
    void playEffects(); // those held with the mouse, and those that were right-clicked

    int mostOf (int whichJob) const override { return whichJob == reverseJob ? 1 : NoteKeyEditor::mostOf (whichJob); }
    int markOf (int whichJob, int step) const override;
    void setMark (int whichJob, int step, int value) override;
    void pressWithFunc (int key) override;
    void pressOwnJob (int key, bool secondary) override;
    void loadOrSave (int key, bool saves) override { loadOrSaveSequence (key, saves, numSequences); }
    std::uint32_t ownJobLights() const override;
    juce::String usualWord() const override;
    juce::String funcHint (int key) const override;
    juce::String ownJobHint (int key) const override;
    void showOwn() override;
    juce::String moveText (int knob, float share) const override;
    juce::Colour keyColour (bool isHeld) const override;
    std::uint32_t lowerLights() const;

    VolcaKickProcessor& synth;
    omega::ui::LedButton *effectsKey = nullptr, *accentKey = nullptr, *activeKey = nullptr;
    std::uint32_t effectHeld = 0, effectsKept = 0;
    float pitchBefore = 0.0f; // as FUNC was lit
};
} // namespace omega::volcakick
