#pragma once

#include <Sequencer/Cell.h>
#include <Sequencer/NoteSet.h>
#include <Sequencer/Quantizer.h>
#include <Sequencer/ScaleOnRoot.h>
#include <Sequencer/StepConditions.h>
#include <Sequencer/StepDirection.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega::sq64
{
// Three melody tracks of one line each, and a drum track of sixteen: nineteen lines that all play in the same way.
inline constexpr int numMelody = 3, numDrums = 16, numTracks = 4, drumTrack = 3, numLines = numMelody + numDrums;
inline constexpr int maxSteps = 64, barSteps = 16, numBars = 4, numPatterns = 16, mostNotes = 8;
constexpr int trackOf (int line) { return std::min (line, drumTrack); }

struct Division { const char* name; double beats; };
inline constexpr std::array divisions
{
    Division { "1/64", 1.0 / 16.0 }, Division { "1/32T", 1.0 / 12.0 }, Division { "1/32", 0.125 }, Division { "1/16T", 1.0 / 6.0 }, Division { "1/16", 0.25 },
    Division { "1/8T", 1.0 / 3.0 }, Division { "1/8", 0.5 }, Division { "1/4T", 2.0 / 3.0 }, Division { "1/4", 1.0 }, Division { "1/2", 2.0 }, Division { "1/1", 4.0 },
};
inline constexpr int numDivisions = (int) divisions.size(), sixteenths = 4;
constexpr bool isTriplet (int division) { return division == 1 || division == 3 || division == 5 || division == 7; }
constexpr bool hasTriplet (int division) { return division == 2 || division == 4 || division == 6 || division == 8; }

inline constexpr std::array scales
{
    ScaleInfo { "EQUAL",      0xfff },
    ScaleInfo { "MAJOR",      detail::notes ({ 0, 2, 4, 5, 7, 9, 11 }) },
    ScaleInfo { "MINOR",      detail::notes ({ 0, 2, 3, 5, 7, 8, 10 }) },
    ScaleInfo { "DORIAN",     detail::notes ({ 0, 2, 3, 5, 7, 9, 10 }) },
    ScaleInfo { "PHRYGIAN",   detail::notes ({ 0, 1, 3, 5, 7, 8, 10 }) },
    ScaleInfo { "LYDIAN",     detail::notes ({ 0, 2, 4, 6, 7, 9, 11 }) },
    ScaleInfo { "MIXOLYD",    detail::notes ({ 0, 2, 4, 5, 7, 9, 10 }) },
    ScaleInfo { "LOCRIAN",    detail::notes ({ 0, 1, 3, 5, 6, 8, 10 }) },
    ScaleInfo { "HARM.MIN",   detail::notes ({ 0, 2, 3, 5, 7, 8, 11 }) },
    ScaleInfo { "MELO.MIN",   detail::notes ({ 0, 2, 3, 5, 7, 9, 11 }) },
    ScaleInfo { "WHOLE",      detail::notes ({ 0, 2, 4, 6, 8, 10 }) },
    ScaleInfo { "BLUES",      detail::notes ({ 0, 3, 5, 6, 7, 10 }) },
    ScaleInfo { "JAPAN",      detail::notes ({ 0, 1, 5, 7, 8 }) },
    ScaleInfo { "MIN.PENTA",  detail::notes ({ 0, 3, 5, 7, 10 }) },
    ScaleInfo { "MAJ.PENTA",  detail::notes ({ 0, 2, 4, 7, 9 }) },
};
inline constexpr int numScales = (int) scales.size();

// How long a step sounds: a part of it in percent, or tied on to the next step, or tied with the pitch sliding there.
namespace gates
{
enum : int { longest = 100, tie = 101, longestSlide = 201 }; // a slide of n percent is 101 + n
constexpr bool isTied (int gate) { return gate >= tie; }
constexpr int slideOf (int gate) { return std::max (0, gate - tie); }
}

// A step cut into equal slices, all as loud or getting softer or louder: 0 is whole, then 2 to 16 of each kind.
namespace slices
{
enum Kind : int { flat, down, up };
constexpr int perKind = 15, count = 1 + 3 * perKind;
constexpr int of (Kind k, int number) { return number < 2 ? 0 : 1 + (int) k * perKind + std::min (number, 16) - 2; }
constexpr int number (int s) { return s <= 0 ? 1 : (s - 1) % perKind + 2; }
constexpr Kind kind (int s) { return s <= 0 ? flat : (Kind) ((s - 1) / perKind); }
}

// When a step plays, in the order the knob goes through them: the alternations over two to four cycles, then the chances.
inline constexpr auto playsWhen = []
{
    std::array<std::uint8_t, 15 + 20> all {};
    std::size_t n = 0;
    constexpr int first = when::firstRatio, inverse = when::firstNotRatio; // 1:2 2:2 1:3 2:3 3:3 1:4 2:4 3:4 4:4
    for (int i = 5; i < 9; ++i) all[n++] = (std::uint8_t) (inverse + i);
    for (int i = 5; i < 9; ++i) all[n++] = (std::uint8_t) (first + i);
    for (int i = 2; i < 5; ++i) all[n++] = (std::uint8_t) (inverse + i);
    for (int i = 2; i < 4; ++i) all[n++] = (std::uint8_t) (first + i);
    all[n++] = (std::uint8_t) (first + 1);
    all[n++] = (std::uint8_t) first;
    for (int p = 5; p <= 100; p += 5) all[n++] = (std::uint8_t) p;
    return all;
}();

// The numbers of a step besides its notes, taken out of one word. What is read back is always within range.
struct Sound
{
    static constexpr int modUnits = 254; // the modulation goes from 0 to 127 in halves
    bool isOn = false;
    int gate = 50, offset = 0, plays = when::always, slice = 0;
    int mod = 200, modLuck = 0, modRange = 0; // the last two in percent: how likely it strays, and how far

    std::uint64_t packed() const noexcept
    {
        std::uint64_t w = 0;
        int at = 0;
        const auto put = [&] (int v, int bits) { w |= (std::uint64_t) (unsigned) v << at; at += bits; };
        put (isOn ? 1 : 0, 1); put (gate, 8); put (offset + 50, 7); put (plays, 8); put (slice, 6); put (mod, 8); put (modLuck, 7); put (modRange, 7);
        return w;
    }
    static Sound from (std::uint64_t w) noexcept
    {
        const auto take = [&] (int bits, int low, int high) { const int v = (int) (w & ((1u << bits) - 1u)); w >>= bits; return std::clamp (v, low, high); };
        Sound s;
        s.isOn = take (1, 0, 1) != 0; s.gate = take (8, 0, gates::longestSlide); s.offset = take (7, 0, 99) - 50; s.plays = take (8, 0, when::numConditions - 1);
        s.slice = take (6, 0, slices::count - 1); s.mod = take (8, 0, modUnits); s.modLuck = take (7, 0, 100); s.modRange = take (7, 0, 100);
        return s;
    }
};

struct Step
{
    Cell<std::uint64_t> notes { 0 }, sound { Sound().packed() };

    Sound getSound() const noexcept { return Sound::from (sound); }
    std::uint64_t getNotes() const noexcept { return NoteSet::checked (notes); }
    bool isOn() const noexcept { return (sound.get() & 1) != 0; }
    template <typename F> void change (F&& f) noexcept { sound.change ([&f] (std::uint64_t w) { auto s = Sound::from (w); f (s); return s.packed(); }); }
    bool isPlain() const noexcept { return notes.get() == 0 && sound.get() == Sound().packed(); }
};

enum class Order { plain, bounce, stochastic, random, count };
enum class Voicing { mono, chord, arp, count };
inline constexpr const char* voicingNames[] = { "MONO", "CHORD", "ARP" };
enum class Shape { linear, log, exp, count };
inline constexpr const char* shapeNames[] = { "LINEAR", "LOG", "EXP" };
enum class ModShape { none, linear, exp, count };
inline constexpr const char* modShapeNames[] = { "NONE", "LINEAR", "EXP" };
constexpr int byVelocity = 0; // where the modulation goes over MIDI; from 1, controller 0 and on

// One line's pattern: up to 64 steps and how they are gone through.
struct Pattern
{
    std::array<Step, maxSteps> steps;
    Cell<std::uint8_t> length { barSteps }, division { sixteenths }, order { 0 }, isReversed { 0 }, isFree { 0 }; // free: polyrhythm
    Cell<std::uint8_t> swing { 0 };                    // 25 to 75 percent; 0: as the project's
    Cell<std::uint8_t> fill { 0 }, slide { 0 };        // percent; Shape
    Cell<std::uint8_t> voicing { (std::uint8_t) Voicing::chord }, arpRate { 1 }, scale { 0 }, root { 0 };
    Cell<std::uint8_t> modShape { 0 }, modGoes { byVelocity };
    std::array<Cell<std::uint8_t>, 4> odds { Cell<std::uint8_t> { (std::uint8_t) 1 }, Cell<std::uint8_t> { (std::uint8_t) 1 }, Cell<std::uint8_t> { (std::uint8_t) 2 }, Cell<std::uint8_t> { (std::uint8_t) 1 } }; // of the stochastic order: back, the same, on, skip one
    Cell<std::uint64_t> name { 0 };                    // eight letters

    int numSteps() const noexcept { return std::clamp<int> (length, 1, maxSteps); }
    double stepBeats() const noexcept { return divisions[std::min<std::size_t> (division, numDivisions - 1)].beats; }
    Order getOrder() const noexcept { return (Order) std::min<int> (order, (int) Order::count - 1); }
    ScaleOnRoot scaleOnRoot() const noexcept { return { scales[std::min<std::size_t> (scale, numScales - 1)].noteMask, root }; }
    StepDirection direction() const noexcept
    {
        switch (getOrder())
        {
            case Order::bounce:     return StepDirection::pendulum;
            case Order::stochastic: return StepDirection::drunk;
            case Order::random:     return StepDirection::random;
            default:                return StepDirection::forwards;
        }
    }
    // How many steps until it begins again.
    int round() const noexcept { return roundOf (direction(), numSteps()); }
    double roundBeats() const noexcept { return round() * stepBeats(); }
    // The step it is on after count others.
    int at (std::int64_t count, int line) const noexcept
    {
        const int n = numSteps(), i = stepAt (direction(), count, n, line, { odds[0], odds[1], odds[2], odds[3] });
        return isReversed != 0 ? n - 1 - i : i;
    }
    bool isPlain() const noexcept
    {
        static const Pattern plain;
        return std::all_of (steps.begin(), steps.end(), [] (const Step& s) { return s.isPlain(); }) && length == plain.length && division == plain.division && order == plain.order
            && isReversed == 0 && isFree == 0 && swing == 0 && fill == 0 && slide == 0 && voicing == plain.voicing && arpRate == plain.arpRate && scale == 0 && root == 0
            && modShape == 0 && modGoes == 0 && name == 0;
    }
};

// Up to eight letters in one number, so that they can be changed while anything reads them.
struct Name
{
    static constexpr int size = 8;
    static char letter (std::uint64_t name, int at) noexcept { const char c = (char) (name >> (8 * at) & 0x7f); return c >= ' ' && c < 0x7f ? c : ' '; }
    static std::uint64_t with (std::uint64_t name, int at, char c) noexcept { return (name & ~(0xffull << (8 * at))) | (std::uint64_t) (unsigned char) c << (8 * at); }
    static std::uint64_t of (const char* text) noexcept { std::uint64_t n = 0; for (int i = 0; i < size && text[i] != 0; ++i) n = with (n, i, text[i]); return n; }
};
} // namespace omega::sq64
