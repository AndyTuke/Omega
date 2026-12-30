#pragma once

#include "Audio/VSampleParams.h"

#include <UI/DigitDisplay.h>
#include <UI/TouchKeyEditor.h>

namespace omega::vsample
{
class VSampleProcessor;

// The V-Sample's front panel. The grey field's knobs are the chosen part's: every part has a set of its own, and one set is
// there at a time.
class VSampleEditor : public omega::ui::TouchKeyEditor, public juce::FileDragAndDropTarget
{
public:
    explicit VSampleEditor (VSampleProcessor&);

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    enum OwnJob { load = firstOwnJob, save, mute, solo };
    struct RightClick : juce::MouseListener
    {
        std::function<void()> act;
        void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) act(); }
    };

    void addKnobs();
    void addButtons();
    void addKeys();
    void addDisplay();
    void showChangedValue();
    void loadOrSave (int key);
    void turnSongPlace (int steps);
    void movePart (int way);

    void pressWithFunc (int key) override;
    void pressUsual (int key, bool secondary) override;
    void pressOwnJob (int key, bool secondary) override;
    void pressStepRecord (int key) override;
    std::uint32_t usualLights() const override;
    std::uint32_t ownJobLights() const override;
    juce::String usualHint (int key) const override;
    juce::String funcHint (int key) const override;
    juce::String ownJobHint (int key) const override;
    juce::String stepRecordHint (int key) const override;
    bool hasPages() const override { return songNow() < 0; }
    int voiceNow() const override { return part(); }
    void showOwn() override;
    void say (const juce::String& fourDigits) override;
    juce::String moveText (int knob, float share) const override;
    juce::Colour keyColour (bool isHeld) const override;
    std::uint32_t lowerLights() const;

    int part() const;
    int songNow() const; // -1: none
    int sampleOf (int part) const;
    void showSampleMenu();
    void chooseFile (int place);
    void loadFile (int place, const juce::File&);

    VSampleProcessor& synth;
    std::array<omega::ui::PanelKnob*, numParts> sampleKnobs {};
    omega::ui::EndlessKnob* placeKnob = nullptr; // SAMPLE for a held place of a song
    omega::ui::LedButton *funcKey = nullptr, *muteKey = nullptr, *memoryKey = nullptr, *stepModeKey = nullptr, *playKey = nullptr, *recordKey = nullptr;
    omega::ui::DigitDisplay* digits = nullptr;
    std::unique_ptr<juce::FileChooser> chooser;
    RightClick sampleClick;

    juce::String message;
    int messageFor = 0; // more turns of the timer

    static constexpr int numWatched = 1 + numPartKnobs + numKnobs;
    std::array<float, numWatched> valuesSeen {};
    int partSeen = -1, sequenceSeen = -1;
};
} // namespace omega::vsample
