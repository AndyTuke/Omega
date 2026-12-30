#pragma once

#include "Sequencer/OxiOneMatrix.h"
#include "Sequencer/OxiOneMod.h"
#include "Sequencer/OxiOneProject.h"

#include <Modulation/PatchBay.h>
#include <Sequencer/BeatClock.h>
#include <Sequencer/HeldNotes.h>
#include <Sequencer/StrikeGate.h>

#include <array>
#include <cstdint>

namespace omega::oxione
{
struct Settings
{
    double tempo = 120.0;
    int source = StepClock::fromSong;
    bool hasHost = true;
    std::array<bool, numSequencers> muted {};
    std::array<int, numSequencers> transpose {}; // semitones, kept to the scale
};

enum Input { inCv1, inCv2, inClock, numInputs };
enum Output { outCv1, outGate1 = outCv1 + numCvs, outClock = outGate1 + numGates, numOutputs };

// Eight sequencers playing the project's patterns. Where each is follows from the place in the song, so the song may jump
// and a render repeats. It makes no sound: notes go to whoever listens, volts to the sockets. No JUCE here.
class OxiOneEngine
{
public:
    struct Listener
    {
        virtual ~Listener() = default;
        virtual void noteChanged (int channel, int note, bool on, int velocity) = 0; // channel 1 to 16
        virtual void controllerChanged (int channel, int what, int value) = 0;           // what: of send::
        virtual void programChanged (int channel, int bank, int program) = 0;            // from 0; no bank: -1
    };

    OxiOneEngine (Project&, Listener&);
    static PatchBay makePatchBay();
    PatchBay& patchBay() noexcept { return bay; }

    void prepare (double engineSampleRate);
    void beginBlock (const Settings&);
    void tick();

    void setHostTransport (double ppq, double bpm, bool playing) noexcept { clock.source().setHostTransport (ppq, bpm, playing); }
    void midiClockPulse() noexcept { clock.source().midi().midiClockPulse(); }
    void midiStart() { clock.source().midi().midiStart(); toStart(); }
    void midiContinue() noexcept { clock.source().midi().midiContinue(); clock.setContinuing(); }
    void midiStop() noexcept { clock.source().midi().midiStop(); }
    void rejoinHost() noexcept { clock.source().rejoin(); }

    void setRunning (bool on, bool transport);
    void pressStart() { setRunning (! clock.source().isSwitchedOn(), clock.source().mayPlay()); }
    bool isSwitchedOn() const noexcept { return clock.source().isSwitchedOn(); }
    bool isRunning() const noexcept { return clock.source().isRunning(); }
    bool isMidiClockActive() const noexcept { return clock.source().midi().isMidiClockActive(); }

    // Keys played by hand, on the pads or over MIDI: heard at once, and written into the pattern while recording.
    void keyDown (int sequencer, int row, int note, int velocity);
    void keyUp (int sequencer, int row, int note);
    void allNotesOff();

