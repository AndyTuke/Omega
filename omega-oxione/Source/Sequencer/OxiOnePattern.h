#pragma once

#include "Sequencer/OxiOneClip.h"
#include "Sequencer/OxiOneScales.h"

#include <Sequencer/Cell.h>
#include <Sequencer/NoteSet.h>
#include <Sequencer/StepConditions.h>
#include <Sequencer/StepDirection.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>

namespace omega::oxione
{
inline constexpr int numSequencers = 8, numRows = 8, maxSteps = 128, pageSteps = 16, numSlots = 16;

enum class Mode { mono, poly, chord, multitrack, stochastic, matriceal, domino, saga, player, count };
inline constexpr const char* modeNames[(int) Mode::count] = { "MONO", "POLY", "CHRD", "MULT", "STCH", "MATR", "DOMI", "SAGA", "PLYR" };
inline constexpr bool modeIsMade (Mode m) { return m < Mode::count; }

using Direction = StepDirection;
inline constexpr const char* directionNames[(int) Direction::count] = { "FWD", "REV", "PEND", "RAND", "DRNK", "PONG" };

struct Division { const char* name; double beats; };
inline constexpr std::array divisions
{
    Division { "Bar", 4.0 }, Division { "1/2", 2.0 }, Division { "1/4", 1.0 }, Division { "1/8", 0.5 }, Division { "1/8t", 1.0 / 3.0 },
    Division { "1/16", 0.25 }, Division { "1/16t", 1.0 / 6.0 }, Division { "1/32", 0.125 }, Division { "1/32t", 1.0 / 12.0 }, Division { "1/64", 0.0625 },
};
inline constexpr int numDivisions = (int) divisions.size(), sixteenths = 5;
// Twice as fast, or half as fast, of the same kind; the same one where there is none.
constexpr int divisionTimes (int division, bool faster)
{
    const double wanted = divisions[(size_t) division].beats * (faster ? 0.5 : 2.0);
    for (int i = 0; i < numDivisions; ++i)
        if (divisions[(size_t) i].beats > wanted * 0.999 && divisions[(size_t) i].beats < wanted * 1.001)
            return i;
    return division;
}

// How long a step sounds: 2 to 99 percent of it, or on into the next one. A tie lets the same note ring on and starts another
// afresh; legato lets the two overlap.
namespace gate { enum : int { shortest = 2, longest = 99, tie = 100, legato = 101 }; }

// What a step is, taken out of its three words. What is read back is always within range, whatever a project held.
struct Sound
{
    int velocity = 75, gate = 50, trig = when::always, repeats = 1, duration = 1, repeatChance = when::always;
    int offset = 0, range = 0, glide = 0; // percent of a step late or early; scale notes up or down by luck; percent of a step
    bool muted = false;

    std::uint64_t packed() const noexcept
    {
        std::uint64_t w = 0;
        int at = 0;
        const auto put = [&] (int v, int bits) { w |= (std::uint64_t) (unsigned) v << at; at += bits; };
        put (velocity, 7); put (gate, 7); put (trig, 8); put (repeats, 4); put (duration, 4); put (repeatChance, 8);
        put (offset + 45, 7); put (range, 5); put (glide, 7); put (muted ? 1 : 0, 1);
        return w;
    }
    static Sound from (std::uint64_t w) noexcept
    {
        const auto take = [&] (int bits, int low, int high) { const int v = (int) (w & ((1u << bits) - 1u)); w >>= bits; return std::clamp (v, low, high); };
        Sound s;
        s.velocity = take (7, 1, 127); s.gate = take (7, gate::shortest, gate::legato); s.trig = take (8, 0, when::numConditions - 1);
        s.repeats = take (4, 1, 15); s.duration = take (4, 1, 15); s.repeatChance = take (8, 0, when::numConditions - 1);
        s.offset = take (7, 0, 90) - 45; s.range = take (5, 0, 24); s.glide = take (7, 0, 100); s.muted = take (1, 0, 1) != 0;
        return s;
    }
};

// A pitch that moves each time its step plays, by so many notes of the scale, between two limits.
struct Climb
{
    enum Mode { wrap, clip, pendulum, hold, numModes };
    enum What { steps, repeats, all, numWhats };
    int amount = 0, up = 7, down = 0, mode = wrap, what = steps, chance = when::always;
    bool skips = false; // where chance says no: the last pitch again, instead of the step's own
    int ramp = 0;       // of the repeats' velocity, percent from the first to the last

