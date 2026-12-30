#pragma once

#include "UI/TouchKeyEditor.h"

#include <Sequencer/StepNotes.h>

namespace omega::ui
{
// The panel of a touch-key machine that plays notes: the sixteen keys are a keyboard from A to C, or the steps of one line of a
// StepNotes. The knobs that are recorded belong to the whole sequence.
class NoteKeyEditor : public TouchKeyEditor
{
public:
    static constexpr int lowestKey = 33; // A1

protected:
    enum NoteJob { slideJob = firstOwnJob, accentJob, firstJobOfProduct }; // the keys turn a mark of their step's note on or off

    NoteKeyEditor (MotionProcessor&, const PictureMap&, StepNotes&);

    // A key in the sixteen; its place, and what else is drawn on it, are the product's.
    void wireKey (LedButton&, int index);
    void addSlideKey (float x, float y);   // FUNC with it chooses slides at random
    void addAccentKey (float x, float y);  // and accents

    virtual int lineNow() const { return 0; }                    // that the keys are for
    virtual juce::String lineName() const { return {}; }         // for the hints, when there is more than one
    virtual int noteOfKey (int key) const { return key < numKeys ? lowestKey + key : -1; }

    // Of the sequence shown.
    void clearMarks (int whichJob);        // slides or accents, of the line the keys are for
    void clearLine (int line);
    void clearAll();                       // every line, and the recorded knobs
    void scatter (int whichJob);           // marks at random
    bool isMarked (int whichJob, int step) const;
    bool anyMarked (int whichJob) const;

    void pressUsual (int key, bool secondary) override;
    void pressStepRecord (int key) override;
    void pressOwnJob (int key, bool secondary) override;
    std::uint32_t usualLights() const override;
    std::uint32_t ownJobLights() const override;
    juce::String usualHint (int key) const override;
    juce::String ownJobHint (int key) const override;
    juce::String stepRecordHint (int key) const override;
    juce::String usualWord() const override;
    int voiceNow() const override { return 0; }
    int lineRecorded() const override { return lineNow(); }

    StepNotes& notes;
    int lastKey = 0; // the one played last: a step that has no note yet gets it

private:
    void playKey (int key);
    void pressOwnJobOn (int whichJob, int step);
    LedButton *slideKey = nullptr, *accentKey = nullptr;
    juce::Random random;
    void showOwnBefore() override;
};
} // namespace omega::ui
