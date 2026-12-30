#pragma once

#include "Sequencer/OxiOneArps.h"
#include "Sequencer/OxiOneChords.h"
#include "Sequencer/OxiOneConvert.h"
#include "Sequencer/OxiOneGenerators.h"
#include "Sequencer/OxiOneMatrix.h"
#include "Sequencer/OxiOneMod.h"
#include "Sequencer/OxiOneProject.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace omega::oxione
{
enum Key
{
    keyBack, keyArranger, keyKeyboard, keyArp, keyShift,
    keyLoad, keyCopy, keyUndo, keySave, keyPaste, keyRandom, keyInit, keyPage, keyLfo, keyEnd, keyTrack, keyStep,
    key16, key32, key48, key64, keyStop, keyRec, keyPlay,
    keyPerf, keyMod, keyGen, keyFlow, keyMute,
    keySeq1, numKeys = keySeq1 + numSequencers
};

// What the panel does with its pads, keys and knobs, and what they and the screen show. It draws nothing and knows no
// window. A mouse has one finger, so a key that is held on the original stays down here: SHIFT for the next press, INIT, END,
// COPY and PASTE until they are used, MUTE and FLOW until pressed again; and a right-click holds any key or pad.
class OxiOneSurface
{
public:
    static constexpr int columns = 16, rows = 8, numKnobs = 4;
    using Colour = std::uint32_t; // 0xrrggbb; 0 is dark

    // What the panel needs of the device around it.
    struct Device
    {
        virtual ~Device() = default;
        virtual double tempo() const = 0;
        virtual void setTempo (double) = 0;
        virtual bool followsSong() const = 0; // so the tempo is not its own
        virtual int syncSource() const = 0;
        virtual void setSyncSource (int) = 0;
        virtual bool isMuted (int sequencer) const = 0;
        virtual void setMuted (int sequencer, bool) = 0;
        virtual int transposeOf (int sequencer) const = 0;
        virtual void setTranspose (int sequencer, int) = 0;
        virtual void pressPlay() = 0;
        virtual void stop() = 0;
        virtual bool isRunning() const = 0;
        virtual int playingStep (int sequencer, int row) const = 0;
        virtual void chooseMidiFile (int sequencer) = 0; // and give what is in it to takeClip
        virtual void changed() = 0; // the project is no longer as it was saved
    };

    OxiOneSurface (Project&, Device&);

    // ---- What the player does. held: with the right button, so it stays down.
    void padDown (int column, int row, bool held = false);
    void padDrag (int column, int row); // on to another pad with the button down
    void padUp();
    void keyDown (Key, bool held = false, double seconds = 0.0);
    void keyUp (Key);
    void holdShift (bool on) { down[(size_t) keyShift] = on; } // the computer's own
    void turn (int knob, int by);
    void tap (int knob);

    // ---- What is to be seen
    Colour padColour (int column, int row) const;
    enum class Light { off, dim, on, shifted };
    Light keyLight (Key) const;
    static Colour sequencerColour (int sequencer);
    struct Field { std::string name, value; bool lower = false, focused = false; bool operator== (const Field&) const = default; };
    struct Screen
    {
        bool isHome = true;
        std::string mode, source, tempo, pattern, division, scale; // the home page
        std::array<std::string, 4> bar;
        std::string title;           // the others
        std::vector<Field> fields;
        std::string message;         // over everything, for a moment
        bool operator== (const Screen&) const = default;
    };
    Screen screen() const;
    std::string keyHint (Key) const;
    std::string padHint (int column, int row) const;
    void second() { if (messageFor > 0) --messageFor; } // called some twenty times a second
    void projectWasLoaded();
    void takeClip (int sequencer, std::shared_ptr<const Clip>); // a MIDI file to play; nullptr: it could not be read

    int selected() const { return project.selected; }
    int row() const { return project.selectedRow; }

private:
    enum class View { steps, velocity, gates, repeats, lane, mods, keys, load, save, sockets, song, songPatterns, loop, perform };
    enum class Menu { none, setup, track, stepsAll, stepHeld, nudge, config, recording, socket, euclid, randomise, wander, arp, modLane, lfo, inputs, file, groove };
    struct Knob { std::string name, value; std::function<void (int)> turn; std::function<void()> tap; };

    Pattern& pattern() const { return project.shown (selected()); }
    int line() const { return std::min (row(), pattern().layers() - 1); }
    Track& lead() const { return pattern().rows() > 1 ? track() : pattern().tracks[0]; } // of the whole sequence
    Track& track() const { return pattern().tracks[(size_t) line()]; }
    Step& step (int at) const { return pattern().steps[(size_t) line()][(size_t) at]; }
    ScaleOnRoot scale() const { return pattern().scaleOnRoot(); }
    bool isDown (Key k) const { return down[(size_t) k] || latched[(size_t) k]; }
    int stepOf (int column) const { return page * pageSteps + column; }
    int noteOfRow (int padRow) const { return std::clamp (scale().note (baseDegree() + rows - 1 - padRow), 0, 127); }
    int baseDegree() const;

    Pattern& edit();                                     // the pattern, remembered for UNDO as it was before this press
    void edited() { device.changed(); }
    void say (std::string text) { message = std::move (text); messageFor = 30; }
    void turnTo (View v) { view = view == v ? View::steps : v; menu = Menu::none; menuPage = 0; }
    void open (Menu m) { menu = menu == m ? Menu::none : m; menuPage = 0; }
    void settle() // no page that this sequencer's mode does not have
    {
        if (isPlayer() ? view == View::velocity || view == View::gates || view == View::repeats || view == View::lane
            : isMatrix() ? view == View::velocity || view == View::gates || view == View::repeats : view == View::lane)
            view = View::steps;
    }
    void letGo (Key k) { latched[(size_t) k] = false; }
    void select (int sequencer);
    void pressSequencer (int sequencer, bool shifted);
    void pressStep (int column, int padRow, bool held);
    void pressLevel (int column, int padRow, bool canRemove);
    void pressSlot (int column, int sequencer);
    void pressSocket (int column, int sequencer);
    void pressPage (int which, bool shifted);
    void playKey (int column, int padRow);
    void endKey();
    void pressChordPad (int column, int padRow, bool held); // the keyboard's pads that choose a chord
    Colour chordPadColour (int column, int padRow) const;
    std::string chordPadHint (int column, int padRow) const;
    bool isChords() const { return pattern().getMode() == Mode::chord; }
    Chord handChord() const { return Chord::from (project.handChord); }
    // A tune made up by luck: the pads say what is likely.
    bool isTune() const { return pattern().getMode() == Mode::stochastic; }
    void pressTune (int column, int padRow, bool canClear);
    Colour tuneColour (int column, int padRow) const;
    std::string tuneHint (int column, int padRow) const;
    // A matrix: four tracks side by side, each with its sixteen steps, the pads of its lanes and its own along the bottom.
    bool isMatrix() const { return pattern().getMode() == Mode::matriceal; }
    int laneOn() const { return lanes[(size_t) line()]; }
    Lane& laneNow() const { return pattern().matrix[(size_t) line()].lanes[(size_t) laneOn()]; }
    void pressMatrix (int column, int padRow, bool held);
    void pressLane (int column, int padRow);
    void setLaneEnd (int at);
    Colour laneColour (int kind, int value) const;
    Colour matrixColour (int column, int padRow) const;
    std::string matrixHint (int column, int padRow) const;
    std::vector<Knob> matrixKnobs() const;
    void generateLane();
    // Stages: a DOMINO's triggers and the notes they move on, or a SAGA's steps of different lengths, all on the pads at once
    // with a keyboard under them that gives the ones held their notes.
    bool isDomino() const { return pattern().getMode() == Mode::domino; }
    bool isSaga() const { return pattern().getMode() == Mode::saga; }
    bool hasStages() const { return isDomino() || isSaga(); }
    struct Place { int layer = -1, at = 0, note = -1; }; // a step of a layer, or a key
    Place placeOf (int column, int padRow) const;
    void pressStage (int column, int padRow, bool held);
    void setEnds (int at);
    void chooseLayer (int knob);
    Colour stageColour (int column, int padRow) const;
    std::string stageHint (int column, int padRow) const;
    std::vector<Knob> stageKnobs() const;
    // A MIDI file: a row for each of its bars.
    bool isPlayer() const { return pattern().getMode() == Mode::player; }
    Colour clipColour (int column, int padRow) const;
    std::string clipHint() const;
    std::uint64_t notesNow() const; // of the step it is on
    // The song: a row for each sequencer, a column for each of its slots.
    SongSlot& slotNow() const { return project.song().lanes[(size_t) selected()][(size_t) songColumn]; }
    template <typename F> void changeSong (F&& f);
    bool isSwappable (int sequencer); // not while the song plays it
    void pressSong (int column, int sequencer, bool held);
    void pressSongPattern (int column, int sequencer);
    void moveSlot (int by);
    void armSong();
    Colour songColour (int column, int sequencer) const;
    std::string songHint (int column, int sequencer) const;
    std::vector<Knob> songKnobs() const;
    // A loop of a few steps, and what can be done to all eight at once.
    Loop& loopNow() const { return project.loops[(size_t) selected()][(size_t) line()]; }
    void toggleLoop();
    void pressLoop (int column, int padRow);
    Colour loopColour (int column, int padRow) const;
    std::vector<Knob> loopKnobs() const;
    void pressPerform (int column, int sequencer);
    Colour performColour (int column, int sequencer) const;
    std::string performHint (int column, int sequencer) const;
    std::vector<Knob> transposeKnobs() const;
    // All eight sequencers as they were, to come back to.
    struct Snapshot { std::array<std::unique_ptr<Pattern>, numSequencers> patterns; std::array<std::uint8_t, numSequencers> slots {}; };
    void takeSnapshot();
    void endSnapshot (bool goesBack);
    // The eight lines of modulation: bars that go up from the bottom, or down from the top in red.
    ModLane& modNow() const { return pattern().mods[(size_t) modLane]; }
    void pressMod (int column, int padRow, bool canClear);
    void turnMod (int which, int by);
    void randomMod();
    Colour modColour (int column, int padRow) const;
    std::vector<Knob> modKnobs() const;
    bool hasHomeKnobs() const { return view < View::mods || view == View::load || view == View::save || view == View::sockets; }
    bool arpIsOfSteps() const { return view != View::keys && (isChords() || pattern().getMode() == Mode::poly); }
    void placeNote (int at, int note);
    void tieTo (int column);
    void shift (int across, int up);
    void clearLine();
    void duplicate();
    void stretch (bool longer);
    void copyFrom (int at);
    void pasteTo (int at);
    void undo (bool again);
    void setMode (Mode);
    void load (int sequencer, int slot);
    void save (int sequencer, int slot);
    void tapTempo (double seconds);
    std::unique_ptr<Pattern> copyOf (int sequencer) const { return std::make_unique<Pattern> (pattern (sequencer)); }
    Pattern& pattern (int sequencer) const { return project.shown (sequencer); }
    template <typename F> void changeSteps (F&& f);      // those held, or all of the line
    std::vector<Knob> knobs() const;
    std::vector<Knob> generatorKnobs() const;
    void generate();                                     // GEN's or RANDOM's, from the pattern as it was when the page was opened
    int pagesOf (Menu m) const { return m == Menu::stepsAll || m == Menu::stepHeld ? (isMatrix() || (isDomino() && line() == 0) ? 1 : isDomino() ? 2 : isChords() ? 4 : 3) : m == Menu::euclid ? (isMatrix() ? 1 : pattern().getMode() == Mode::multitrack && line() < numDrumLines ? 3 : 2) : m == Menu::arp || m == Menu::modLane || m == Menu::lfo ? 2 : 1; }
    std::string titleOf (Menu) const;
    Colour stepColour (int column, int padRow) const;

    Project& project;
    Device& device;
    View view = View::steps;
    Menu menu = Menu::none;
    int menuPage = 0, page = 0, octave = 0, keyOctave = 3, socket = 0, wantedMode = -1;
    std::array<int, numMatrixTracks> lanes {}; // the one each of a matrix's tracks shows
    int modLane = 0;
    bool drawsDown = false;
    bool firstKey = false; // the next key takes the place of what the steps held have
    int handAt = 0; // where the knob being recorded has got to
    int bank = 0; // of the chord types shown: 0 or 1
    int keyVelocity = 100, lastNote = 48, playedNote = -1, playedRow = 0, playedSequencer = 0;
    int pressedColumn = -1, pressedRow = -1, lastKnob = -1;
    std::array<bool, 4> lowerRow {};
    std::array<bool, numKeys> down {}, latched {};
    std::uint64_t heldLow = 0, heldHigh = 0; // the steps held, bit by bit
    bool follows = false, previews = false, shiftUsed = false, gestureSaved = false;
    std::string message;
    int messageFor = 0;
    std::vector<double> taps;

    bool isHeld (int at) const { return ((at < 64 ? heldLow >> at : heldHigh >> (at - 64)) & 1) != 0; }
    void hold (int at, bool on) { auto& w = at < 64 ? heldLow : heldHigh; const auto bit = std::uint64_t { 1 } << (at & 63); w = on ? w | bit : w & ~bit; }
    bool anyHeld() const { return (heldLow | heldHigh) != 0; }
    int firstHeld() const { for (int i = 0; i < maxSteps; ++i) if (isHeld (i)) return i; return 0; }

    struct Past { int sequencer; std::unique_ptr<Pattern> was; std::unique_ptr<Song> song; std::uint8_t slot = 0; }; // a pattern and its place, or the song
    void remember (int sequencer);
    std::unique_ptr<Snapshot> snapshot;
    std::unique_ptr<SongSlot> copiedSlot;
    int songColumn = 0, songPage = 0, loopFrom = -1;
    std::vector<Past> past, future;
    std::vector<Step> copiedSteps;
    std::unique_ptr<Matrix> copiedMatrix;
    EuclidSettings euclidean;
    RandomSettings randomising;
    std::unique_ptr<Pattern> generateFrom;
    int generateFor = -1, seed = 1; // the sequencer and line it is of
    std::unique_ptr<Pattern> copiedPattern;
};
} // namespace omega::oxione
