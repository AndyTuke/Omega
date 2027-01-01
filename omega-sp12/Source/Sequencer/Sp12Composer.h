#pragma once

#include "Sequencer/Sp12Memory.h"
#include "Sequencer/Sp12Player.h"

#include <array>
#include <cstdint>

namespace omega::sp12
{
// Every key on the front. Seven and nine also say NO and YES; each of the eight of PROGRAMMING does one thing for songs and
// another for segments.
enum Key
{
    key0, keyNo = 7, keyYes = 9, keyLess, keyMore, keyEnter, keyTempo, keySetUp, keyDisk, keySync, keySample, keyMode,
    keyTrigger, keyRepeat, keySubSong, keyEnd, keyInsert, keyDelete, keyTempoChange, keyMixChange,
    keyPerform, keySelect, keyTap, keyRun, keyRecord, keyPlay,
    numKeys = keyPlay + keysInBank,
    keyMetronome = keyTrigger, keySwing = keyRepeat, keyCopy = keySubSong, keySignature = keyEnd, keyLength = keyInsert,
    keyErase = keyDelete, keyCorrect = keyTempoChange, keyStep = keyMixChange
};

// What is in the sound memory: how many values each place has, and which of them are the player's own.
struct Library
{
    static constexpr int room = 130208, longest = 65104; // five seconds, half of it at most for one sound
    std::array<int, numSounds> lengths {};
    std::uint32_t own = 0;
    bool isOwn (int s) const noexcept { return (own >> s & 1u) != 0; }
    int free() const noexcept
    {
        int used = 0;
        for (int s = 0; s < numSounds; ++s)
            used += isOwn (s) ? lengths[(std::size_t) s] : 0;
        return std::max (0, room - used);
    }
    int longestFor (int s) const noexcept { return std::min (longest, free() + (isOwn (s) ? lengths[(std::size_t) s] : 0)); }
};

// Work on the recordings and the files, which the audio thread leaves to others.
struct Order
{
    enum Kind : std::uint8_t { none, remove, copy, trim, clear, openFile, followSong, useOwnClock };
    std::uint8_t kind = none, sound = 0, to = 0;
    std::uint32_t start = 0, end = 0;
    bool needsEnd() const noexcept { return false; }
};

// What the keys work on, and what the display tells of.
struct Desk
{
    Memory& memory;
    Kit& kit;
    const Sp12Player& player;
    const Library& library;
    bool running = false, recording = false, hasInput = true, followsSong = false;
    int tempo = 1200; // in tenths
};

// What the sampling input does.
struct Meter
{
    enum Stage { idle, armed, sampling, done };
    Stage stage = idle;
    float level = 0.0f, peak = 0.0f;
    bool tooLoud = false;
};

// The display: two lines of sixteen, and where the cursor flashes, or -1. Below the space are signs of its own.
struct Lcd
{
    enum Sign : char { bar1 = 1, bar7 = 7, full, beginRepeat, endRepeat, note, mark };
    std::array<char, 32> text;
    int cursor = -1;
    Lcd() noexcept { text.fill (' '); }
    bool operator== (const Lcd&) const = default;
};

// The keys, the sliders and the display, as the original's manual tells it. It works on the desk it is handed. No clock, no
// sound, no JUCE.
class Sp12Composer
{
public:
    enum class Sampling { nothing, arm, force, stop };
    struct Answer
    {
        bool memory = false, kit = false; // changed
        bool beep = false;                // it cannot be done
        bool again = false;               // what is playing starts over: another song, or the other mode
        int tempo = 0;                    // wanted, in tenths, or 0
        Sampling sampling = Sampling::nothing;
        Order order;
        static Answer no() noexcept { Answer a; a.beep = true; return a; }
        static Answer ofMemory() noexcept { Answer a; a.memory = true; return a; }
        static Answer ofKit() noexcept { Answer a; a.kit = true; return a; }
        static Answer ofTempo (int t) noexcept { Answer a; a.tempo = t; return a; }
    };

    Answer press (Key, Desk&) noexcept;              // any but the play keys, TAP, RUN and RECORD
    Answer pick (int sound, Desk&) noexcept;         // a play key
    Answer slide (int slider, float value, Desk&) noexcept;
    bool record (Desk&) noexcept;                    // RECORD/EDIT in song mode: true when it has been dealt with
    void goHome() noexcept { screen = Screen::home; module = none; erases = false; }
    void started() noexcept;
    void stopped() noexcept { erases = false; }
    void showFor (const Desk&) noexcept;             // after the memory was replaced

