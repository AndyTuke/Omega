#pragma once

#include "Plugin/DrumMachineProcessor.h"
#include "UI/DrumScreen.h"
#include "UI/PanelEditor.h"
#include "UI/PanelPrinter.h"

#include <array>
#include <optional>

namespace omega::ui
{
// The front panel of a sampled drum machine by Behringer: every one has the same keys, screen, wheel, filter and wave
// designer, each in its own places. This makes them and says what they do. A product's editor calls build() with its places,
// adds what only it has, and calls start(). What the original has no key for is in the screen's MENU.
class DrumPanel : public PanelEditor
{
protected:
    using Place = juce::Point<float>; // on the picture the panel is measured from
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
    enum class ChannelKeys { ownUse, mute, solo, send };  // what the channels' keys do
    enum class Armed { nothing, length, copy, erase, sound }; // what the next pad is for
    enum class Page { steps, menu, sound };               // what the screen shows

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
    void start(); // call last

    // ---- What a product adds
    virtual std::optional<PadSound> padSound (int pad) const = 0; // in PADS mode; none for a pad with another use
    virtual void useOtherPad (int) {}                             // ... one of those was pressed
    virtual bool isOtherPadLit (int) const { return false; }
    virtual juce::String otherPadHint (int) const { return {}; }
    virtual void useChannelKey (int channel, bool secondary) = 0; // while they do not mute, solo, send or erase
    virtual juce::String channelKeyHint (int channel) const = 0;
    virtual std::optional<juce::Colour> channelKeyLight (int channel) const = 0; // none: dark
    virtual bool padsNameDrums() const { return false; }          // a pad to a drum: ERASE and SAMP can be followed by one
    virtual std::vector<Setting> soundSettings() = 0;             // of the drum being worked on
    virtual void addMenuSettings (std::vector<Setting>&) {}

    // ---- For making a product's own controls
    juce::Point<int> spot (Place p) const { return layout.picture.spot (p.x, p.y); }
    LedButton& key (Place, LedButton::Look, const juce::String& name, std::function<juce::String()> hint);
    LedButton& smallKey (Place, const juce::String& name, std::function<juce::String()> hint);
    PanelKnob& round (const juce::String& id, Place);
    void deadKnob (Place, float lineAngle, const char* hint); // one that does nothing here
    static std::function<juce::String()> fixed (const char* text) { return [text] { return juce::String (text); }; }

    Setting dial (const juce::String& name, const juce::String& id, const juce::String& note = {});
    Setting onOff (const juce::String& name, const juce::String& id, const juce::String& note = {});
    Setting switchOf (const juce::String& name, const char* what); // the drum's channel's own
    juce::String channelId (int channel) const { return processor.machine().channels[channel].id; }
    int voice() const { return choiceOf ("voice"); }
    void chooseVoice (int v) { setChoice ("voice", v); refresh(); }
    void showSound (bool shown) { openPage (shown ? Page::sound : Page::steps); }
    void refresh();

    static inline const juce::Colour whiteLight { 0xfffafcff }, loudLight { 0xffff6e1c }, softLight { 0xff9a4414 }, playLight { 0xffffffff }, recordLight { 0xffff3a40 };

private:
    void addFunctions();
    void addProgramming();
    void addTransport();
    void addScreen();
    void addPads();
    void addSends();
    void addChannelKeys();

    void padPressed (int pad, bool secondary);
    juce::String padHint (int pad) const;
    void showPad (int pad);
    void channelKeyPressed (int channel, bool secondary);
    void useChannelKeysFor (ChannelKeys);
    void eraseVoices (std::uint32_t which);
    void arm (Armed);
    void turnPage (int by);
    void changeScale (int by);
    void tapTempo();
    void choosePatternNumber (int);
    void moveCursor (int by);
    void changeStep (int by);

    void openPage (Page);
    std::vector<Setting> settingsNow();
    void changeSetting (int by);
    void showSettingInStatus();
    void refreshScreen();

    DrumMachineProcessor& processor;
    const Layout layout;
    const int padsPerPage; // so many steps to a page, too
    std::vector<LedButton*> channelKeys, pads;
    LedButton *copyKey = nullptr, *eraseKey = nullptr, *lengthKey = nullptr, *muteKey = nullptr, *soloKey = nullptr, *sendKey = nullptr,
        *fillKey = nullptr, *playKey = nullptr, *stopKey = nullptr, *menuKey = nullptr, *soundKey = nullptr;
    DrumScreen* screen = nullptr;
    ChannelKeys channelKeysDo = ChannelKeys::ownUse;
    Armed armed = Armed::nothing;
    Page shownPage = Page::steps;
    int chosenSetting = 0;
    int page = 0;             // which of the pattern's pages the pads and the screen show
    int cursor = 0;           // the step the arrows are on
    int lastPad = -1;         // played in PADS mode
    bool following = true;    // the page goes along with the playing step
    std::vector<double> taps;
    std::uint32_t dice = 1;
};
} // namespace omega::ui