    // The step each line is on, or -1; for the panel.
    int playingStep (int sequencer, int row) const noexcept { return players[(size_t) sequencer].lines[(size_t) row].step; }
    std::uint32_t strikesOf (int sequencer) const noexcept { return players[(size_t) sequencer].strikes; }
    double beatNow() const noexcept { return beat; }

private:
    static constexpr double forever = 1.0e15;
    struct Voice
    {
        int note = -1, channel = 0, velocity = 0;
        double until = 0.0;      // in beats
        bool ties = false;       // rings on until the line's next step
        bool byHand = false;     // until its key is let go
        std::uint32_t strike = 0, since = 0;
        double glide = 0.0;      // beats, for the socket
        int key = -1;            // which that is; a chord has one for all its notes
    };
    struct Line
    {
        std::int64_t count = 0;  // of the step to come, from where the pattern began
        double at = forever, stepBeats = 0.0, lastAt = 0.0;
        int step = -1;
        bool lastPassed = false;
        std::int64_t skip = -1;  // just played by hand and written there: not a second time
        // The repeats still to come of the step that sounds.
        int repeatsLeft = 0, repeatIndex = 0, repeats = 1;
        double repeatAt = forever, repeatEvery = 0.0;
        std::uint64_t notes = 0;
        Sound sound;
        Climb climb;
        Chord chord;
        int bass = -1; // the note under it
        std::int64_t climbed = 0;
        MatrixWalk walk;
        bool fired = false; // the matrix step it is in sounds
        std::int64_t fallen = 0; // how often a DOMINO has moved its notes on
        int round = 0;           // of a SAGA's stages, in steps, as it was when the line was put in its place
        // The rest of a chord that is strummed, one note after another.
        struct { std::uint64_t notes = 0; int index = 0; double at = forever, every = 0.0, until = 0.0, glide = 0.0; int velocity = 0; bool ties = false; } strum;
    };
    // Notes played one after another, or rolled.
    struct ArpPlayer
    {
        std::uint64_t notes = 0;
        int count = 0, row = 0, velocity = 0;
        std::int64_t tick = 0;
        double at = forever, beats = 0.0, until = forever;
        bool ties = false;
    };
    struct Player
    {
        ArpPlayer grid, hand; // of the steps, of the keys
        std::uint64_t keys = 0;  // down, for the second
        std::uint64_t heard = 0; // its last chord, for the sequencers that follow it
        std::array<Line, numRows> lines;
        std::array<Voice, 8> voices;
        Moved moved; // by its lanes, LFOs and the inputs, as of the last thing it played
        double origin = 0.0, next = forever, launchTime = -1.0;
        std::uint32_t strikes = 0;
    };
    struct Socket { float volts = 0.0f, target = 0.0f, rate = 0.0f; };
    struct GateOut { StrikeGate strike; };
    struct HandKey { int note = -1; std::int64_t count = 0; double from = 0.0; int row = 0; };

    // Where a sequencer is in the song that is armed; no pattern: it plays its own.
    struct SongLane
    {
        Pattern* pattern = nullptr;
        int column = -1, coming = -1;
        double from = 0.0, until = forever;
        std::int64_t count = 0;  // of the slots before this one
        int asked = -1;          // a slot chosen by hand, and when it is to come
        double askedFor = 0.0;
        int startColumn = -1;    // the last that was, and when it came: from there the rest is worked out
        double startFrom = 0.0;
        std::int64_t startCount = 0;
        int told = -1;           // the slot whose program change has gone out
    };
    Pattern& now (int sequencer) const noexcept { auto* p = songLanes[(size_t) sequencer].pattern; return p != nullptr ? *p : project.playing.playing ((size_t) sequencer); }
    void placeSong (int sequencer) noexcept;
    void runSong();
    void askSlot (int sequencer, int column);
    void sendProgram (int sequencer, int column);
    int stepIn (const Pattern&, int sequencer, int row, std::int64_t count) const noexcept;
    double beatsOf (const Pattern&, int sequencer, int row) const noexcept;
    float accentAt (int sequencer, std::int64_t count) const noexcept;

