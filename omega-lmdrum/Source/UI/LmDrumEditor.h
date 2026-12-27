#pragma once

#include <UI/PanelEditor.h>

#include "Audio/LmDrumParams.h"

#include <array>

namespace omega::lmdrum
{
class LmDrumProcessor;
class LmDrumScreen;

// The front panel, laid out from the owner's picture of the original: the same keys, knobs and sliders in the same places,
// and no sockets, which are at the back there. What it has no key for is in the screen's MENU.
class LmDrumEditor : public omega::ui::PanelEditor
{
public:
    explicit LmDrumEditor (LmDrumProcessor&);

private:
    enum PadMode { choosePattern, writeSteps, playPads };          // the "mode" parameter
    enum class VoiceKeys { choose, mute, solo, send };             // what the keys over the sliders do
    enum class Armed { nothing, length, copy, erase };             // what the next pad is for
    enum class Page { steps, menu, sound };                        // what the screen shows

    // One thing the screen can show and change.
    struct Setting
    {
        juce::String name;
        std::function<juce::String()> value;
        std::function<float()> turned;    // a dial's place, 0 to 1; empty for a word
        std::function<void (int)> change; // by so many steps
    };

    omega::ui::LedButton& key (float px, float py, omega::ui::LedButton::Look, const juce::String& name, std::function<juce::String()> hint);
    omega::ui::LedButton& smallKey (float px, float py, const juce::String& name, std::function<juce::String()> hint);
    omega::ui::PanelKnob& round (const char* id, float px, float py);
    void addFunctions();
    void addProgramming();
    void addPads();
    void addSound();
    void addMixer();

    void padPressed (int pad, bool secondary);
    juce::String padHint (int pad) const;
    void showPad (int pad);
    void voiceKeyPressed (int channel);
    void useVoiceKeysFor (VoiceKeys);
    void arm (Armed);
    void turnPage (int by);
    void changeScale (int by);
    void tapTempo();
    void choosePatternNumber (int);
    void moveCursor (int by);
    void changeStep (int by);

    void openPage (Page);
    std::vector<Setting> settingsNow();
    Setting dial (const juce::String& name, const juce::String& id);
    Setting onOff (const juce::String& name, const juce::String& id);
    void changeSetting (int by);
    void showSettingInStatus();
    void refreshScreen();
    void refresh();
    int voice() const;

    LmDrumProcessor& processor;
    std::array<omega::ui::LedButton*, numChannels> voiceKeys {};
    std::array<omega::ui::LedButton*, 16> pads {};
    omega::ui::LedButton *copyKey = nullptr, *eraseKey = nullptr, *lengthKey = nullptr, *muteKey = nullptr, *soloKey = nullptr, *sendKey = nullptr,
        *fillKey = nullptr, *playKey = nullptr, *stopKey = nullptr, *menuKey = nullptr, *soundKey = nullptr;
    LmDrumScreen* screen = nullptr;
    VoiceKeys voiceKeysDo = VoiceKeys::choose;
    Armed armed = Armed::nothing;
    Page shownPage = Page::steps;
    int chosenSetting = 0;
    int page = 0;             // which sixteen of up to 64 steps the pads and the screen show
    int cursor = 0;           // the step the arrows are on
    int lastPad = -1;         // played in PADS mode
    bool percussion = false;  // the upper pads play what is printed over them
    bool following = true;    // the page goes along with the playing step
    std::vector<double> taps;
    std::uint32_t dice = 1;
};
} // namespace omega::lmdrum