    std::uint64_t packed() const noexcept
    {
        std::uint64_t w = 0;
        int at = 0;
        const auto put = [&] (int v, int bits) { w |= (std::uint64_t) (unsigned) v << at; at += bits; };
        put (amount + 24, 6); put (up, 5); put (down, 5); put (mode, 2); put (what, 2); put (chance, 8); put (skips ? 1 : 0, 1); put (ramp + 70, 8);
        return w;
    }
    static Climb from (std::uint64_t w) noexcept
    {
        const auto take = [&] (int bits, int low, int high) { const int v = (int) (w & ((1u << bits) - 1u)); w >>= bits; return std::clamp (v, low, high); };
        Climb c;
        c.amount = take (6, 0, 48) - 24; c.up = take (5, 0, 24); c.down = take (5, 0, 24); c.mode = take (2, 0, numModes - 1); c.what = take (2, 0, numWhats - 1);
        c.chance = take (8, 0, when::numConditions - 1); c.skips = take (1, 0, 1) != 0; c.ramp = take (8, 0, 140) - 70;
        return c;
    }
    // How far it has moved after so many times.
    int after (std::int64_t times) const noexcept
    {
        if (amount == 0 || times <= 0)
            return 0;
        const std::int64_t raw = amount * times, span = up + down + 1;
        const auto within = [] (std::int64_t v, std::int64_t of) { const auto r = v % of; return r < 0 ? r + of : r; };
        switch (mode)
        {
            case wrap: return (int) (within (raw + down, span) - down);
            case hold: return (int) std::clamp<std::int64_t> (raw, -down, up);
            case clip:
            {
                // Up to the limit, then again from the other one.
                const int size = std::abs (amount), first = (amount > 0 ? up : down) / size, whole = (up + down) / size + 1;
                if (times <= first)
                    return (int) raw;
                const auto n = (times - first - 1) % whole;
                return amount > 0 ? (int) (-down + n * size) : (int) (up - n * size);
            }
            default:
            {
                if (span <= 1)
                    return 0;
                const std::int64_t period = 2 * (span - 1), at = within (raw + down, period);
                return (int) ((at < span ? at : period - at) - down);
            }
        }
    }
};

// What a chord sequencer's step plays on its note (OxiOneChords.h).
struct Chord
{
    enum Voicing { plain, first, second, open, open1, open2, automatic, numVoicings };
    static constexpr int numTypes = 32, mostSpread = 6;
    int type = 0, voicing = plain, spread = 0, strum = 0; // the last: percent of the step from the first note to the last, down from the top if negative

    std::uint64_t packed() const noexcept { return (std::uint64_t) (type | voicing << 5 | spread << 8 | (strum + 100) << 11); }
    static Chord from (std::uint64_t w) noexcept
    {
        Chord c;
        c.type = (int) (w & 31); c.voicing = std::min ((int) (w >> 5 & 7), numVoicings - 1); c.spread = std::min ((int) (w >> 8 & 7), mostSpread);
        c.strum = std::clamp ((int) (w >> 11 & 255) - 100, -100, 100);
        return c;
    }
};

using Notes = NoteSet;

struct Step
{
    Cell<std::uint64_t> notes { 0 }, sound { Sound().packed() }, climb { Climb().packed() }, chord { Chord().packed() };