    Lcd display (const Desk&, const Meter&) const noexcept;

    // ---- What the engine asks
    enum Module { none, setUp, disk, sync, sample };
    Module activeModule() const noexcept { return module; }
    int bank() const noexcept { return shownBank; }
    int lastSound() const noexcept { return std::max (lastPicked, 0); }
    bool slidersTune() const noexcept { return tunes; }
    bool isEditingSong() const noexcept { return edits; }
    bool isErasing() const noexcept { return erases; }
    bool isStepping() const noexcept { return screen == Screen::stepProgram; }
    std::uint32_t stepTick() const noexcept { return stepAt; }
    void setStepTick (std::uint32_t t) noexcept { stepAt = t; }
    bool takesTap() const noexcept { return screen == Screen::tempo; }
    bool isMeasuring() const noexcept { return screen == Screen::lengthBars || screen == Screen::lengthBeats; } // SEGMENT LENGTH, ready for RUN/STOP
    void count (std::uint32_t ticks) noexcept { counted = (std::int64_t) ticks; } // while it is measured in time; -1: no more
    void countOver() noexcept { counted = -1; }
    int sampleInto() const noexcept { return user1 + target; }
    int sampleValues (const Library& l) const noexcept;

private:
    enum class Screen : std::uint8_t
    {
        home, graph, message, tempo,
        beats, beatValue, lengthBars, lengthBeats, correct, metronome, swing, copyFrom, copyTo, copySure, copyTimes, erase, eraseSegmentSure, eraseSoundSure, stepProgram,
        end, endSure, changeKind, changeBy, changeOver, subSong, trigger, repeats, mixStep,
        setUpMenu, multi, exitMulti, dynamics, defineMix, selectMix, channel, decayTune, cutWhich, cut, cutKeep, removeWhich, removeSure, firstStep,
        midiChannel, midiMode, pitchKeys, special, clearSure, left, copySound, copySoundTo, copySoundSure, swapSound, swapSoundTo, swapSoundSure, defaultDecay, range,
        diskOrTape, diskMenu, diskSound, diskList,
        syncMenu, syncChoice,
        meter, sampleUser, sampleOver, sampleChannel, gain, threshold, sampleLength, sampling
    };
    // A number being typed or stepped through. digits 0: the arrows only.
    struct Field { int value = 0, low = 0, high = 0, digits = 0, typed = 0, entry = 0; };

    void ask (Screen, int value, int low, int high, int digits) noexcept;
    Answer say (const char* top, const char* bottom, Screen after) noexcept;
    bool type (int digit, Answer&) noexcept; // true when the number is complete
    Answer home (Key, Desk&) noexcept;
    Answer songKey (Key, Desk&) noexcept;
    Answer segmentKey (Key, Desk&) noexcept;
    Answer digit (int, Desk&) noexcept;
    Answer arrow (int by, Desk&) noexcept;
    Answer enter (Desk&) noexcept;
    Answer live (Desk&) noexcept;            // what follows a field while it changes
    Answer yesNo (bool yes, Desk&) noexcept;
    Answer toModule (Module, Desk&) noexcept;
    Answer setUpFunction (int, Desk&) noexcept;
    Answer specialFunction (int, Desk&) noexcept;
    Answer diskFunction (int, Desk&) noexcept;
    Answer sampleFunction (int, Desk&) noexcept;
    Answer put (Step, Desk&) noexcept;
    Answer next (Desk&) noexcept;
    bool isQuestion() const noexcept;
    bool showsCursor() const noexcept;
    Screen menu() const noexcept;
    int nextEmptyUser (const Library&) const noexcept;
    static bool hasOpenRepeat (const Song&, int before) noexcept;

    Screen screen = Screen::home, after = Screen::home;
    Module module = none;
    Field field;
    const char *topText = "", *bottomText = "";
    int shownBank = 0, first = 0, second = 0, lastPicked = -1; // first, second: what was chosen before, for what is asked now
    int place = 0;                                             // in the song
    int target = 0, sampleTenths = 25, browsed = 0;
    std::uint32_t stepAt = 0;
    std::int64_t counted = -1;
    std::array<float, 6> cutSliders { 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f };
    bool tunes = false, edits = false, erases = false;
};
} // namespace omega::sp12
