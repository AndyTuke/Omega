#pragma once

#include "Audio/VTubeParams.h"

#include <UI/NoteKeyEditor.h>

namespace omega::vtube
{
class VTubeProcessor;
class TubeWindow;

// The V-Tube's front panel. TRANSPOSE, ACCENTS and SLIDES mark a step in one of two strengths.
class VTubeEditor : public omega::ui::NoteKeyEditor
{
public:
    explicit VTubeEditor (VTubeProcessor&);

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

    VTubeProcessor& synth;
    TubeWindow* tube = nullptr;
    float pitchBefore = 0.0f; // as FUNC was lit
};
} // namespace omega::vtube
