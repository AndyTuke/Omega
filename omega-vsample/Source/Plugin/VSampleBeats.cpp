#include "Plugin/VSampleBeats.h"

#include <functional>
#include <map>
#include <vector>

namespace omega::vsample
{
namespace
{
// The machine's sounds by number, as in VSampleRecordings.cpp.
enum Sound
{
    punch = 0, deep, boom, tight, hard, house, oldBox, acoustic, roomKick, knock, crush, sub,
    crack = 12, fat, snappy, box, brush, dirty, piccolo, gate, rattle, noiseSnare,
    clap = 22, bigClap, dryClap, rim, sideStick, snap,
    closed = 28, tightHat, boxClosed, crisp, foot, trash, open = 34, boxOpen, halfOpen, sizzle, darkOpen, longHat,
    lowTom = 40, midTom, highTom, synthLow, synthHigh, noiseTom, conga = 46, slap, lowConga, bongo, wood, claves,
    cowbell = 52, shaker, tambourine, triangle, agogo, maracas, crash = 58, ride, rideBell, splash, china, crashBack,
    sawBass = 64, squareBass, subBass, pluckBass, acidBass, organBass, minorStab = 70, majorStab, seventh, rave, organChord, dub, fifth, hoover,
    ePiano = 78, bell, glass, pluck, marimba, kalimba, ah = 84, ooh, yeah, hey, lowVoice, huh, zap = 90, laser, siren, blip, riser, fall, scratch, burst, vinyl, robot
};
enum Way { plain = 0, looped = 1 << loop, backwards = 1 << reverse, tank = 1 << reverb };

// A beat being written: one sequence after another, each starting as a copy of the one before.
class Beat
{
public:
    Beat (VSampleMemory& m, DrumSequencer& s) : memory (m), sequencer (s) { memory.clear(); for (int i = 0; i < numSequences; ++i) sequencer.setPattern (i, {}); }

