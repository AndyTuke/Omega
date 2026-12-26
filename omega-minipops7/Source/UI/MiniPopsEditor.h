#pragma once

#include <UI/PanelEditor.h>

#include <Sequencer/DrumSequencer.h>

#include <array>

namespace omega::minipops7
{
class MiniPopsProcessor;

// The front panel, laid out as Behringer's version: the sound along the top, the big knobs under it, and sixteen
// step keys in green. The patch bay down the right side is ours, as are the buttons where the maker's badge was.
class MiniPopsEditor : public omega::ui::PanelEditor
{
public:
    explicit MiniPopsEditor (MiniPopsProcessor&);

private:
    void addSound();
    void addTransport();
    void addPatternButtons();
    void addSteps();
    void addJacks();

    void stepPressed (int key);
    void disarm();
    void refresh();
    bool isWriting() const;
    int instrument() const;
    std::uint32_t stepLights() const;

    MiniPopsProcessor& processor;
    omega::ui::LedButton *clearKey = nullptr, *lastStepKey = nullptr, *pageButton = nullptr, *pasteButton = nullptr, *scaleButton = nullptr,
        *groupKey = nullptr;
    std::function<void (const juce::String&)> showPattern;
    int page = 0;                                   // which sixteen of up to 64 steps the keys show
    bool clearArmed = false, lastStepArmed = false; // the next key acts as this
};
} // namespace omega::minipops7
