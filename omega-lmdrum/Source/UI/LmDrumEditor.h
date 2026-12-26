#pragma once

#include <UI/PanelEditor.h>

#include "Audio/LmDrumParams.h"

#include <array>

namespace omega::lmdrum
{
class LmDrumProcessor;

// The front panel, laid out as Behringer's version: keys, screen and pads on the left, tuning and mixer on the right.
// The patch bay down the right side is ours; on the machine the jacks are at the back.
class LmDrumEditor : public omega::ui::PanelEditor
{
public:
    explicit LmDrumEditor (LmDrumProcessor&);

private:
    enum PadMode { choosePattern, writeSteps, playPads };          // the "mode" parameter
    enum class VoiceKeys { choose, mute, solo, send };             // what the keys over the sliders do

    omega::ui::LedButton& key (int x, int y, int size, const juce::String& name, const juce::String& hint);
    void addFunctions();
    void addProgramming();
    void addPads();
    void addSound();
    void addMixer();
    void addJacks();

    void padPressed (int pad, bool secondary);
    void voiceKeyPressed (int channel);
    void useVoiceKeysFor (VoiceKeys);
    void turnPage (int by);
    void changeScale (int by);
    void tapTempo();
    void disarm();
    void refresh();
    int voice() const;
    int padLight (int pad) const;

    LmDrumProcessor& processor;
    std::array<omega::ui::LedButton*, numChannels> voiceKeys {};
    std::array<omega::ui::LedButton*, 16> pads {};
    omega::ui::LedButton *eraseKey = nullptr, *pasteKey = nullptr, *lengthKey = nullptr, *scaleKey = nullptr, *followKey = nullptr,
        *muteKey = nullptr, *soloKey = nullptr, *sendKey = nullptr, *fillKey = nullptr;
    std::function<void()> refreshScreen, refreshPadLights;
    VoiceKeys voiceKeysDo = VoiceKeys::choose;
    int page = 0;                                  // which sixteen of up to 64 steps the pads and the screen show
    bool eraseArmed = false, lengthArmed = false;  // the next pad acts as this
    bool following = true;                         // the page goes along with the playing step
    std::vector<double> taps;
    std::uint32_t dice = 1;
};
} // namespace omega::lmdrum