    using Knobs = std::initializer_list<std::pair<int, float>>;
    // Numbered as on the panel, from 1. A row of steps, x for a hit.
    Beat& part (int number, int sample, const char* row, Knobs knobs = {}, int way = plain)
    {
        const int p = number - 1;
        auto s = PartSound::initial (p);
        s.sample = sample;
        for (const auto& [k, v] : knobs)
            s.knobs[(size_t) k] = v;
        for (int w = 0; w < motion; ++w)
            s.switches[(size_t) w] = (way >> w & 1) != 0;
        memory.setSound (now, p, s);
        return steps (number, row);
    }
    Beat& steps (int number, const char* row)
    {
        auto p = sequencer.pattern (now);
        p.hits[(size_t) (number - 1)] = drumRow (row);
        sequencer.setPattern (now, p);
        return *this;
    }
    // A knob's place on each step from the first, in its own units; `same` leaves it alone there.
    static constexpr float same = 1000.0f;
    Beat& move (int number, int lane, std::initializer_list<float> values)
    {
        int step = 0;
        for (const float v : values)
        {
            memory.setMove (now, number - 1, lane, step, v == same ? std::uint8_t { 0 } : PartSound::stored (partKnobs[knobOfLane (lane)].toShare (v)));
            ++step;
        }
        return *this;
    }
    Beat& length (int count)
    {
        for (int i = 0; i < numSteps; ++i)
            sequencer.setSkipped (now, i, i >= count);
        return *this;
    }
    Beat& next()
    {
        for (int p = 0; p < numParts; ++p)
            memory.setSound (now + 1, p, memory.sound (now, p));
        sequencer.setPattern (now + 1, sequencer.pattern (now));
        ++now;
        return *this;
    }
    Beat& song (std::initializer_list<int> order) // numbered from 1
    {
        auto s = VSampleMemory::noSong();
        size_t i = 0;
        for (const int sequence : order)
            s[i++] = (std::int8_t) (sequence - 1);
        memory.setSong (0, s);
        return *this;
    }

private:
    VSampleMemory& memory;
    DrumSequencer& sequencer;
    int now = 0;
};

const std::map<std::string_view, std::function<void (Beat&)>>& beats()
{
    constexpr float same = Beat::same;
    static const std::map<std::string_view, std::function<void (Beat&)>> all {
        // What a new one starts with: its own sounds as they are, and every sequence but the first empty.
        { "Init", [] (Beat& b) { b.steps (1, "x...x...x...x...").steps (2, "....x.......x...").steps (4, "..x...x...x...x."); } },
        { "Basement Tape", [] (Beat& b)
          {
              b.part (1, roomKick, "x..x..x...x.....", { { hiCut, 0.7f } })
               .part (2, dirty, "....x..x.x..x...", { { hiCut, 0.75f }, { ampDecay, 0.55f } }, tank)
               .part (3, trash, "x.x.x.x.x.x.x.x.", { { level, 0.55f }, { speed, -5.0f }, { pan, 0.2f } }).move (3, level, { 0.6f, same, 0.4f, same, 0.6f, same, 0.4f, same, 0.6f, same, 0.35f, same, 0.6f, same, 0.45f })
               .part (5, darkOpen, "..............x.", { { level, 0.5f }, { ampDecay, 0.5f } })
               .part (6, ePiano, "x.....x.........", { { speed, -12.0f }, { level, 0.7f }, { hiCut, 0.6f } }, tank).move (6, speed, { -12.0f, same, same, same, same, same, -9.0f })
               .part (7, pluckBass, "x..x..x...x..x..", { { level, 0.85f }, { hiCut, 0.55f }, { ampDecay, 0.6f } }).move (7, speed, { 0.0f, same, same, 0.0f, same, same, 3.0f, same, same, same, -2.0f, same, same, 0.0f })
               .part (8, vinyl, "x...............", { { level, 0.35f } }, looped)
               .next().steps (1, "x..x....x.x..x..").steps (2, "....x..x....x..x").part (4, yeah, "..........x.....", { { speed, -7.0f }, { level, 0.6f }, { hiCut, 0.6f } }, tank)
               .song ({ 1, 1, 1, 2 });
          } },
        { "Warehouse Door", [] (Beat& b)
          {
              b.part (1, house, "x...x...x...x...")
               .part (2, bigClap, "....x.......x...", { { level, 0.7f } }, tank)
               .part (3, boxClosed, "xxxxxxxxxxxxxxxx", { { level, 0.6f } }).move (3, level, { 0.6f, 0.35f, 0.5f, 0.35f, 0.6f, 0.35f, 0.5f, 0.35f, 0.6f, 0.35f, 0.5f, 0.35f, 0.6f, 0.35f, 0.5f, 0.45f })
               .part (4, boxOpen, "..x...x...x...x.", { { level, 0.65f }, { ampDecay, 0.62f } })
               .part (5, rave, "x..x..x...x..x..", { { ampDecay, 0.45f }, { level, 0.7f }, { hiCut, 0.75f } }, tank).move (5, speed, { 0.0f, same, same, 0.0f, same, same, -2.0f, same, same, same, 3.0f, same, same, 3.0f })
               .part (6, subBass, "..x...x...x...x.", { { level, 0.8f }, { ampDecay, 0.5f } })
               .part (7, crash, "x...............", { { level, 0.4f } }, tank)
               .next().steps (7, "").part (8, siren, "x...............", { { level, 0.4f }, { speed, -7.0f } }, tank).steps (2, "....x.......x.xx")
               .song ({ 1, 1, 2, 2 });
          } },
        { "Tape Dust", [] (Beat& b)
          {
              b.part (1, acoustic, "x.........x.....", { { speed, -4.0f }, { hiCut, 0.72f } })
               .part (2, fat, "....x.......x...", { { speed, -5.0f }, { hiCut, 0.68f } })
               .part (3, closed, "x.xxx.x.x.xxx.x.", { { level, 0.45f }, { speed, -9.0f }, { pan, -0.25f } })
               .part (4, sideStick, ".......x.......x", { { level, 0.5f }, { speed, -3.0f }, { pan, 0.35f } }, tank)
               .part (6, seventh, "x.......x.......", { { speed, -12.0f }, { hiCut, 0.5f }, { level, 0.75f } }, tank).move (6, speed, { -12.0f, same, same, same, same, same, same, same, -14.0f })
               .part (7, organBass, "x......x..x.....", { { hiCut, 0.45f }, { level, 0.8f } }).move (7, speed, { -5.0f, same, same, same, same, same, same, -5.0f, same, same, -7.0f })
               .part (8, vinyl, "x...............", { { level, 0.5f }, { speed, -3.0f } }, looped)
               .next().move (6, speed, { -9.0f, same, same, same, same, same, same, same, -10.0f }).move (7, speed, { -2.0f, same, same, same, same, same, same, -2.0f, same, same, -3.0f })
               .song ({ 1, 2 });
          } },
        { "Steel Yard", [] (Beat& b)
          {
              b.part (1, hard, "x...x...x...x.x.")
               .part (2, gate, "....x.......x...", { { level, 0.7f }, { speed, -3.0f } })
               .part (3, tightHat, "..x...x...x...x.", { { level, 0.7f } })
               .part (4, china, "x.......x.......", { { level, 0.35f }, { speed, -12.0f }, { ampDecay, 0.5f } }, tank)
               .part (5, agogo, "x..x..x..x..x.x.", { { level, 0.5f }, { speed, -17.0f }, { pan, 0.5f } }, tank).move (5, speed, { -17.0f, same, same, -5.0f, same, same, -17.0f, same, same, -10.0f, same, same, -17.0f, same, 2.0f })
               .part (6, robot, "x...............", { { level, 0.4f }, { speed, -12.0f } }, tank)
               .part (7, noiseTom, "......x...x.....", { { speed, -7.0f }, { level, 0.7f }, { pan, -0.4f } }, tank)
               .next().steps (7, "..x...x...x.x.xx").move (7, speed, { same, same, -2.0f, same, same, same, -7.0f, same, same, same, -4.0f, same, -7.0f, same, -9.0f, -12.0f })
               .song ({ 1, 1, 1, 2 });
          } },
        { "Paper Lanterns", [] (Beat& b)
          {
              b.part (1, deep, "x.....x...x.....", { { level, 0.9f } })
               .part (2, snap, "....x.......x...", { { level, 0.7f } }, tank)
               .part (3, shaker, "x.x.x.x.x.x.x.x.", { { level, 0.4f }, { pan, 0.4f } })
               .part (5, kalimba, "x..x.x..x..x.x..", { { level, 0.75f } }, tank).move (5, speed, { 0.0f, same, same, 7.0f, same, 10.0f, same, same, 12.0f, same, same, 7.0f, same, 3.0f })
               .part (6, marimba, "..x...x...x...x.", { { level, 0.6f }, { pan, -0.4f } }, tank).move (6, speed, { same, same, 3.0f, same, same, same, 0.0f, same, same, same, 7.0f, same, same, same, 5.0f })
               .part (7, subBass, "x.....x...x.....", { { level, 0.7f } }).move (7, speed, { 0.0f, same, same, same, same, same, 0.0f, same, same, same, -4.0f })
               .next().move (5, speed, { 3.0f, same, same, 7.0f, same, 12.0f, same, same, 15.0f, same, same, 10.0f, same, 7.0f }).move (7, speed, { -4.0f, same, same, same, same, same, -4.0f, same, same, same, -2.0f })
               .song ({ 1, 1, 2, 1 });
          } },
        { "Half Speed", [] (Beat& b)
          {
              b.part (1, crush, "x..........x....", { { level, 0.9f }, { speed, -5.0f } })
               .part (2, crack, "........x.......", { { speed, -12.0f } }, tank)
               .part (3, open, "x.x.x.x.x.x.x.x.", { { speed, -24.0f }, { level, 0.6f }, { ampDecay, 0.3f } }).move (3, ampDecay, { 0.3f, same, 0.2f, same, 0.3f, same, 0.45f, same, 0.3f, same, 0.2f, same, 0.5f, same, 0.2f })
               .part (4, bell, "...x......x.....", { { speed, -24.0f }, { level, 0.5f }, { pan, 0.4f } }, tank)
               .part (6, lowVoice, "x.......x.......", { { speed, -14.0f }, { level, 0.7f } }, tank)
               .part (7, sub, "x..x.......x..x.", { { level, 0.75f } }).move (7, speed, { 0.0f, same, same, 0.0f, same, same, same, same, same, same, same, 3.0f, same, same, 5.0f })
               .next().steps (2, "........x.....x.").move (6, speed, { -11.0f, same, same, same, same, same, same, same, -16.0f })
               .song ({ 1, 2 });
          } },
        { "Quick Feet", [] (Beat& b)
          {
              b.part (1, tight, "x.x.......xx....")
               .part (2, snappy, "....x..x.x..x..x").move (2, level, { same, same, same, same, 1.0f, same, same, 0.45f, same, 0.4f, same, same, 1.0f, same, same, 0.5f })
               .part (3, ride, "x.x.x.x.x.x.x.x.", { { level, 0.45f }, { ampDecay, 0.45f }, { speed, 3.0f } })
               .part (4, halfOpen, "......x.......x.", { { level, 0.5f } })
               .part (6, fifth, "x...............", { { level, 0.45f }, { hiCut, 0.75f }, { ampAttack, 0.5f } }, tank)
               .part (7, sawBass, "x.....x...x...x.", { { hiCut, 0.4f }, { level, 0.85f } }).move (7, speed, { -12.0f, same, same, same, same, same, -12.0f, same, same, same, -9.0f, same, same, same, -14.0f })
               .next().steps (1, "x.x......x.x..x.").steps (2, "....x..x..x.x.xx").move (2, speed, { same, same, same, same, 0.0f, same, same, 0.0f, same, same, 2.0f, same, 0.0f, same, 3.0f, 5.0f })
               .song ({ 1, 1, 1, 2 });
          } },
        { "Night Bus", [] (Beat& b)
          {
              b.part (1, tight, "x.....x...x.....", { { level, 0.95f } })
               .part (2, box, "....x.......x...", { { level, 0.7f } }, tank)
               .part (3, crisp, "..x..x.x..x..xx.", { { level, 0.5f }, { pan, -0.2f } })
               .part (4, wood, "...x..x....x....", { { level, 0.5f }, { speed, -7.0f }, { pan, 0.4f } }, tank)
               .part (5, dub, "...x......x.....", { { level, 0.75f } }, tank).move (5, speed, { same, same, same, 0.0f, same, same, same, same, same, same, -2.0f })
               .part (6, ooh, "x...............", { { level, 0.5f }, { speed, 4.0f }, { hiCut, 0.7f } }, tank | backwards)
               .part (7, subBass, "x..x..x...x...x.", { { level, 0.85f }, { ampDecay, 0.62f } }).move (7, speed, { -5.0f, same, same, -5.0f, same, same, -5.0f, same, same, same, -7.0f, same, same, same, -2.0f })
               .next().move (5, speed, { same, same, same, 3.0f, same, same, same, same, same, same, 5.0f }).move (6, speed, { -3.0f })
               .song ({ 1, 1, 2, 2 });
          } },
        { "Box Of Toys", [] (Beat& b)
          {
              b.part (1, oldBox, "x..x..x.x..x..x.")
               .part (2, claves, "x..x..x...x.x...", { { level, 0.45f }, { pan, 0.4f } }, tank)
               .part (3, maracas, "x.xxx.xxx.xxx.xx", { { level, 0.5f }, { pan, -0.4f } })
               .part (4, conga, "..x..x....x..xx.", { { level, 0.6f } }).move (4, speed, { same, same, 0.0f, same, same, -5.0f, same, same, same, same, 0.0f, same, same, -5.0f, 3.0f })
               .part (5, cowbell, "x...x...x...x...", { { level, 0.3f }, { speed, 5.0f } })
               .part (6, organChord, "..x...x...x...x.", { { ampDecay, 0.4f }, { level, 0.5f } }, tank).move (6, speed, { same, same, 0.0f, same, same, same, 0.0f, same, same, same, 5.0f, same, same, same, 3.0f })
               .part (7, organBass, "x.....x.x.....x.", { { level, 0.8f }, { ampDecay, 0.6f } }).move (7, speed, { 0.0f, same, same, same, same, same, -5.0f, same, 5.0f, same, same, same, same, same, 0.0f })
               .next().steps (4, "xx.x..x.xx.x.xxx").part (8, triangle, "....x.......x...", { { level, 0.35f } }, tank)
               .song ({ 1, 1, 1, 2 });
          } },
        { "Iron Lung", [] (Beat& b)
          {
              b.part (1, boom, "x.....x..x......")
               .part (2, rattle, "....x.......x...", { { speed, -4.0f } }, tank)
               .part (3, burst, "x...x...x...x...", { { level, 0.4f }, { ampDecay, 0.4f }, { hiCut, 0.8f } }, tank | backwards)
               .part (4, foot, "..x...x...x...x.", { { level, 0.6f } })
               .part (6, hoover, "x...............", { { level, 0.5f }, { speed, -12.0f }, { hiCut, 0.45f }, { ampAttack, 0.6f } }, tank | looped).move (6, hiCut, { 0.2f, 0.25f, 0.3f, 0.35f, 0.4f, 0.45f, 0.5f, 0.55f, 0.6f, 0.55f, 0.5f, 0.45f, 0.4f, 0.35f, 0.3f, 0.25f })
               .part (7, lowTom, "............x.xx", { { speed, -6.0f }, { level, 0.7f } }, tank).move (7, pan, { same, same, same, same, same, same, same, same, same, same, same, same, -0.7f, same, 0.0f, 0.7f })
               .part (8, riser, "x...............", { { level, 0.3f }, { speed, -5.0f } }, tank)
               .next().move (6, speed, { -15.0f }).steps (1, "x.....x..x....x.")
               .song ({ 1, 1, 2, 2 });
          } },
        { "Seven Steps", [] (Beat& b)
          {
              b.part (1, knock, "x..x..x..x..x...")
               .part (2, rim, "..x..x.x...x.x..", { { level, 0.6f }, { pan, 0.2f } }, tank)
               .part (3, closed, "x.x.x.xx.x.x.x..", { { level, 0.55f } })
               .part (5, pluck, "x.xx.x.x.xx.x...", { { level, 0.65f } }, tank).move (5, speed, { 0.0f, same, 7.0f, 3.0f, same, 10.0f, same, 0.0f, same, 12.0f, 7.0f, same, 5.0f })
               .part (6, glass, "x......x........", { { level, 0.35f }, { pan, -0.5f } }, tank).move (6, speed, { 0.0f, same, same, same, same, same, same, -5.0f })
               .part (7, squareBass, "x......x........", { { level, 0.7f }, { hiCut, 0.5f } }).move (7, speed, { 0.0f, same, same, same, same, same, same, 3.0f })
               .length (14)
               .next().move (5, speed, { 3.0f, same, 10.0f, 7.0f, same, 12.0f, same, -2.0f, same, 10.0f, 5.0f, same, 3.0f }).move (7, speed, { -4.0f, same, same, same, same, same, same, -2.0f })
               .song ({ 1, 1, 2, 2 });
          } },
        { "Chopped Choir", [] (Beat& b)
          {
              b.part (1, punch, "x..x...x..x.....")
               .part (2, clap, "....x.......x...", { { level, 0.8f } }, tank)
               .part (3, closed, "x.x.x.x.x.x.x.x.", { { level, 0.5f } })
               .part (5, ah, "x.xx..x.x..x.xx.", { { length, 0.3f }, { level, 0.7f } }, tank)
                   .move (5, speed, { 0.0f, same, 3.0f, 7.0f, same, same, 5.0f, same, 0.0f, same, same, -2.0f, same, 3.0f, 10.0f })
                   .move (5, start, { 0.0f, same, 0.3f, 0.1f, same, same, 0.5f, same, 0.2f, same, same, 0.4f, same, 0.1f, 0.6f })
               .part (6, hey, "......x.......x.", { { level, 0.55f }, { pan, 0.4f } }, tank)
               .part (7, sawBass, "x..x...x..x...x.", { { hiCut, 0.45f }, { level, 0.8f } }).move (7, speed, { -12.0f, same, same, -12.0f, same, same, same, -9.0f, same, same, -5.0f, same, same, same, -7.0f })
               .next().part (6, huh, "..x...x...x..xx.", { { level, 0.6f }, { pan, 0.4f } }, tank)
               .song ({ 1, 1, 1, 2 });
          } },
        { "Water Clock", [] (Beat& b)
          {
              b.part (1, sub, "x.......x.......", { { level, 0.85f } })
               .part (2, brush, "....x.......x..x", { { level, 0.5f } }, tank)
               .part (3, wood, "x.x..x.x..x.x..x", { { level, 0.45f }, { pan, 0.6f } }, tank).move (3, speed, { 0.0f, same, 5.0f, same, same, 12.0f, same, 3.0f, same, same, 7.0f, same, 0.0f, same, same, 10.0f })
               .part (4, blip, ".x..x..x.x..x..x", { { level, 0.3f }, { speed, -12.0f }, { pan, -0.6f }, { ampDecay, 0.3f } }, tank)
                   .move (4, speed, { same, -12.0f, same, same, -5.0f, same, same, 0.0f, same, -9.0f, same, same, 3.0f, same, same, -7.0f })
               .part (6, bell, "x.......x.......", { { level, 0.4f } }, tank).move (6, speed, { -12.0f, same, same, same, same, same, same, same, -5.0f })
               .part (7, subBass, "x.......x.......", { { level, 0.6f } }).move (7, speed, { 0.0f, same, same, same, same, same, same, same, -5.0f })
               .next().move (6, speed, { -9.0f, same, same, same, same, same, same, same, -2.0f }).move (7, speed, { 3.0f, same, same, same, same, same, same, same, -2.0f })
               .song ({ 1, 1, 2, 1 });
          } },
        { "Shaken Loose", [] (Beat& b)
          {
              b.part (1, acoustic, "x..x....x.x.....")
               .part (2, piccolo, "....x.......x..x", { { level, 0.85f } })
               .part (3, tambourine, "x.x.x.x.x.x.x.x.", { { level, 0.45f }, { pan, 0.3f } }).move (3, level, { 0.3f, same, 0.55f, same, 0.3f, same, 0.55f, same, 0.3f, same, 0.55f, same, 0.3f, same, 0.6f })
               .part (4, bongo, "...x..xx...x..x.", { { level, 0.6f }, { pan, -0.4f } }).move (4, speed, { same, same, same, 0.0f, same, same, 5.0f, 5.0f, same, same, same, 0.0f, same, same, -4.0f })
               .part (5, minorStab, "..x....x..x.....", { { level, 0.6f }, { ampDecay, 0.42f } }, tank)
               .part (7, pluckBass, "x..x..x.x.xx..x.", { { level, 0.85f } }).move (7, speed, { 0.0f, same, same, 0.0f, same, same, 3.0f, same, 5.0f, same, 0.0f, -2.0f, same, same, -5.0f })
               .part (8, scratch, "..............xx", { { level, 0.5f } }).move (8, speed, { same, same, same, same, same, same, same, same, same, same, same, same, same, same, 0.0f, 5.0f })
               .next().steps (1, "x..x..x.x.x...x.").steps (8, "........x.x...xx")
               .song ({ 1, 1, 1, 2 });
          } },
        { "Acid Rain", [] (Beat& b)
          {
              b.part (1, punch, "x...x...x...x...")
               .part (2, clap, "....x.......x...", { { level, 0.6f } }, tank)
               .part (3, crisp, "x.xxx.xxx.xxx.xx", { { level, 0.4f } })
               .part (4, open, "..x...x...x...x.", { { level, 0.55f }, { ampDecay, 0.55f } })
               .part (7, acidBass, "x.xx.xx.x.xx.xxx", { { level, 0.8f } })
                   .move (7, speed, { -12.0f, same, -12.0f, 0.0f, same, -12.0f, -9.0f, same, -12.0f, same, 0.0f, 3.0f, same, -12.0f, -2.0f, -5.0f })
                   .move (7, hiCut, { 0.3f, same, 0.35f, 0.45f, same, 0.5f, 0.6f, same, 0.7f, same, 0.75f, 0.8f, same, 0.6f, 0.5f, 0.4f })
                   .move (7, speedEnd, { -12.0f, same, -12.0f, 0.0f, same, -9.0f, -9.0f, same, -12.0f, same, 3.0f, 3.0f, same, -12.0f, -5.0f, -5.0f })
               .part (8, zap, ".......x........", { { level, 0.4f }, { pan, 0.5f } }, tank)
               .next().move (7, hiCut, { 0.8f, same, 0.75f, 0.7f, same, 0.6f, 0.5f, same, 0.45f, same, 0.4f, 0.5f, same, 0.6f, 0.7f, 0.85f })
               .song ({ 1, 2 });
          } },
        { "Broken Radio", [] (Beat& b)
          {
              b.part (1, crush, "x.....x....x....", { { level, 0.85f } })
               .part (2, noiseSnare, "....x.......x.x.", { { level, 0.7f } }, tank)
               .part (3, laser, "...x......x.....", { { level, 0.35f }, { speed, 12.0f }, { pan, -0.6f } }, tank).move (3, pan, { same, same, same, -0.7f, same, same, same, same, same, same, 0.7f })
               .part (4, robot, "x..x..x..x..x..x", { { level, 0.4f }, { length, 0.15f } }).move (4, speed, { 0.0f, same, same, 7.0f, same, same, -5.0f, same, same, 12.0f, same, same, 3.0f, same, same, -12.0f })
               .part (5, trash, "x.xx.xx.x.xx.xx.", { { level, 0.5f }, { speed, 7.0f } })
               .part (6, yeah, "........x.......", { { level, 0.6f }, { speed, -12.0f } }, tank | backwards)
               .part (7, squareBass, "x.....x....x..x.", { { level, 0.7f }, { hiCut, 0.55f }, { pitchAmount, 0.25f }, { pitchDecay, 0.3f } })
               .part (8, vinyl, "x...............", { { level, 0.4f } }, looped)
               .next().steps (4, "xxx.xxx.xxx.xxxx").steps (6, "x...............")
               .song ({ 1, 1, 1, 2 });
          } },
    };
    return all;
}
} // namespace

void playBeat (std::string_view preset, VSampleMemory& memory, DrumSequencer& sequencer)
{
    if (const auto found = beats().find (preset); found != beats().end())
    {
        Beat beat (memory, sequencer);
        found->second (beat);
    }
}
} // namespace omega::vsample
