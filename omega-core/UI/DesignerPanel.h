#pragma once

#include "UI/DigitDisplay.h"
#include "UI/DrumPanelBase.h"

#include <array>
#include <functional>
#include <optional>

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
        // A machine whose names are printed over plain keys, as the RS-9's are: these have no names on them.
        bool namesOverKeys = false;
        float displayScale = 1.0f;
        int dataSize = 0;            // the DATA wheel's, if not the usual
        std::optional<Place> accent; // a key that gives new steps an accent of their own
        bool drums = false;          // they, and the DATA wheel, are tall black drums; capLine is their mark
    };

    DesignerPanel (DrumMachineProcessor&, const Layout&);
    void build(); // without the places of the output and the filter if the machine makes no sound

    // What a key after SETTINGS does that only this product has, until SETTINGS again: the display shows it and the wheel
    // turns it, and the step keys, if it wants them, are its own.
    struct Job
    {
        std::function<void (int)> turn;
        std::function<juce::String()> text, hint; // for the display
        std::function<void (int)> useStep = {};
        std::function<bool (int)> isStepLit = {};
        std::function<juce::String (int)> stepHint = {};
    };
    void startJob (Job j) { job = std::move (j); arm (Armed::own); }
    void say (const juce::String& fourDigits); // on the display, for a moment
    virtual bool useOwnFunction (int) { return false; } // a step key, 0 to 15, after SETTINGS; true: done
    virtual juce::String ownFunctionHint (int) const { return {}; }
    void refresh() override;

    void useChannelKey (int channel, bool secondary) override;
    juce::String channelKeyHint (int channel) const override;
    std::optional<juce::Colour> channelKeyLight (int channel) const override;
    juce::String fillHint() const override;

private:
    enum KeyMode { choosePattern, writeSteps, chooseSongs }; // the "mode" parameter
    enum Data { tempoData, swingData, chanceData, flamData, numData };
    enum Function { midi, usb, clock, map, prefs, filter, poly, random, chance, flam, repeats, firstScale }; // of the step keys after SETTINGS
    static constexpr int keysPerPage = 16, firstFill = 12; // of each sixteen patterns the last four are the fills

    void addEditAndMode();
    void addDisplay();
    void addScrolling();
    void addRepeats();
    void addStepKeys();

    bool isChoosingPatterns() const { return (armed == Armed::copy && ! keysAreForSongs()) || (choiceOf ("mode") == choosePattern && ! isMarking() && armed != Armed::length && armed != Armed::settings); }
    bool isChoosingSongs() const { return choiceOf ("mode") == chooseSongs && ! isMarking() && armed != Armed::length && armed != Armed::settings; }
    // In PATTERN with AUTO SCROLL and RECORD on, a step key puts its pattern in the song.
    bool isWritingSong() const { return isChoosingPatterns() && armed != Armed::copy && isPlayingSongs() && isRecording(); }
    bool keysAreForSongs() const override { return choiceOf ("mode") == chooseSongs; }
    bool keysAreForParts() const override { return isWritingSong() && partNow().times > 0; }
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
    static juce::String digitsFor (int pattern);
    bool scrollsSong() const { return (isChoosingPatterns() || isChoosingSongs()) && armed != Armed::copy && isPlayingSongs() && partNow().times > 0; } // << and >>
    bool hasJob() const { return armed == Armed::own; }

    const Layout layout;
    std::array<LedButton*, keysPerPage> stepKeys {};
    LedButton *lengthKey = nullptr, *settingsKey = nullptr, *scrollKey = nullptr, *stepRepeatKey = nullptr, *noteRepeatKey = nullptr, *accentKey = nullptr;
    std::array<LedButton*, 4> countKeys {};
    DigitDisplay* digits = nullptr;
    int page = 0;                // which sixteen steps the keys show
    bool dataIsTimes = false;    // while writing a song the wheel sets the part's repeats
    bool following = true;       // ... goes along with the playing step
    int data = tempoData;        // what the display shows and the wheel turns
    bool accentNew = false;      // ACCENT is on
    std::optional<Job> job;
    bool countsAreNotes = false; // the 1 2 4 8 keys set NOTE REPEAT, not STEP REPEAT
    int markTimes = 1;           // while marking repeats: 0 to 3 for 1, 2, 4, 8
    juce::String message;
    int messageTicks = 0, shownPattern = -1;
};
} // namespace omega::ui