    bool isOn() const noexcept { return (notes.get() & 0xff) != 0; }
    Sound getSound() const noexcept { return Sound::from (sound); }
    Climb getClimb() const noexcept { return Climb::from (climb); }
    Chord getChord() const noexcept { return Chord::from (chord); }
    template <typename F> void changeChord (F&& f) noexcept { chord.change ([&f] (std::uint64_t w) { auto c = Chord::from (w); f (c); return c.packed(); }); }
    template <typename F> void changeSound (F&& f) noexcept { sound.change ([&f] (std::uint64_t w) { auto s = Sound::from (w); f (s); return s.packed(); }); }
    template <typename F> void changeClimb (F&& f) noexcept { climb.change ([&f] (std::uint64_t w) { auto c = Climb::from (w); f (c); return c.packed(); }); }
    bool isPlain() const noexcept { return notes.get() == 0 && sound.get() == Sound().packed() && climb.get() == Climb().packed() && chord.get() == Chord().packed(); }
};

// How a line of steps is gone through. A pattern of one line uses the first; a multitrack has eight.
struct Track
{
    Cell<std::uint8_t> init { 0 }, end { pageSteps - 1 }, direction { 0 }, division { sixteenths };
    Cell<std::uint8_t> note { 36 };    // of a multitrack's line: what a new step plays
    Cell<std::uint8_t> channel { 0 };  // MIDI, 0 to 15
    Cell<std::uint8_t> swing { 0 };    // 10 to 90 percent; 0: as the sequencer's
    Cell<std::uint8_t> muted { 0 };

    int first() const noexcept { return std::min<int> (init, maxSteps - 1); }
    int length() const noexcept { return std::clamp (end - first() + 1, 1, maxSteps - first()); }
    double beats() const noexcept { return divisions[std::min<size_t> (division, numDivisions - 1)].beats; }
};

// Changes made while it plays, by luck and as much as set in percent; the pattern stays as it is.
struct Wander
{
    Cell<std::int8_t> velocity { 0 }, octave { 0 }, gate { 0 }, repeats { 0 }, trig { 0 }, note { 0 }, retrigger { 0 }; // the last from -100: rests only
    Cell<std::uint8_t> spared { 0 };                                                                                    // of a multitrack, the lines left alone, bit by bit
    std::array<Cell<std::int8_t>*, 7> all() noexcept { return { &velocity, &octave, &gate, &repeats, &trig, &note, &retrigger }; }
    std::array<const Cell<std::int8_t>*, 7> all() const noexcept { return { &velocity, &octave, &gate, &repeats, &trig, &note, &retrigger }; }
};

// An arpeggiator's settings (OxiOneArps.h).
struct Arp
{
    Cell<std::uint8_t> type { 0 }, gate { 50 }, division { sixteenths }, length { 16 }, pulses { 16 }, repeats { 0 };
    Cell<std::int8_t> octaves { 0 }, accent { 0 }, turned { 0 };
};

// Drums made up while a multitrack plays (OxiOneDrums.h), on its first lines; at a density of 0 there are none.
inline constexpr int numDrumLines = 3;
struct Drums
{
    std::array<Cell<std::uint8_t>, numDrumLines> density {}; // percent
    Cell<std::uint8_t> x { 0 }, y { 0 }, chaos { 0 };        // to 127; percent
};

// A tune made up by luck. Its steps are the pattern's own, so it can be kept, saved and copied: a rest is a muted step.
struct Luck
{
    static constexpr int most = 8;
    std::array<Cell<std::uint8_t>, 12> notes = everyNote();  // how likely each is
    Cell<std::uint8_t> octaves { 1 << 3 };                   // bit by bit, from three down to four up
    Cell<std::uint8_t> density { 5 }, newPitch { 2 }, newRhythm { 1 }; // the last two: how many steps are made anew each time round

private:
    static std::array<Cell<std::uint8_t>, 12> everyNote() { std::array<Cell<std::uint8_t>, 12> all; all.fill ((std::uint8_t) 4); return all; }
};

// A matrix's track: ten lanes of sixteen steps, each going round in its own way (OxiOneMatrix.h). Its triggers go as the
// pattern's line does; their lane holds only which steps they are.
inline constexpr int numMatrixTracks = 4, laneSteps = 16;
struct Lane
{
    enum Kind { trigger, note, interval, pulses, velocity, octave, gate, chance, retrigger, glide, numKinds };
    struct Value { Cell<std::int8_t> value { 0 }; Cell<std::uint8_t> chance { 100 }; };
    std::array<Value, laneSteps> steps;
    Cell<std::uint8_t> init { 0 }, end { laneSteps - 1 }, direction { 0 }, division { 0 }; // the last from 1; 0: as the triggers

