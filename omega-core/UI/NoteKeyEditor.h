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
    enum NoteJob { slideJob = firstOwnJob, accentJob, firstJobOfProduct }; // the keys mark their step's note

    NoteKeyEditor (MotionProcessor&, const PictureMap&, StepNotes&);
    ~NoteKeyEditor() override;

    // A key in the sixteen; its place, and what else is drawn on it, are the product's.
    void wireKey (LedButton&, int index);
    void pressKeyboard (int key, bool secondary); // a key beyond the sixteen, whose note noteOfKey gives: always a keyboard's
    juce::String keyboardHint (int key) const;
    void addMarkKey (int whichJob, float x, float y, const juce::String& hint); // starts it; FUNC with it marks steps at random

    virtual int lineNow() const { return 0; }                    // that the keys are for
    virtual juce::String lineName() const { return {}; }         // for the hints, when there is more than one
    virtual int noteOfKey (int key) const { return key < numKeys ? lowestKey + key : -1; }

    // Of the sequence shown.
    void clearMarks (int whichJob);        // slides or accents, of the line the keys are for
    void clearLine (int line);
    void clearAll();                       // every line, and the recorded knobs
    void scatter (int whichJob);           // marks at random

    // A mark is 0 for none, up to mostOf (its job). Those here are the notes' own, there or not.
    virtual int mostOf (int whichJob) const { return whichJob == slideJob || whichJob == accentJob ? 1 : 0; }
    virtual int markOf (int whichJob, int step) const;
    virtual void setMark (int whichJob, int step, int value);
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
    int chordStep = -1; // the step being recorded, once it has the first of several notes
    bool playsChords() const { return notes.notesPerStep() > 1; }
    std::vector<std::pair<LedButton*, int>> markKeys;
    juce::Random random;
    void showOwnBefore() override;
};
} // namespace omega::ui
