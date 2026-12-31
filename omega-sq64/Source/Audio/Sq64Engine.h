#pragma once

#include "Sequencer/Sq64Project.h"

#include <Modulation/PatchBay.h>
#include <Sequencer/BeatClock.h>
#include <Sequencer/HeldNotes.h>
#include <Sequencer/StrikeGate.h>

#include <array>
#include <cstdint>

namespace omega::sq64
{
struct Settings
{
    double tempo = 120.0, swing = 50.0;
    int source = StepClock::fromSong;
    bool hasHost = true;
    std::array<bool, numLines> muted {};
};

enum Input { inSync, numInputs };
enum Output { outMelody, outTrig = outMelody + 3 * numMelody, outSync = outTrig + 8, numOutputs }; // MOD, PITCH and GATE of each melody track

// Nineteen lines of steps playing the project's patterns. Where each is follows from the place in the song, so the song may
// jump and a render repeats. It makes no sound: notes go to whoever listens, volts to the sockets. No JUCE here.
class Sq64Engine
{
public:
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void noteChanged (int channel, int note, bool on, int velocity) = 0; // channel 1 to 16
        virtual void controllerChanged (int channel, int number, int value) = 0;
    };

    Sq64Engine (Project&, Listener&);
    static PatchBay makePatchBay();
    PatchBay& patchBay() noexcept { return bay; }

    void prepare (double engineSampleRate);
    void beginBlock (const Settings&);
    void tick();
    void tellPanel() noexcept; // where each line is now; every few milliseconds by itself, and at the end of a block

    void setHostTransport (double ppq, double bpm, bool playing) noexcept { clock.source().setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.source().midi().midiClockPulse(); }
    void midiStart() { clock.source().midi().midiStart(); toStart(); }
    void midiContinue() noexcept { clock.source().midi().midiContinue(); clock.setContinuing(); }
    void midiStop() noexcept { clock.source().midi().midiStop(); }
    void rejoinHost() noexcept { clock.source().rejoin(); }

    void setRunning (bool on, bool transport) { if (clock.source().setRunning (on, transport)) toStart(); }
    void pressStart() { setRunning (! isSwitchedOn(), clock.source().mayPlay()); }
    bool isSwitchedOn() const noexcept { return clock.source().isSwitchedOn(); }
    bool isRunning() const noexcept { return clock.source().isRunning(); }
    bool isMidiClockActive() const noexcept { return clock.source().midi().isMidiClockActive(); }

    // Keys played by hand, on the pads or over MIDI.
    void keyDown (int line, int note, int velocity);
    void keyUp (int line, int note);
    void midiNote (int channel, int note, int velocity); // to every line that listens there; velocity 0: it ends
    void allNotesOff();

    int playingStep (int line) const noexcept { return lines[(size_t) line].step; } // or -1
    double beatNow() const noexcept { return beat; }

private:
    static constexpr double forever = 1.0e15;
    struct Voice
    {
        int note = -1, channel = 0;
        double until = 0.0;  // in beats
        bool ties = false;   // rings on until the line's next step
        bool byHand = false; // until its key is let go
        std::uint32_t since = 0;
    };
    struct Line
    {
        double origin = 0.0;    // where its count began
        std::int64_t count = 0; // of the step to come
        double at = forever, startedAt = 0.0, stepBeats = 0.25;
        int step = -1, round = 0;
        std::int64_t skip = -1; // just played by hand and written there: not a second time
        // The slices, or the arpeggio, of the step that sounds.
        int slice = 0, numSlices = 1;
        double sliceAt = forever;
        std::uint64_t notes = 0, lastNotes = 0;
        std::int64_t arpFrom = 0;
        Sound sound;
        double slideNext = 0.0; // beats, into the next step
        int mod = 0, modTo = 0; // now, and at the end of the step if it moves there
        // A loop, from where it began.
        bool loops = false;
        double loopFrom = 0.0;
        int loopRate = 0;
        // A pattern to come.
        int wanted = -1;
        double wantedAt = 0.0;
        std::array<Voice, mostNotes> voices;
        std::uint32_t voicesInAll = 0, strikes = 0;
        // Its socket.
        float pitchFrom = 0.0f, pitchTo = 0.0f, pitch = 0.0f;
        double slideFrom = 0.0, slideBeats = 0.0;
        StrikeGate gate;
        int sentTo = -1, sentValue = -1; // the last controller
        int keysHeld = 0;
    };
    struct Lane { int slot = -1; double from = 0.0, until = forever; int startSlot = -1; double startFrom = 0.0; int asked = -1; double askedAt = 0.0; }; // a track's chain
    struct HandKey { int line = -1, note = 0, sounds = 0, step = -1; double from = 0.0; }; // sounds: the note it began, whatever the scale is by its end; no step: it only sounds
    struct Spot { double time; std::int64_t count; std::int64_t inCycle; }; // when a step comes, without swing; its count with whole rounds

    const Content& content() const noexcept { return project.shelf.playing (0); }
    Content& content() noexcept { return project.shelf.playing (0); }
    int patternOf (int line) const noexcept;
    Pattern& now (int line) noexcept { return content().patterns[(size_t) line][(size_t) patternOf (line)]; }
    const Pattern& now (int line) const noexcept { return content().patterns[(size_t) line][(size_t) patternOf (line)]; }
    void toStart();
    void findCycle() noexcept;
    Spot spotOf (const Line&, const Pattern&, std::int64_t count) const noexcept;
    double timeOf (int line, std::int64_t count) const noexcept;
    int stepIn (int line, std::int64_t count) const noexcept;
    void place (int line) noexcept;
    void placeChain (int track) noexcept;
    void placeAll() noexcept;
    void runChain (int track);
    void takeProject (bool inTheSongsPlace = false);
    double launchMoment (int line, int at) const noexcept;
    void takeWanted (int line);
    void watchLoop (int line);
    void play (int line);
    void beginStep (int line);
    void strike (int line, double at);
    int modOf (int line, const Step&, std::int64_t count) const noexcept;
    void setMod (int line, int step);
    double modNow (const Line&, const Pattern&) const noexcept;
    Voice& freeVoice (Line&);
    void start (int line, int note, int velocity, double until, bool ties, bool byHand = false);
    void end (Voice&);
    void endTied (int line, std::uint64_t except = 0);
    void endAll (bool handsToo = false);
    void write (int line, int note, int velocity, HandKey&);
    void writeEnd (const HandKey&);
    int channelOf (int line) const noexcept { return (line < numMelody ? project.globals.melody[(size_t) line].sends : project.globals.drums[(size_t) (line - numMelody)].sends) & 15; }
    void playControl (int channel, int note, int velocity);
    void sendControllers();
    void driveSockets();

    Project& project;
    Listener& listener;
    PatchBay bay;
    BeatClock clock;
    Settings settings;
    double sampleRate = 96000.0, beat = 0.0;
    double cycle = 4.0; // beats of the longest pattern: the others begin again with it
    double projectAt = -1.0;
    std::array<Line, numLines> lines;
    std::array<Lane, numTracks> lanes;
    std::array<HandKey, 16> handKeys {};
    HeldNotes sounding;
    int controlIn = 0, controlNote = -1, controlOn = 0;
};
} // namespace omega::sq64
