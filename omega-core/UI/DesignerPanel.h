#pragma once

#include "UI/DrumPanelBase.h"

#include <array>

namespace omega::ui
{
// The front panel of Behringer's bigger analogue drum machines (the RD-8, the RD-9): a key for each drum, sixteen step keys
// that also choose patterns and settings, a number in red digits and a wheel. A product's editor calls build() with its
// places, adds its knobs and one addChannelKey() for each drum, and calls start(). Its drums and mixer channels are the same.
class DesignerPanel : public DrumPanelBase
{
protected:
    struct Layout
    {
        PictureMap picture;
        const char* channelKeysName; // what the hints call the drums' keys
        const char* sendName;        // printed on the key that sends drums to the wave designer
        Place master, phones, cutoff, resonance, highPass, filterOn, attack, sustain, signalLamp, send;
        std::array<Place, 4> edit;   // SAVE COPY ERASE DUMP
        std::array<Place, 3> modes;  // SONG PATTERN STEP
        Place sync;
        std::array<Place, 4> syncLamps; // INT MIDI USB TRIG
        Place tap, display, data, dataMode;
        std::array<Place, 4> dataLamps; // TEMPO SWING PROB FLAM
        Place scroll, back, length, forward;
        std::array<Place, 4> pageLamps, countLamps, counts; // 16 32 48 64; 1 2 4 8
        Place stepRepeat, noteRepeat, trigger, mute, solo, settings, fill, record, stop, play;
        std::array<Place, 16> steps;
        std::array<juce::Colour, 16> stepColours;
        LedButton::Look stepLook = LedButton::Look::keyStep;
        int stepHeight = 58;
        bool stepAccents = false;    // a step pressed again gets an accent of its own (Loudness::soft), and comes off at the third press
        juce::Colour cap, capLine;   // of the knobs of the output and the filter
        bool drums = false;          // they, and the DATA wheel, are tall black drums; capLine is their mark
    };

    DesignerPanel (DrumMachineProcessor&, const Layout&);
    void build();
    void refresh() override;

    void useChannelKey (int channel, bool secondary) override;
    juce::String channelKeyHint (int channel) const override;
    std::optional<juce::Colour> channelKeyLight (int channel) const override;
    juce::String fillHint() const override;

private:
    class Digits;
    enum KeyMode { choosePattern, writeSteps }; // the "mode" parameter
    enum Data { tempoData, swingData, chanceData, flamData, numData };
    enum Function { midi, usb, clock, map, prefs, filter, poly, random, chance, flam, repeats, firstScale }; // of the step keys after SETTINGS
    static constexpr int keysPerPage = 16, firstFill = 12; // of each sixteen patterns the last four are the fills

    void addEditAndMode();
    void addDisplay();
    void addScrolling();
    void addRepeats();
    void addStepKeys();

    bool isChoosingPatterns() const { return armed == Armed::copy || (choiceOf ("mode") == choosePattern && ! isMarking() && armed != Armed::length && armed != Armed::settings); }
    bool isMarking() const { return armed >= Armed::poly; } // SETTINGS has given the step keys a job that lasts
    int lengthOfVoice() const; // its own, or the pattern's
    bool canAccentSteps() const { return layout.stepAccents && voice() >= processor.machine().firstVoice; }
    void stepKeyPressed (int key, bool secondary);
    void useFunction (int which, bool secondary);
    void markStep (int step);
    juce::String stepKeyHint (int key) const;
    void showStepKey (int key);
    void turnPage (int by);
    void countPressed (int which);
    int countShown() const; // 0 to 3, or -1
    void changeData (int steps);
    juce::String dataText() const;
    void say (const juce::String& fourDigits); // on the display, for a moment

    const Layout layout;
    std::array<LedButton*, keysPerPage> stepKeys {};
    LedButton *lengthKey = nullptr, *settingsKey = nullptr, *scrollKey = nullptr, *stepRepeatKey = nullptr, *noteRepeatKey = nullptr;
    std::array<LedButton*, 4> countKeys {};
    Digits* digits = nullptr;
    int page = 0;                // which sixteen steps the keys show
    bool following = true;       // ... goes along with the playing step
    int data = tempoData;        // what the display shows and the wheel turns
    bool countsAreNotes = false; // the 1 2 4 8 keys set NOTE REPEAT, not STEP REPEAT
    int markTimes = 1;           // while marking repeats: 0 to 3 for 1, 2, 4, 8
    juce::String message;
    int messageTicks = 0, shownPattern = -1;
};
} // namespace omega::ui
