#pragma once

#include "Audio/Ab16Params.h"

#include <UI/PanelEditor.h>

#include <array>

namespace omega::ab16
{
class Ab16Processor;

// The AB-16's front panel: two rows of eight clear knobs over eight keys. MODE picks what the keys switch; FUNCTION gives
// them the meanings printed under them; the power button goes through the pages of settings that the original has while it
// is being switched on. Which page is up is the window's own affair and is not saved.
class Ab16Editor : public omega::ui::PanelEditor
{
public:
    explicit Ab16Editor (Ab16Processor&);

private:
    enum class Page { steps, transpose, global, channel, scales };
    enum View { gates, activeSteps, slides, stepJump, numViews }; // MODE's four, in the order of their lamps
    enum class Light { off, faint, on, blinking };

    void addKnobs();
    void addKeys();
    void addSockets();
    void refresh();

    void pressStep (int key, bool secondary);
    void pressFunctionKey (int row, int column);
    void pressMode (bool secondary);
    void pressPower();
    void turnTo (Page p) { page = p; functionOn = false; }
    void setWhole (const char* id, int value);
    int whole (const char* id) const;

    Light lightOf (int key) const;
    juce::String hintOf (int key) const;
    bool lampIsLit (int which) const;

    Ab16Processor& sequencer;
    std::array<omega::ui::LedButton*, stepCount> keys {};
    std::array<omega::ui::PanelKnob*, stepCount> stepKnobs {};
    omega::ui::LedButton *functionKey = nullptr, *playKey = nullptr;
    unsigned shownSteps = 0;
    Page page = Page::steps;
    int view = gates, row = 0, slot = 0, ticks = 0; // row: the one being transposed; slot: the scale being made
    bool functionOn = false;
};
} // namespace omega::ab16
