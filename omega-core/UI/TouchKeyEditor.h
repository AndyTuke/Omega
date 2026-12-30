#pragma once

#include "Plugin/MotionProcessor.h"
#include "UI/DigitDisplay.h"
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
    enum Job { usual, lengthJob, activeSteps, jumpJob, stepRecord, loadJob, saveJob, muteJob, soloJob, firstOwnJob }; // of the sixteen keys

    TouchKeyEditor (MotionProcessor&, const PictureMap&);

    void addPages (const PageStrip&);

    // A button as on the panel, with a light in it. FUNC or a right-click does its second thing.
    LedButton& button (float x, float y, juce::Colour rest, juce::Colour lit, std::function<juce::String()> hint, int height = 36);
    // A knob that can be recorded: lane is its number in the sequencer, and there is one parameter for each voice that has it.
    // Its look is set by dress. For a knob that not every voice has: its voices are those from firstVoice on, and voice says
    // whose it is now, in place of voiceNow.
    void addMotionKnob (int lane, const juce::StringArray& ids, float x, float y, int size, const std::function<void (PanelKnob&)>& dress, const std::function<void (EndlessKnob&)>& dressHeld,
                        int firstVoice = 0, std::function<int()> voice = {});

    // Two of those at one place: the second is there while FUNC is lit.
    void pairWithFunc (int lane, int laneWithFunc);
    void pairWithFunc (PanelKnob& plain, PanelKnob& withFunc) { plainPairs.push_back ({ &plain, &withFunc }); }
    void pairWithFunc (int lane, PanelKnob& withFunc) { pairWithFunc (lane, -1); plainPairs.push_back ({ nullptr, &withFunc }); }

    // The buttons these machines share, in keyColours. A press after FUNC, or a right-click, does what is printed under them.
    struct KeyColours { juce::Colour rest { 0xfff0f0ee }, lit { 0xffffb4aa }, strongRest { 0xffd03a2c }, strongLit { 0xffff3228 }; }; // strong: PLAY and REC
    KeyColours keyColours;
    void addFuncKey (float x, float y);
    void addMuteKey (float x, float y);     // and SOLO; the parts are numParts, and muteId is their parameters
    void addMemoryKey (float x, float y);   // and WRITE
    // Which job of the keys FUNC starts with these two differs from one to the next, and so do its words in the status bar.
    void addStepModeKey (float x, float y, int second = jumpJob, const juce::String& hint = {});
    void addPlayKey (float x, float y, int second = activeSteps);
    void addRecordKey (float x, float y, bool erases = false); // and STEP REC, or while it plays ERASE
    void addFuncAndStepKey (float x, float y); // FUNC on a panel with no STEP MODE: a right-click changes what the keys are
    void addDigits (juce::Rectangle<int>, std::function<juce::String()> hint, std::function<void (int way)> turned, std::function<void()> clicked, int howMany = 4);
    // The display follows a value while it is turned: the one that has changed while the part and the sequence have not.
    void watchValue (std::function<juce::RangedAudioParameter*()> which, std::function<juce::String (float share)> text);
    void watchValue (const juce::String& id); // 0 to 127
    bool blinkIsOn() const { return turnsOfTimer / 4 % 2 == 0; }
    void say (const juce::String& fourDigits); // for a moment, on the display
    void showSyncMenu (juce::PopupMenu& onto); // following the DAW, and the pulses at SYNC; its items are from firstSyncItem on
    void pickSync (int item); // and those of showMotionMenu
    static constexpr int firstSyncItem = 5000;
    void showMotionMenu (juce::PopupMenu& onto); // for a panel with no keys for it: whether the recorded knobs play, and their end
    bool loadOrSaveSequence (int key, bool saves, int count); // the usual loadOrSave
    bool chainTo (int key); // with a "chain" parameter: a right-click after MEMORY plays from the sequence shown to this one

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
    virtual void pressUsual (int key, bool secondary);        // not past the end in step mode. A drum machine's: a step, or a part played
    virtual void pressOwnJob (int, bool) {}
    virtual void pressStepRecord (int key);                   // a drum machine's
    virtual void loadOrSave (int /*key*/, bool /*saves*/) {}
    virtual std::uint32_t usualLights() const;
    virtual std::uint32_t ownJobLights() const { return 0; }
    virtual juce::String usualHint (int key) const;
    virtual juce::String funcHint (int key) const = 0;
    virtual juce::String ownJobHint (int) const { return {}; }
    virtual juce::String stepRecordHint (int key) const;
    virtual juce::String memoryHint (int key) const { return "SEQUENCE " + juce::String (key + 1); }
    virtual juce::String memoryNow() const { return "sequence " + juce::String (machine.shownSequence() + 1); }
    virtual std::uint32_t memoryLight() const { return 1u << machine.shownSequence(); }
    virtual juce::String usualWord() const;                   // on the display, when nothing else is
    virtual bool hasPages() const { return true; }            // false while the keys are something else than steps, a song's places
    virtual bool keysAreSteps() const { return choiceOf ("stepMode") != 0; }
    virtual int voiceNow() const { return part(); }           // whose knobs the panel has
    virtual int lineRecorded() const { return part(); }       // whose steps REC takes out while step recording
    virtual int numParts() const { return 0; }                // of a drum machine: the chosen one is the parameter "part"
    virtual juce::String partName (int p) const { return "part " + juce::String (p + 1); }
    virtual juce::String muteId (int) const { return {}; }
    virtual std::uint32_t partsHeard() const { return 0; }    // the lights of the keys while they play the parts
    virtual void doubleExtras (int /*sequence*/, int /*length*/) {} // what else goes with the steps
    virtual void showOwnBefore() {}                           // the same, for a kind of panel in between
    virtual void showOwn() {}                                 // lamps and displays, at the end of refresh
    virtual juce::String moveText (int lane, float share) const;
    virtual juce::Colour keyColour (bool isHeld) const = 0;

    int part() const { return numParts() > 0 ? choiceOf ("part") : 0; }
    void movePart (int way);
    void clearPart (int which); // its steps and its recorded knobs, in the sequence shown

    MotionProcessor& machine;
    PictureMap map;
    std::array<LedButton*, numKeys> keys {}; // the product makes them
    bool wasSecondary = false; // the key being pressed, with a right-click
    int job = usual, held = -1, recordStep = 0, page = 0;
    DigitDisplay* digits = nullptr;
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
        int firstVoice = 0;
        std::function<int()> voice;
        int shownVoice = -1, shownHeld = -2;
        int side = 0; // 1: only without FUNC, 2: only with it
    };
    int voiceOf (const MotionKnob& k) const { return k.voice ? k.voice() : voiceNow(); }
    std::vector<MotionKnob> motionKnobs;
    std::vector<std::pair<PanelKnob*, PanelKnob*>> plainPairs;
    bool shownFunc = false;
    LedButton *lengthKey = nullptr, *funcKey = nullptr, *muteKey = nullptr, *memoryKey = nullptr, *stepModeKey = nullptr, *playKey = nullptr, *recordKey = nullptr;

    struct Value { std::function<juce::RangedAudioParameter*()> which; std::function<juce::String (float)> text; float seen; };
    std::vector<Value> values;
    int partSeen = -1, sequenceSeen = -1;
    juce::String message;
    int messageFor = 0; // more turns of the timer
    void showValues();
    void showDigits();
    unsigned turnsOfTimer = 0;
};
} // namespace omega::ui
