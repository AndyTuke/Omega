#pragma once

#include "Sequencer/Sq64Project.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace omega::sq64
{
enum Key
{
    keyTap, keyRec, keyStop, keyPlay, keyControl, keyGate, keyPitch, keyMod, keyLoop,
    keyBar1, keyBar2, keyBar3, keyBar4, keyGlobal, keyProjects, keyPatterns, keyShift, keyA, keyB, keyC, keyD, numKeys
};
enum KnobAt { knobTempo, knobSwing, knobParam1, knobParam2, knobParam3, knobParam4, numKnobs };

// What the panel does with its pads, keys and knobs, and what they and the display show. It draws nothing and knows no window.
// A mouse has one finger, so a right-click holds a key or a pad down until it is right-clicked again or another key is
// pressed, and a click latches SHIFT, as pressing it twice does on the original.
class Sq64Surface
{
public:
    static constexpr int columns = 16, rows = 4;
    using Colour = std::uint32_t; // 0xrrggbb; 0 is dark

    // What the panel needs of the device around it.
    struct Device
    {
        virtual ~Device() = default;
        virtual double tempo() const = 0;
        virtual void setTempo (double) = 0;
        virtual bool followsSong() const = 0; // so the tempo is not its own
        virtual double swing() const = 0;     // percent, 50 is straight
        virtual void setSwing (double) = 0;
        virtual int syncSource() const = 0;
        virtual void setSyncSource (int) = 0;
        virtual bool isMuted (int line) const = 0;
        virtual void setMuted (int line, bool) = 0;
        virtual void pressPlay() = 0;
        virtual void stop() = 0;
        virtual bool isRunning() const = 0;
        virtual bool hasProject (int slot) const = 0;
        virtual int currentProject() const = 0;
        virtual std::string projectName (int slot) const = 0;
        virtual void loadProject (int slot) = 0;
        virtual void saveProject (int slot) = 0;
        virtual void clearProject (int slot) = 0; // the saved one; -1: the one being played
        virtual void changed() = 0;               // the project is no longer as it was saved
    };

    Sq64Surface (Project&, Device&);

    // ---- What the player does. held: with the right button, so it stays down.
    void padDown (int column, int row, bool held = false);
    void padDrag (int column, int row); // on to another pad with the button down
    void padUp();
    void keyDown (Key, bool held = false, double seconds = 0.0);
    void keyUp (Key);
    void holdShift (bool on) { computersShift = on; }
    void turn (int knob, int by);

    // ---- What is to be seen
    Colour padColour (int column, int row) const;
    enum class Light { off, dim, on, white };
    Light keyLight (Key) const;
    struct Field { std::string name, value; bool operator== (const Field&) const = default; };
    struct Screen
    {
        std::array<Field, 4> fields;
        std::string line; // along the bottom
        bool operator== (const Screen&) const = default;
    };
    Screen screen() const;
    std::string keyHint (Key) const;
    std::string knobHint (int knob) const;
    std::string padHint (int column, int row) const;
    void second(); // called some twenty times a second
    void projectWasLoaded();

private:
    enum class View { gate, pitch, keyboard, mod, loop, control, global, projects, patterns, chain };
    struct Knob { std::string name, value; std::function<void (int)> turn; };
    struct GlobalPage { int column, row; const char* title; std::vector<Knob> knobs; };
    struct Spot { int line = -1, step = 0; };

    static constexpr Colour red = 0xff3b3b, white = 0xffffff, dimRed = 0x6b1a1a, faint = 0x351010;
    bool shift() const { return latchedShift || computersShift; }
    bool isHeld (Key k) const { return heldKey == k; }
    bool blinks() const { return (ticks / 6) % 2 == 0; }
    int lineOf (int t) const { return t == drumTrack ? numMelody + drum : t; }
    int line() const { return lineOf (track); }
    int patternOf (int l) const { return std::clamp<int> (project.patternOn[(size_t) l], 0, numPatterns - 1); }
    Pattern& pattern (int l) const { return project.content().patterns[(size_t) l][(size_t) patternOf (l)]; }
    Pattern& pattern() const { return pattern (line()); }
    Spot spotOf (int column, int row) const;
    int topStep (int column) const { return bar * barSteps + column; } // of the row of steps over a keyboard
    bool isStepView() const { return view == View::gate || view == View::pitch || view == View::mod; }
    int noteOfPad (int column, int row) const;     // on the keyboard; -1: none
    int drumOfPad (int column, int row, int& velocity) const;
    int stepOfDrumPads (int column, int row) const;
    void edited() { device.changed(); }
    void say (std::string text) { message = std::move (text); messageFor = 40; }

    void show (View);
    void chooseTrack (int t);
    void pressShifted (int column, int row);
    void pressStep (int column, int row, bool held);
    void pressKeyboard (int column, int row, bool held);
    void pressLoop (int column, int row);
    void pressPattern (int column, int row);
    void pressChain (int column, int row);
    void pressProject (int slot);
    void pressControl (int column, int row, bool on);
    void pressGlobal (int column, int row);
    void pressBar (int which);
    void playNote (int l, int note, int velocity);
    void endNote();
    void toggleNote (int note);
    void copySteps (Spot to);
    void beginStepRecording (int t);
    void clearLine (int l);
    void takeBack();
    void remember (std::vector<std::pair<int, int>> which); // (line, pattern) pairs, for taking a CLEAR back
    template <typename F> void changeHeld (F&& f);
    std::vector<std::pair<int, int>> ofTrack (int t, int which) const; // its lines' patterns; with D on show, only the drum chosen
    int controlValue (int which) const { return controls[(size_t) which]; }

    std::vector<Knob> knobs() const;
    std::vector<Knob> gateKnobs() const;
    std::vector<Knob> pitchKnobs() const;
    std::vector<Knob> modKnobs() const;
    std::vector<GlobalPage> globalPages() const;
    std::string whereItIs() const;
    Colour stepColour (Spot) const;

    Project& project;
    Device& device;
    View view = View::gate;
    int track = 0, drum = 0, bar = 0, zoom = -1; // zoom: the track shown on all the pads, or -1 for a row each
    bool latchedShift = false, computersShift = false;
    int heldKey = -1;
    // The steps held down, all of one line.
    int heldLine = -1;
    std::uint64_t heldSteps = 0;
    bool paints = false, paintsOn = false;
    int copyLine = -1;       // SHIFT with steps held: waiting for where they go
    std::uint64_t copySteps_ = 0;
    int noteIn = 0;          // of the held step's, the one PARAM2 has chosen
    int octave = 0;          // of the keyboard
    bool setsGate = true;
    int lastNote = 60, playingLine = -1, playingNote = -1;
    int loopType = 0, loopFirst = -1, loopLast = -1, loopLine = -1;
    int action = 0;          // of PROJECTS, PATTERNS and chains
    int asksColumn = -1, asksRow = -1; // what is to be confirmed with 1, or left with 4
    int letterAt = 0;
    std::uint64_t newName = 0;
    int globalPage = 0, globalDrum = -1;
    std::array<std::uint8_t, 64 + 4 + 16> controls {};
    int controlPadDown = -1;
    bool waitsForTrack = false; // REC while stopped: the track to record step by step
    struct Cleared { std::vector<std::pair<int, int>> which; std::vector<std::unique_ptr<Pattern>> were; } cleared;
    std::vector<double> taps;
    std::uint32_t oddsMade = 1;
    std::string message;
    int messageFor = 0, ticks = 0;
};
} // namespace omega::sq64
