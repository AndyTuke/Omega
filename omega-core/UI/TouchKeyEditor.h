#pragma once

#include "Plugin/MotionProcessor.h"
#include "UI/PanelEditor.h"
#include "UI/PanelPrinter.h"

#include <vector>

namespace omega::ui
{
// The panel of a small machine with sixteen keys along its foot that do everything: they play it, are its steps, sixteen at a
// time of up to 64, and with FUNC or after a button take on other jobs. What such a machine does with a key held down is a key
// here that stays down: FUNC until the next press, and a step that is right-clicked until it is again. While a step is held,
// the knobs that can be recorded are for that step alone.
class TouchKeyEditor : public PanelEditor
{
public:
    static constexpr int numKeys = 16, numPages = DrumPattern::maxSteps / numKeys;

    // Where the strip under the keys is, in the pixels of the picture. It is ours: the originals have sixteen steps.
    struct PageStrip
    {
        float y = 0, lengthX = 1067, keys[2] = { 1272, 1462 }, lampX = 1330, lampStep = 25, lampY = 0;
        juce::Colour ink, keyRest, keyLit, lamp;
        int keyHeight = 25;
    };
    static void printPages (const PanelPrinter&, const PageStrip&);

protected:
    enum Job { usual, lengthJob, activeSteps, jumpJob, stepRecord, firstOwnJob }; // of the sixteen keys

    TouchKeyEditor (MotionProcessor&, const PictureMap&);

    void addPages (const PageStrip&);

    // A button as on the panel, with a light in it. FUNC or a right-click does its second thing.
    LedButton& button (float x, float y, juce::Colour rest, juce::Colour lit, std::function<juce::String()> hint, int height = 36);
    // A knob that can be recorded: lane is its number in the sequencer, and there is one parameter for each voice that has it.
    // Its look is set by dress.
    void addMotionKnob (int lane, const juce::StringArray& ids, float x, float y, int size, const std::function<void (PanelKnob&)>& dress, const std::function<void (EndlessKnob&)>& dressHeld);

    // ---- What the keys are for
    bool takeFunc (bool secondary);
    void setJob (int);  // or back to the usual one
    void pressKey (int key, bool secondary);
    void hold (int step); // -1: none
    void turnPage (int way);
    void goToRecordStep (int step);
    int lengthNow() const;
    int stepOf (int key) const { return hasPages() ? page * numKeys + key : key; }
    bool isPast (int key) const { return hasPages() && stepOf (key) >= lengthNow(); }
    std::uint32_t onPage (int step) const { return step >= stepOf (0) && step < stepOf (0) + numKeys ? 1u << (step - stepOf (0)) : 0u; }
    std::uint32_t keyLights() const;
    juce::String keyHint (int key) const;
    void refresh(); // from the timer, and after every press
    using PanelEditor::toggle;
    using PanelEditor::hold;
    void toggle (const juce::String& id) { setChoice (id, 1 - choiceOf (id)); }

    // ---- What the product has to say
    virtual void pressWithFunc (int key) = 0;
    virtual void pressUsual (int key, bool secondary) = 0;    // not past the end in step mode
    virtual void pressOwnJob (int, bool) {}
    virtual void pressStepRecord (int) {}
    virtual std::uint32_t usualLights() const = 0;
    virtual std::uint32_t ownJobLights() const { return 0; }
    virtual juce::String usualHint (int key) const = 0;
    virtual juce::String funcHint (int key) const = 0;
    virtual juce::String ownJobHint (int) const { return {}; }
    virtual juce::String stepRecordHint (int) const { return {}; }
    virtual bool hasPages() const { return true; }            // false while the keys are something else than steps, a song's places
    virtual bool keysAreSteps() const { return choiceOf ("stepMode") != 0; }
    virtual int voiceNow() const { return 0; }                // whose knobs the panel has
    virtual void doubleExtras (int /*sequence*/, int /*length*/) {} // what else goes with the steps
    virtual void showOwn() {}                                 // lamps and displays, at the end of refresh
    virtual void say (const juce::String&) {}                 // for a moment, on the display
    virtual juce::String moveText (int lane, float share) const;
    virtual juce::Colour keyColour (bool isHeld) const = 0;

    MotionProcessor& machine;
    PictureMap map;
    std::array<LedButton*, numKeys> keys {}; // the product makes them
    int job = usual, held = -1, recordStep = 0, page = 0;
    bool func = false, following = false; // following: the page goes with the step now playing

private:
    void doubleLength();
    void showKnobs();
    void turnHeld (int which, int by);

    struct MotionKnob
    {
        int lane = 0;
        juce::StringArray ids; // of the voices' parameters
        std::vector<PanelKnob*> ofVoices;
        EndlessKnob* held = nullptr;
    };
    std::vector<MotionKnob> motionKnobs;
    int shownVoice = -1, shownHeld = -2;
    LedButton* lengthKey = nullptr;
    unsigned turnsOfTimer = 0;
};
} // namespace omega::ui
