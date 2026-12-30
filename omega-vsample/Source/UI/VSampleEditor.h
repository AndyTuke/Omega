#pragma once

#include "Audio/VSampleParams.h"

#include <UI/DigitDisplay.h>
#include <UI/PanelEditor.h>

#include <vector>

namespace omega::vsample
{
class VSampleProcessor;

// The V-Sample's front panel. The grey field's knobs are the chosen part's: every part has a set of its own, and one set is
// there at a time. What the original does with a key held down is a key here that stays down: FUNC until the next press, and a
// step that is right-clicked until it is again. While a step is held, the same knobs are for that step alone.
class VSampleEditor : public omega::ui::PanelEditor, public juce::FileDragAndDropTarget
{
public:
    explicit VSampleEditor (VSampleProcessor&);

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    // What the sixteen keys are for, when it is not their usual work.
    enum class Keys { usual, load, save, mute, solo, activeSteps, jump, stepRecord, length };
    struct RightClick : juce::MouseListener
    {
        std::function<void()> act;
        void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) act(); }
    };

    void addKnobs();
    void addButtons();
    void addKeys();
    void addPages();
    void addDisplay();
    void refresh();
    void showKnobs();
    void showChangedValue();
    void say (const juce::String& fourDigits); // on the display, for a moment

    omega::ui::LedButton& button (float x, float y, juce::Colour rest, juce::Colour lit, std::function<juce::String()> hint, int height = 36);
    void toggle (const juce::String& id) { setChoice (id, 1 - choiceOf (id)); }
    bool takeFunc (bool secondary);
    void setKeys (Keys); // or back to their usual work
    void pressKey (int key, bool secondary);
    void pressWithFunc (int key);
    void loadOrSave (int key);
    void hold (int step);
    void turnHeld (int knob, int steps);
    void turnSongPlace (int steps);
    void movePart (int way);
    void goToRecordStep (int step);
    int lengthNow() const;
    int stepOf (int key) const; // on the page the keys show; a song has one page
    void turnPage (int way);
    void doubleLength();
    juce::String keyHint (int key) const;
    std::uint32_t keyLights() const;
    std::uint32_t lowerLights() const;

    int part() const;
    int songNow() const; // -1: none
    int sampleOf (int part) const;
    void showSampleMenu();
    void chooseFile (int place);
    void load (int place, const juce::File&);

    VSampleProcessor& synth;
    std::array<std::array<omega::ui::PanelKnob*, 1 + numPartKnobs>, numParts> partKnobSets {}; // the sample, then the knobs
    std::array<omega::ui::EndlessKnob*, 1 + numPartKnobs> heldKnobs {};
    std::array<omega::ui::LedButton*, numKeys> keys {};
    omega::ui::LedButton *funcKey = nullptr, *muteKey = nullptr, *memoryKey = nullptr, *stepModeKey = nullptr, *playKey = nullptr, *recordKey = nullptr, *lengthKey = nullptr;
    omega::ui::DigitDisplay* digits = nullptr;
    std::unique_ptr<juce::FileChooser> chooser;
    RightClick sampleClick;

    Keys keysAre = Keys::usual;
    bool func = false;
    int held = -1, recordStep = 0;
    int page = 0;
    bool following = false; // the page goes with the step now playing
    unsigned turnsOfTimer = 0;
    int shownPart = -1, shownHeld = -1, shownSong = -1;
    juce::String message;
    int messageFor = 0; // more turns of the timer

    static constexpr int numWatched = 1 + numPartKnobs + numKnobs;
    std::array<float, numWatched> valuesSeen {};
    int partSeen = -1, sequenceSeen = -1;
};
} // namespace omega::vsample
