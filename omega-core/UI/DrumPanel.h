#pragma once

#include "UI/DrumPanelBase.h"
#include "UI/DrumScreen.h"

#include <array>

namespace omega::ui
{
// The front panel of a sampled drum machine by Behringer: every one has the same keys, screen, wheel, filter and wave
// designer, each in its own places. This makes them and says what they do. A product's editor calls build() with its places,
// adds what only it has, and calls start(). What the original has no key for is in the screen's MENU.
class DrumPanel : public DrumPanelBase
{
protected:
    struct Layout
    {
        PictureMap picture;
        DrumScreen::Grid grid;
        const char* channelKeysName;           // what the hints call the small keys, one for each channel
        std::array<Place, 8> functions, modes; // MIDI USB SYNC RAND STEP-REPEAT NOTE-REPEAT AUTOFILL TRIGGER; SAVE COPY ERASE DUMP SONG PATT STEP PADS
        Place tempo, tap, length, sound, bank, quantise, back, mute, solo, forward, record, stop, play;
        Place screen, no, menu, yes, up, down, left, right, wheel;
        Place attack, sustain, send, signalLamp, cutoff, resonance, highPass, filterOn, input, recordLamp, volume;
        std::vector<Place> pads, channelKeys;
    };
    enum PadMode { choosePattern, writeSteps, playPads }; // the "mode" parameter
    enum class Page { steps, menu, sound, song };               // what the screen shows

    // One thing the screen can show and change.
    struct Setting
    {
        juce::String name;
        std::function<juce::String()> value;
        std::function<float()> turned;    // a dial's place, 0 to 1; empty for a word
        std::function<void (int)> change; // by so many steps
        juce::String note;                // said after its value; may be empty
    };
    struct PadSound { int voice; DrumMachineProcessor::Strength strength; };

    DrumPanel (DrumMachineProcessor&, const Layout&);
    void build();

    // ---- What a product adds
    virtual std::optional<PadSound> padSound (int pad) const = 0; // in PADS mode; none for a pad with another use
    virtual void useOtherPad (int) {}                             // ... one of those was pressed
    virtual bool isOtherPadLit (int) const { return false; }
    virtual juce::String otherPadHint (int) const { return {}; }
    virtual bool padsNameDrums() const { return false; }          // a pad to a drum: ERASE and SAMP can be followed by one
    virtual std::vector<Setting> soundSettings() = 0;             // of the drum being worked on
    virtual void addMenuSettings (std::vector<Setting>&) {}

    // ---- For making a product's own controls
    Setting dial (const juce::String& name, const juce::String& id, const juce::String& note = {});
    Setting onOff (const juce::String& name, const juce::String& id, const juce::String& note = {});
    Setting switchOf (const juce::String& name, const char* what); // the drum's channel's own
    void showSound (bool shown) { openPage (shown ? Page::sound : Page::steps); }
    void refresh() override;

private:
    void addFunctions();
    void addProgramming();
    void addScreen();
    void addPads();
    void addMixer();

    void padPressed (int pad, bool secondary);
    juce::String padHint (int pad) const;
    void showPad (int pad);
    void turnPage (int by);
    void moveCursor (int by);
    void changeStep (int by);

    void openPage (Page);
    std::vector<Setting> settingsNow();
    std::vector<Setting> songSettings();
    bool keysAreForParts() const override { return shownPage == Page::song; }
    // While the screen shows a song the pads are patterns to put in it.
    bool isChoosingPatterns() const { return armed == Armed::copy || (armed == Armed::nothing && (shownPage == Page::song || choiceOf ("mode") == choosePattern)); }
    void changeSetting (int by);
    void showSettingInStatus();
    void refreshScreen();

    const Layout layout;
    const int padsPerPage; // so many steps to a page, too
    std::vector<LedButton*> pads;
    LedButton *lengthKey = nullptr, *menuKey = nullptr, *soundKey = nullptr, *songKey = nullptr;
    DrumScreen* screen = nullptr;
    Page shownPage = Page::steps;
    int chosenSetting = 0;
    int page = 0;             // which of the pattern's pages the pads and the screen show
    int cursor = 0;           // the step the arrows are on
    int lastPad = -1;         // played in PADS mode
    bool following = true;    // the page goes along with the playing step
};
} // namespace omega::ui
