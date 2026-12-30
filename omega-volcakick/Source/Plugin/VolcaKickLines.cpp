#include "Plugin/VolcaKickLines.h"

#include "Audio/VolcaKickParams.h"

#include <Sequencer/SequenceWriter.h>

#include <functional>
#include <map>

namespace omega::volcakick
{
namespace
{
constexpr int endOf (int knob) { return numMotionKnobs + knob; } // the lane for where a knob ends its step

// A line, the steps that bend the other way, and the recorded knobs.
class Line
{
public:
    Line (DrumSequencer& s, StepNotes& n, MotionMemory& m) : steps (s), writer (s, n, m) {}

    Line& length (int count) { writer.length (count); return *this; }
    Line& play (std::string_view text) { writer.line (stepRow, text); return *this; }
    Line& reverse (std::initializer_list<int> which) { for (const int s : which) steps.setHit (now, reverseRow, s, true); return *this; }
    Line& sweep (int knob, int from, int count, int start, int finish) { writer.sweep (knob, endOf (knob), from, count, start, finish); return *this; }
    Line& move (int knob, int from, std::initializer_list<int> places) { writer.move (knob, from, places); return *this; }
    Line& next() { writer.next(); ++now; return *this; }

private:
    DrumSequencer& steps;
    SequenceWriter writer;
    int now = 0;
};

const std::map<std::string_view, std::function<void (Line&)>>& lines()
{
    static const std::map<std::string_view, std::function<void (Line&)>> all
    {
        { "Init", [] (Line& l) { l.length (16).play ("A1! . . . A1 . . . A1! . . . A1 . . ."); } },
        { "Front Door", [] (Line& l) { l.length (64).play ("G1! . . . G1 . . . G1! . . . G1 . . G1").sweep (decay, 48, 16, 52, 70); } },
        { "Heavy Curtain", [] (Line& l) { l.length (32).play ("F1! . . . . . . F1 . . F1! . . . C2 . F1! . . . . . G#1 . . . F1! . . C2 . D#2"); } },
        { "Warehouse Lights", [] (Line& l) { l.length (64).play ("F1! . . . F1 . . . F1! . . . F1 . . .").sweep (tone, 0, 48, 45, 70).sweep (drive, 48, 16, 75, 100); } },
        { "Rolling Stock", [] (Line& l) { l.length (64).play ("E1! . E1 E1 E1! . E1 E1 E1! . E1 E1 E1! E1 G1 E1").move (decay, 0, { 50, -1, 22, 28, 50, -1, 22, 28, 50, -1, 22, 28, 50, 22, 30, 28 }).sweep (tone, 32, 32, 40, 65); } },
        { "Rubber Boots", [] (Line& l) { l.length (32).play ("A1! . . A1 . . C2 . A1! . . E2 . D2 . C2 A1! . . A1 . . C2 . G1! . . G1 . A1 . B1").sweep (bendTime, 0, 32, 45, 72); } },
        { "Low Tide", [] (Line& l) { l.length (64).play ("D2 - - - - - . . A1 - - - . . C2~ D2 A#1 - - - - - . . F2 - - - . . E2~ D2").sweep (drive, 0, 64, 20, 55); } },
        { "Tin Drum Major", [] (Line& l) { l.length (32).play ("A1! . A1 . C2 . A1 A1 E2! . D2 . C2 . A1 G1 A1! . A1 . C2 . E2 E2 G2! . E2 . D2 C2 A1 G1"); } },
        { "Broken Lift", [] (Line& l) { l.length (32).play ("F1! . F1 . . F1 . . F2! . . F1 . . F1 F1 F1! . . F1 . . F1 . F2! . F1 . F2 F2 F2 F2").reverse ({ 8, 24, 28, 30 }).move (bendTime, 24, { 80, -1, 40, -1, 60, 50, 40, 30 }); } },
        { "Gas Main", [] (Line& l) { l.length (64).play ("G1! . . . G1 . . . G1! . . . G1 . . . G1! . . . G1 . . . G1! . . . G1 . G1 G1").sweep (bend, 32, 32, 66, 90); } },
        { "Soft Shoe", [] (Line& l) { l.length (32).play ("A1! . . . . . A1 . . . A1! . . . . . A1! . . . . . A1 . . A1 . . A1! . . ."); } },
        { "Night Bus Home", [] (Line& l) { l.length (64).play ("F1! - F1 . G#1~ F1 . F1 . C2! . F1 . D#1~ F1 . F1! - F1 . G#1~ F1 . F1 . C2! . D#2~ C2 G#1 F1 .").sweep (tone, 0, 64, 30, 65); } },
        { "Stairwell", [] (Line& l) { l.length (48).play ("A1! . . E1 . . G1! . . D1 . . F1! . . C2 . . E1! . . B1 . .").sweep (pitch, 24, 24, 50, 66); } },
        { "Upside Down", [] (Line& l) { l.length (32).play ("G1! . . . G1 . . G1 G1! . . . G1 . A#1 . G1! . . . G1 . . G1 G1! . D2 . C2 . A#1 .").reverse ({ 4, 12, 14, 20, 26, 28, 30 }); } },
        { "Heartbeat", [] (Line& l) { l.length (16).play ("E1! . . E1 . . . . E1! . . E1 . . . ."); } },
        { "Steam Hammer", [] (Line& l) { l.length (64).play ("F1! . . . F1! . . . F1! . . . F1! . F1 . F1! . . . F1! . . F1 F1! . . . F1! F1 F1 F1").sweep (colour, 0, 64, 60, 100).sweep (bendTime, 48, 16, 30, 55); } },
    };
    return all;
}
} // namespace

void playLines (std::string_view preset, DrumSequencer& steps, StepNotes& notes, MotionMemory& memory)
{
    if (const auto found = lines().find (preset); found != lines().end())
    {
        Line line (steps, notes, memory);
        found->second (line);
    }
}
} // namespace omega::volcakick
