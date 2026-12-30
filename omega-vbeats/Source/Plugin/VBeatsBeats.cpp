#include "Plugin/VBeatsBeats.h"

#include "Audio/VBeatsParams.h"

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace omega::vbeats
{
namespace
{
// A beat being written: one sequence after another, each starting as a copy of the one before.
class Beat
{
public:
    Beat (DrumSequencer& s, MotionMemory& m) : sequencer (s), memory (m)
    {
        for (int i = 0; i < numSequences; ++i)
            sequencer.setPattern (i, {});
        memory.clearAll();
    }

    Beat& length (int steps)
    {
        sequencer.setLength (now, steps);
        return *this;
    }
    // Steps, x for a hit; a row shorter than the sequence goes round until it is full.
    Beat& row (int part, std::string_view steps)
    {
        std::string text;
        while ((int) text.size() < sequencer.lengthOf (now))
            text += steps;
        text.resize ((size_t) sequencer.lengthOf (now));
        auto p = sequencer.pattern (now);
        p.hits[(size_t) part] = drumRow (text.c_str());
        sequencer.setPattern (now, p);
        return *this;
    }
    // From one step on, a knob's places in hundredths of its travel; -1 leaves it alone on a step.
    Beat& move (int whose, int knob, int from, std::initializer_list<int> values)
    {
        for (const int v : values)
        {
            if (v >= 0)
                memory.setMove (now, whose, knob, from, motionOf (0.01f * (float) v));
            ++from;
        }
        return *this;
    }
    Beat& next()
    {
        sequencer.setPattern (now + 1, sequencer.pattern (now));
        memory.copy (now, now + 1);
        ++now;
        return *this;
    }

private:
    DrumSequencer& sequencer;
    MotionMemory& memory;
    int now = 0;
};

// Two bars, or four, that are not all the same: the rows below are written in bars.
const std::map<std::string_view, std::function<void (Beat&)>>& beats()
{
    static const std::map<std::string_view, std::function<void (Beat&)>> all
    {
        { "Init", [] (Beat& b) { b.row (kick, "x...x...x...x...").row (snare, "....x.......x...").row (closedHat, "x.x.x.x.x.x.x.x."); } },
        { "Plain Speaking", [] (Beat& b)
          {
              b.length (64).row (kick, "x.....x.x.......x.....x.x..x....").row (snare, "....x.......x...").row (closedHat, "x.x.x.x.x.x.x...").row (openHat, "..............x.")
               .row (clap, "................................................" "............x.xx").row (crash, "x..............................................................." )
               .move (snare, stutterDepth, 60, { 70, 70, 0 }).move (snare, stutterTime, 60, { 25, 12 });
              b.next().row (kick, "x..x..x...x.....").row (hiTom, "..........................x..x..").row (loTom, "..............................x.");
          } },
        { "Rolling Stock", [] (Beat& b)
          {
              b.length (32).row (kick, "x...x...x...x...").row (snare, "....x.......x...").row (closedHat, "x...x...x...x...").row (openHat, "..x...x...x...x.").row (claves, "x..x..x...x..x..")
               .move (closedHat, stutterDepth, 0, { 40, -1, -1, -1, 60, -1, -1, -1, 40, -1, -1, -1, 80, -1, -1, -1, 40, -1, -1, -1, 60, -1, -1, -1, 40, -1, -1, -1, 95 })
               .move (closedHat, stutterTime, 0, { 55, -1, -1, -1, 38, -1, -1, -1, 55, -1, -1, -1, 24, -1, -1, -1, 55, -1, -1, -1, 38, -1, -1, -1, 55, -1, -1, -1, 10 });
              b.next().row (loTom, "...x..x....x....").row (hiTom, "..............x.");
          } },
        { "Tin Roof Rain", [] (Beat& b)
          {
              b.length (64).row (kick, "x.........x.....").row (snare, "........x.......").row (closedHat, "x.xxx.x.x.xx..x.").row (agogo, "...x......x.....").row (claves, "............................x.x.")
               .move (agogo, speed, 3, { 50 }).move (agogo, speed, 10, { 62 }).move (agogo, speed, 19, { 70 }).move (agogo, speed, 26, { 62 })
               .move (agogo, speed, 35, { 50 }).move (agogo, speed, 42, { 41 }).move (agogo, speed, 51, { 35 }).move (agogo, speed, 58, { 45 })
               .move (agogo, stutterDepth, 58, { 75 }).move (agogo, stutterTime, 58, { 60 });
          } },
        { "Slow Crash", [] (Beat& b)
          {
              b.length (64).row (kick, "x..........x....").row (snare, "........x.......").row (closedHat, "x...x...x...x.x.").row (crash, "x...............................................x...............").row (clap, "........................x.......")
               .move (crash, speed, 0, { 20 }).move (crash, speed, 48, { 95, 85, 75, 65, 55, 45, 38, 30, 22, 14, 6, 0 });
              b.next().row (loTom, "..............x...............xx");
          } },
        { "Ladder Of Toms", [] (Beat& b)
          {
              b.length (48).row (kick, "x..x..x..x..").row (snare, "......x.....").row (loTom, "x.x..xx..x..").row (hiTom, ".x..x..x..xx").row (closedHat, "x..x..").row (clap, "..................x.....")
               .move (hiTom, stutterDepth, 34, { 65, -1, 0 }).move (hiTom, stutterTime, 34, { 30 });
          } },
        { "Machine Shop", [] (Beat& b)
          {
              b.length (32).row (kick, "x..xx..x..x.x...").row (snare, "....x..x....x...").row (closedHat, "xxxxxxxxxxxxxxxx").row (clap, "....x...........").row (claves, "..x..x....x..x..")
               .move (claves, speed, 2, { 20 }).move (claves, speed, 5, { 35 }).move (claves, speed, 10, { 12 }).move (claves, speed, 13, { 50 }).move (claves, speed, 18, { 65 }).move (claves, speed, 21, { 30 }).move (claves, speed, 26, { 8 }).move (claves, speed, 29, { 80 })
               .move (snare, stutterDepth, 23, { 80, -1, 0 }).move (snare, stutterTime, 23, { 15 });
              b.next().row (loTom, "x.....x...x...x.");
          } },
        { "Echo Chamber", [] (Beat& b)
          {
              b.length (64).row (kick, "x.......x.......").row (snare, "............x...").row (claves, "..x...................x.........").row (clap, "............................x...").row (closedHat, "....x.......x...")
               .row (agogo, "..........................................x.....................");
          } },
        { "Quick Silver", [] (Beat& b)
          {
              b.length (64).row (kick, "x.x.......x.....x.x.......x..x..").row (snare, "....x..x.x..x..x....x..x.x....x.").row (closedHat, "x.x.x.x.x.x.x.x.").row (openHat, "......x...............x.......x.").row (crash, "x...............................")
               .move (snare, stutterDepth, 46, { 85, -1, -1, 0 }).move (snare, stutterTime, 46, { 8 });
          } },
        { "Long Way Down", [] (Beat& b)
          {
              b.length (32).row (kick, "x.......x..x....").row (snare, "........x.......").row (openHat, "....x.......x...").row (clap, "........x......x").row (loTom, "...........................x..x.")
               .move (clap, speed, 8, { 50 }).move (clap, speed, 15, { 70 }).move (clap, speed, 24, { 40 }).move (clap, speed, 31, { 15 });
          } },
        { "Cowbells At Noon", [] (Beat& b)
          {
              b.length (32).row (kick, "x.....x...x.....").row (snare, "....x.......x..x").row (closedHat, "x.x.x.x.x.x.x.x.").row (agogo, "x..xx.x.x..xx.x.")
               .move (agogo, speed, 0, { 50, -1, -1, 64, 50, -1, 64, -1, 50, -1, -1, 64, 50, -1, 42, -1, 50, -1, -1, 64, 50, -1, 70, -1, 64, -1, -1, 50, 42, -1, 50 });
              b.next().row (hiTom, "..x...x.........").row (loTom, "..........x...x.");
          } },
        { "Glass Elevator", [] (Beat& b)
          {
              b.length (64).row (kick, "x...x...x...x...").row (clap, "....x.......x...").row (openHat, "..x...x...x...x.").row (claves, "x..x..x..x..x.x.")
               .move (claves, speed, 0, { 50 }).move (claves, speed, 16, { 57 }).move (claves, speed, 32, { 64 }).move (claves, speed, 48, { 71 })
               .move (claves, speed, 3, { 57 }).move (claves, speed, 19, { 64 }).move (claves, speed, 35, { 71 }).move (claves, speed, 51, { 78 }).row (crash, "x...............................................................");
          } },
        { "Half Asleep", [] (Beat& b)
          {
              b.length (32).row (kick, "x.........x.....x..x......x.....").row (snare, "........x.......").row (closedHat, "x.x.x.xxx.x.x.x.").row (hiTom, "..............x.").row (crash, "................................")
               .move (closedHat, stutterDepth, 6, { 55, 0 }).move (closedHat, stutterTime, 6, { 30 }).move (closedHat, stutterDepth, 28, { 85, -1, 0 }).move (closedHat, stutterTime, 28, { 20 });
          } },
        { "Seven Up", [] (Beat& b)
          {
              b.length (56).row (kick, "x.....x...x...").row (snare, "....x.......x.").row (closedHat, "x.x.x.x.x.x.x.").row (agogo, "x..x..x.......").row (loTom, "............................................x.x.x.x.x.xx");
          } },
        { "Stutter Step", [] (Beat& b)
          {
              // The one stutter for every part, wound up over four bars.
              b.length (64).row (kick, "x..x....x..x....").row (snare, "....x.......x...").row (closedHat, "x.x.x.x.x.x.x.x.").row (clap, "............x...")
               .move (allParts, stutterDepth, 0, { 0 }).move (allParts, stutterDepth, 28, { 60, -1, -1, -1, 0 }).move (allParts, stutterTime, 28, { 35 })
               .move (allParts, stutterDepth, 48, { 60, 64, 68, 72, 76, 80, 83, 86, 89, 91, 93, 95, 96, 97, 98, 98 }).move (allParts, stutterTime, 48, { 55, 53, 50, 47, 44, 41, 38, 35, 32, 28, 24, 20, 16, 12, 8, 4 });
          } },
        { "Paper Boats", [] (Beat& b)
          {
              b.length (48).row (kick, "x.......x...").row (claves, "..x..x..x..x").row (agogo, "x.....x.....").row (closedHat, "..x...x...x.").row (snare, "............x.....x.....")
               .move (agogo, speed, 0, { 50, -1, -1, -1, -1, -1, 42, -1, -1, -1, -1, -1, 64, -1, -1, -1, -1, -1, 50, -1, -1, -1, -1, -1, 35, -1, -1, -1, -1, -1, 42, -1, -1, -1, -1, -1, 50, -1, -1, -1, -1, -1, 71 });
          } },
        { "Last Orders", [] (Beat& b)
          {
              b.length (64).row (kick, "x...x...x...x...").row (snare, "....x.......x...............x...").row (closedHat, "xx.xxx.xxx.xxx.x").row (openHat, "..x...x...x...x.").row (loTom, "...........x..x.").row (hiTom, "......................x..x......").row (crash, "x...............................................x...............")
               .move (kick, stutterDepth, 60, { 80 }).move (kick, stutterTime, 60, { 45, 38, 28, 18 }).move (kick, stutterDepth, 0, { 0 });
          } },
    };
    return all;
}
} // namespace

void playBeat (std::string_view preset, DrumSequencer& sequencer, MotionMemory& memory)
{
    if (const auto found = beats().find (preset); found != beats().end())
    {
        Beat beat (sequencer, memory);
        found->second (beat);
    }
}
} // namespace omega::vbeats
