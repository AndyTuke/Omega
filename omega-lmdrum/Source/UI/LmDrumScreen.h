#pragma once

#include "Audio/LmDrumParams.h"
#include "Sequencer/LmDrumPatterns.h"

#include <UI/PanelControls.h>

namespace omega::lmdrum
{
// The small screen. It shows either sixteen steps of every drum, or up to ten settings as the original does: a dial or a word
// each, its short name under it. The bar along the bottom says what is chosen.
class LmDrumScreen : public juce::Component
{
public:
    struct Setting
    {
        juce::String name, value;  // value: a word, for one with no dial
        float turned = -1.0f;      // a dial, 0 to 1; below 0, none
        bool operator== (const Setting&) const = default;
    };
    struct Shown
    {
        juce::String left, right;       // the bar
        std::vector<Setting> settings;  // none: the steps are shown
        int chosen = 0;                 // ... of the settings
        juce::StringArray notes;        // beside the steps
        DrumPattern pattern;
        int page = 0, voice = 0, cursor = -1, playing = -1; // cursor, playing: steps
        bool operator== (const Shown&) const = default;
    };
    static constexpr int width = 200, height = 90;

    explicit LmDrumScreen (omega::ui::StatusBar& s) : status (s) {}
    std::function<void (int voice, int step, bool soft)> onStep;
    std::function<void (int voice)> onVoice;
    std::function<void (int setting)> onSetting;
    std::function<void (int steps)> onWheel;
    void show (const Shown&);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    static constexpr int edge = 5, barHeight = 12, notesWidth = 45, cell = 9, row = 4, columns = 5;
    int voiceAt (juce::Point<int>) const;   // -1: none
    int stepAt (juce::Point<int>) const;    // -1: beside the steps
    int settingAt (juce::Point<int>) const; // -1: none
    void paintSteps (juce::Graphics&) const;
    void paintSettings (juce::Graphics&) const;

    omega::ui::StatusBar& status;
    Shown now;
};
} // namespace omega::lmdrum
