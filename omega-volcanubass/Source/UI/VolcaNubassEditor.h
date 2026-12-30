#pragma once

#include "Audio/VolcaNubassParams.h"

#include <UI/NoteKeyEditor.h>

namespace omega::volcanubass
{
class VolcaNubassProcessor;
class TubeWindow;

// The Volca Nubass's front panel. TRANSPOSE, ACCENTS and SLIDES mark a step in one of two strengths.
class VolcaNubassEditor : public omega::ui::NoteKeyEditor
{
public:
    explicit VolcaNubassEditor (VolcaNubassProcessor&);

private:
    enum { transposeJob = firstJobOfProduct };

    void addKnobs();
    void addButtons();
    void addKeys();
    void showSettingsMenu();

    int mostOf (int whichJob) const override { return whichJob == slideJob || whichJob == accentJob || whichJob == transposeJob ? 2 : 0; }
    int markOf (int whichJob, int step) const override;
    void setMark (int whichJob, int step, int value) override;
    void pressWithFunc (int key) override;
    void loadOrSave (int key, bool saves) override { loadOrSaveSequence (key, saves, numSequences); }
    juce::String funcHint (int key) const override;
    juce::String ownJobHint (int key) const override;
    void showOwn() override;
    juce::String moveText (int knob, float share) const override;
    juce::Colour keyColour (bool isHeld) const override;
    std::uint32_t lowerLights() const;

    VolcaNubassProcessor& synth;
    TubeWindow* tube = nullptr;
    float pitchBefore = 0.0f; // as FUNC was lit
};
} // namespace omega::volcanubass
