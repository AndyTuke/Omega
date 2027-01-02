#pragma once

#include "Plugin/DrumMachineProcessor.h"
#include "UI/PanelEditor.h"
#include "UI/PanelPrinter.h"

#include <optional>

namespace omega::ui
{
// What the front panels of Behringer's drum machines have in common, whatever kind they are: their framed keys and flat knobs,
// the keys that play, copy and erase patterns, the mixer's MUTE, SOLO and SEND on one key for each channel, and the filter
// section. DrumPanel (pads and a screen) and DesignerPanel (sixteen step keys and a number) are made of it.
class DrumPanelBase : public PanelEditor
{
protected:
    using Place = juce::Point<float>; // on the picture the panel is measured from
    using Look = LedButton::Look;
    enum class ChannelKeys { ownUse, mute, solo, send }; // what the channels' keys do
    enum class Armed { nothing, length, copy, erase, sound, settings, poly, chance, flam, repeats, own }; // what the next pad or step key is for; own: something only this product has
    static constexpr int patternsPerBank = 16;

    DrumPanelBase (DrumMachineProcessor&, const PictureMap&, const char* channelKeysName); // the name: what the hints call them
    void start(); // call last
    virtual void refresh() = 0;

    // ---- What a product adds
    virtual void useChannelKey (int channel, bool secondary) = 0; // while they do not mute, solo, send or erase
    virtual juce::String channelKeyHint (int channel) const = 0;
    virtual std::optional<juce::Colour> channelKeyLight (int channel) const = 0; // none: dark

    // ---- Making controls
    juce::Point<int> spot (Place p) const { return picture.spot (p.x, p.y); }
    LedButton& key (Place, Look, const juce::String& name, std::function<juce::String()> hint);
    LedButton& smallKey (Place, const juce::String& name, std::function<juce::String()> hint);
    LedButton& onOffKey (Place, Look, const juce::String& name, const char* id, std::function<juce::String()> hint); // lit while it is on
    PanelKnob& round (const juce::String& id, Place);
    void deadKnob (Place, float lineAngle, const char* hint); // one that does nothing here
    void setDrums (juce::Colour mark) { drumMark = mark; } // before any knob: they are tall black drums instead
    void setCaps (juce::Colour cap, juce::Colour line) { caps = { cap, line }; } // before any knob: they have flat caps instead
    static std::function<juce::String()> fixed (const char* text) { return [text] { return juce::String (text); }; }

    virtual juce::String fillHint() const { return "AUTO FILL: a drum fill from here to the end of the bar, while a pattern plays"; }
    void addTransport (Place record, Place stop, Place play, Look);
    void addCopyAndErase (Place copy, Place erase, std::function<juce::String()> copyHint, std::function<juce::String()> eraseHint);
    void addFillAndTrigger (Place fill, Place trigger, Look fillLook, Look triggerLook, const juce::String& fillName, const juce::String& triggerName);
    void addMixKeys (Place mute, Place solo, Look, std::optional<Place> send, const juce::String& sendName);
    void addFilter (Place cutoff, Place resonance, Place highPass, Place filterOn, Place attack, Place sustain, Place signalLamp);
    LedButton& addChannelKey (Place, Look, const juce::String& name); // for the next channel
    static std::function<void (juce::Graphics&, juce::Point<float>)> twoTriangles (float way); // << and >>, a key's sign

    // ---- What the keys do
    juce::String channelId (int channel) const { return processor.machine().channels[channel].id; }
    int voice() const { return choiceOf ("voice"); }
    void chooseVoice (int v) { setChoice ("voice", v); refresh(); }
    void arm (Armed);
    void useChannelKeysFor (ChannelKeys);
    void showChannelKeys();
    void showSharedKeys(); // copy, erase, play, stop, fill, and the three that borrow the channels' keys
    void eraseVoices (std::uint32_t which);
    void eraseAll();
    void pasteInto (int pattern);
    void choosePatternNumber (int);
    void setLength (int steps);
    void randomise (bool everyDrum);
    void tapTempo();
    bool tempoIsTheDaws(); // says so if it is
    juce::String repeatHint (const char* id, const char* name, const char* what) const;
    void addToDial (const juce::String& id, float normalised);

    // ---- Songs: a list of parts, each a pattern and how often it plays. songPart is the part being worked on.
    int song() const { return choiceOf ("song"); }
    bool isPlayingSongs() const { return choiceOf ("playSong") != 0; }
    bool isRecording() const { return choiceOf ("record") != 0; }
    DrumSongs::Part partNow() const { return processor.songs().part (song(), songPart); }
    juce::String describeSong() const;
    void chooseSong (int);
    void goToPart (int which); // and its pattern; stopped, PLAY begins there
    void addPart (int pattern);
    void setPartTimes (int times);
    void removePart();
    void followSong(); // to the part now playing
    // While a panel's keys are for songs, COPY and ERASE are too.
    virtual bool keysAreForSongs() const { return false; }
    virtual bool keysAreForParts() const { return false; } // ERASE takes out the part
    int songPart = 0, copiedSong = -1;

    struct Scale { int stepsPerQuarter; const char* name; };
    static constexpr Scale scales[] = { { 2, "1/8" }, { 3, "1/8 T" }, { 4, "1/16" }, { 6, "1/16 T" }, { 8, "1/32" } };
    int scaleIndex() const; // of the pattern chosen
    void setScale (int index);
    void changeScale (int by);

    static inline const juce::Colour whiteLight { 0xfffafcff }, loudLight { 0xffff6e1c }, softLight { 0xff9a4414 }, playLight { 0xffffffff }, recordLight { 0xffff3a40 };

    DrumMachineProcessor& processor;
    LedButton *playKey = nullptr, *stopKey = nullptr;
    Armed armed = Armed::nothing;

private:
    std::optional<DrumPattern>& clipboard();
    void channelKeyPressed (int channel, bool secondary);
    juce::String channelKeyText (int channel) const;

    const PictureMap picture;
    const char* const channelKeysName;
    std::vector<LedButton*> channelKeys;
    LedButton *copyKey = nullptr, *eraseKey = nullptr, *muteKey = nullptr, *soloKey = nullptr, *sendKey = nullptr, *fillKey = nullptr;
    ChannelKeys channelKeysDo = ChannelKeys::ownUse;
    std::vector<double> taps;
    std::uint32_t dice = 1;
    struct Caps { juce::Colour cap, line; };
    std::optional<Caps> caps;
    std::optional<juce::Colour> drumMark;
};
} // namespace omega::ui