    void toStart();
    void place (int sequencer) noexcept;
    void placeAll() noexcept { for (int s = 0; s < numSequencers; ++s) { placeSong (s); place (s); } }
    void takePatterns (bool onlyUrgent);
    double launchMoment (int sequencer) const noexcept;
    double timeOf (const Pattern&, int row, std::int64_t count, double origin, int sequencer) const noexcept;
    void play (int sequencer);
    void beginStep (int sequencer, int row);
    static bool wanders (const Pattern&, const Moved&, int row, std::int64_t count, int voiceLuck, Sound&) noexcept;
    static bool rests (const Pattern&, const Moved&, int row, std::int64_t count, int voiceLuck) noexcept;
    static void colour (const Pattern&, const Moved&, int row, std::int64_t count, int voiceLuck, Sound&) noexcept;
    bool triggers (const Pattern&, const Moved&, int row, std::int64_t count, int voiceLuck, Sound&, bool& lastPassed) const noexcept;
    void setClimb (Line&, const Climb&, std::int64_t round, int step, int voiceLuck, int repeats) const noexcept;
    std::int64_t fallenBefore (int sequencer, std::int64_t count) const noexcept;
    bool fall (int sequencer);
    void playClip (int sequencer, std::int64_t count, double at);
    int voiceOf (Player&, const Pattern&, int row, int note) const noexcept;
    double roundBeats (const Pattern&, int sequencer) const noexcept;
    void strike (int sequencer, int row, double at, double stepBeats);
    void findNext (int sequencer) noexcept;
    void start (int sequencer, int voice, int note, int channel, int velocity, double until, bool ties, double glide);
    void end (Voice&);
    void endTied (int sequencer, int row, std::uint64_t except);
    void endAll();
    void sound (int sequencer, int row, int note, int velocity, double until, bool ties, bool overlaps, bool mayRingOn, double glide);
    bool beginMatrixStep (int sequencer, int row, std::int64_t count);
    static void inventStep (Pattern&, const Moved&, Step&, std::int64_t count, int voiceLuck) noexcept;
    double arpBeats (const Pattern&, bool byHand) const noexcept;
    double arpTime (const Pattern&, int sequencer, std::int64_t tick, double beats) const noexcept;
    void placeArp (int sequencer, bool byHand, double from) noexcept;
    void playArp (int sequencer, bool byHand);
    std::uint64_t handNotes (int sequencer) const noexcept;
    bool arpeggiates (const Pattern&) const noexcept;
    double nudgeOf (int sequencer) const noexcept { return (double) project.nudge[(size_t) sequencer].get() * 0.001 * settings.tempo / 60.0; }
    std::uint64_t leadersChord (int sequencer) const noexcept;
    int voiceFor (Player&, int note, int numVoices) const noexcept;
    void write (int sequencer, int row, int note, int velocity, int gateOfItsOwn = 0);
    void writeEnd (int sequencer, int row, int note);
    void driveSockets();
    // ---- What moves the steps, the sockets and other people's controllers
    ModTime modTime (int sequencer) const noexcept { return { beat - players[(size_t) sequencer].origin, beat - players[(size_t) sequencer].lines[0].lastAt, tempoNow() }; }
    double tempoNow() const noexcept { return clock.tempo (settings.tempo); }
    int sequencerOf (const CvInput& i) const noexcept { return i.sequencer == 0 ? project.selected & 7 : (i.sequencer - 1) & 7; }
    float inputNow (int i) const noexcept;
    Moved movedNow (int sequencer) const noexcept;
    void control();
    void recordLanes();
    void sendControllers();
    void sendTo (int sequencer, int place, int what, int value);
    void letControllersGo();

    Project& project;
    Listener& listener;
    PatchBay bay;
    BeatClock clock;
    Settings settings;
    double sampleRate = 96000.0, beat = 0.0;
    std::array<Player, numSequencers> players;
    std::array<SongLane, numSequencers> songLanes;
    std::array<HandKey, 16> handKeys {};
    HeldNotes sounding;
    std::array<Socket, numCvs> cvSockets;
    std::array<GateOut, numGates> gateSockets;
    int stepKeysDown = 0;
    static constexpr int numSent = 2 * numModLanes + numLfos + 2;
    struct Sent { int what = 0, value = -1; };
    std::array<std::array<Sent, numSent>, numSequencers> sent {}; // last, to each place
    std::array<int, numModLanes> handFor {}; // how much longer a lane is being drawn, in thousandths of a second
    std::array<int, numModLanes> handValue {};
    int controlIn = 0, sendIn = 0;
};
} // namespace omega::oxione