    int first() const noexcept { return std::min<int> (init, laneSteps - 1); }
    int length() const noexcept { return std::clamp (end - first() + 1, 1, laneSteps - first()); }
};
struct Matrix
{
    enum PulseType { all, firstOnly, tied, numPulseTypes };
    Matrix()
    {
        constexpr int usual[Lane::numKinds] = { 0, 0, 0, 1, 75, 0, 50, 100, 1, 0 };
        for (size_t k = 0; k < Lane::numKinds; ++k)
            for (auto& s : lanes[k].steps)
                s.value = (std::int8_t) usual[k];
    }
    std::array<Lane, Lane::numKinds> lanes;
    Cell<std::uint8_t> restart { 0 }, pulseType { all }; // every lane from its beginning after so many ticks; 0: never
    Cell<std::int8_t> low { -7 }, high { 7 };            // where the intervals turn over
};

// A line of values beside the notes: a hundredth each, up or down. It moves up to two things of the sequencer's own and up to
// two controllers of what it plays (OxiOneMod.h).
inline constexpr int numModLanes = 8, numLfos = 2, numModSources = numModLanes + numLfos;
struct ModLane
{
    std::array<Cell<std::int8_t>, maxSteps> steps {};
    Cell<std::int8_t> offset { 0 }, random { 0 }, low { 0 }, high { 127 }; // the last two: of the controllers
    std::array<Cell<std::int8_t>, 2> amount { Cell<std::int8_t> { (std::int8_t) 100 }, Cell<std::int8_t> { (std::int8_t) 100 } };
    std::array<Cell<std::uint8_t>, 2> to {}, sends {}; // ModTo; send:: something
    Cell<std::uint8_t> init { 0 }, end { pageSteps - 1 }, division { sixteenths }, smooth { 0 }, muted { 0 };
    Cell<std::uint8_t> linked { 1 }; // goes round with the notes, from their first step to their last
};
struct Lfo
{
    Cell<std::uint8_t> wave { 0 }, retrigger { 0 }, to { 0 }, sends { 0 };
    Cell<std::int8_t> rate { -5 }, amount { 100 }, offset { 0 }; // the rate below nought: a division of the song's, from -10
    Cell<std::uint8_t> phase { 0 };
};

struct Pattern
{
    Cell<std::uint8_t> mode { (std::uint8_t) Mode::mono }, scale { 0 }, root { 48 }, swing { 50 }, voices { 7 };
    Cell<std::uint8_t> bass { 0 }, bassChannel { 0 }; // of chords: a note under each, on its own channel (1 to 16) or, at 0, on theirs
    Cell<std::uint8_t> leader { 0 };                  // from 1, the sequencer whose chords this one's notes are taken from
    Wander wander;
    Arp gridArp, keyArp; // of the steps' chords; of the keys held
    Drums drums;
    Luck tune;
    std::array<ModLane, numModLanes> mods;
    std::array<Lfo, numLfos> lfos;
    std::array<Matrix, numMatrixTracks> matrix;
    std::array<Track, numRows> tracks;
    std::array<std::array<Step, maxSteps>, numRows> steps;
    std::shared_ptr<const Clip> clip; // the MIDI file of a PLYR; only ever put into a pattern that is not playing yet

    Mode getMode() const noexcept { return (Mode) std::min<int> (mode, (int) Mode::count - 1); }
    int rows() const noexcept { return getMode() == Mode::multitrack ? numRows : getMode() == Mode::matriceal ? numMatrixTracks : 1; }
    // The rows of steps there are: a DOMINO's one line falls from its triggers, the first, to its notes, the second.
    int layers() const noexcept { return getMode() == Mode::domino ? 2 : rows(); }
    int mostSteps (int row) const noexcept { return getMode() == Mode::domino ? (row == 0 ? 64 : 32) : getMode() == Mode::saga ? 64 : maxSteps; }
    int mostNotes() const noexcept
    {
        switch (getMode())
        {
            case Mode::poly: case Mode::player: return 7;
            case Mode::domino: case Mode::saga: return 4;
            default: return 1;
        }
    }
    bool canLoop() const noexcept { return getMode() <= Mode::stochastic; }
    bool isRecordable() const noexcept { return getMode() <= Mode::multitrack; }
    ScaleOnRoot scaleOnRoot() const noexcept { return { scales[std::min<size_t> (scale, numScales - 1)].noteMask, root }; }
};
} // namespace omega::oxione
