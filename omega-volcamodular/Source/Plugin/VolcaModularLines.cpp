#include "Plugin/VolcaModularLines.h"

#include "Audio/VolcaModularParams.h"

#include <Sequencer/SequenceWriter.h>

#include <functional>
#include <map>

namespace omega::volcamodular
{
namespace
{
// A line, and the recorded knobs.
class Line
{
public:
    Line (DrumSequencer& s, StepNotes& n, MotionMemory& m) : writer (s, n, m) {}

    Line& length (int count) { writer.length (count); return *this; }
    Line& play (std::string_view text) { writer.line (0, text); return *this; }
    Line& sweep (int knob, int from, int count, int start, int finish) { writer.sweep (knob, numMotionKnobs + knob, from, count, start, finish); return *this; }
    Line& move (int knob, int from, std::initializer_list<int> places) { writer.move (knob, from, places); return *this; }

private:
    SequenceWriter writer;
};

const std::map<std::string_view, std::function<void (Line&)>>& lines()
{
    static const std::map<std::string_view, std::function<void (Line&)>> all
    {
        { "Init", [] (Line& l) { l.length (16).play ("C2 . G2 . C3 . D#3 . C2 . G2 . A#2 . G2 ."); } },
        { "Glass Stairs", [] (Line& l) { l.length (32).play ("C3 . D#3 . G3 . A#3 . C4 . A#3 . G3 . D#3 . C3 . F3 . G#3 . C4 . D#4 . C4 . G#3 . F3 .").sweep (riseTime, 0, 32, 35, 55); } },
        { "Self Winding", [] (Line& l) { l.length (64).play ("C2 - . . C2 . G2 . . . D#2 - . . D2 . C2 - . . C2 . A#2 . . . G2 - . . F2 .").sweep (modulation, 0, 64, 10, 35); } },
        { "Hollow Log", [] (Line& l) { l.length (16).play ("G2 . . G2 . D3 . . G2 . A#2 . . F2 . F3").move (fold, 0, { 10, -1, -1, 30, -1, 45, -1, -1, 10, -1, 20, -1, -1, 30, -1, 60 }); } },
        { "Two Doors", [] (Line& l) { l.length (32).play ("D2 . D3 . A2 . D2 . F2 . F3 . C3 . F2 . G2 . G3 . D3 . A#2 . A2 . A3 . E3 . C#3 .").sweep (cutoffTwo, 0, 32, 50, 85); } },
        { "Lost Property", [] (Line& l) { l.length (32).play ("C3 . C3 G2 . C3 . D#3 . C3 . G3 C3 . F3 ."); } },
        { "Slow Weather", [] (Line& l) { l.length (64).play ("C2 - - - - - - - - - - - - - - . G2 - - - - - - - - - - - - - - . D#2 - - - - - - - - - - - - - - . F2 - - - - - - - - - - - - - - ."); } },
        { "Every Third", [] (Line& l) { l.length (16).play ("A2 A2 E3 A2 G3 A2 E3 D3 A2 A2 E3 A2 C4 A2 B3 G3").sweep (release, 0, 16, 25, 45); } },
        { "Cicadas", [] (Line& l) { l.length (32).play ("E3 . . E3 . . B3 . . E3 . . D4 . B3 . E3 . . E3 . . G3 . . A3 . . B3 . D3 .").sweep (riseTime, 0, 32, 20, 32); } },
        { "Cellar Bass", [] (Line& l) { l.length (32).play ("C2 . . C2 . . D#2 . C2 . G1 . A#1 . . . C2 . . C2 . . F2 . D#2 . C2 . A#1 . G1 .").sweep (fold, 0, 32, 5, 30); } },
        { "Tea Garden", [] (Line& l) { l.length (16).play ("C3 . C#3 . F3 . G3 . G#3 . C4 . C#4 . F4 ."); } },
        { "Pendulum", [] (Line& l) { l.length (32).play ("A2 . C3 . E3 . G3 . A3 . C4 . B3 . E4 . D3 . F3 . A3 . C4 . D4 . F4 . E4 . A4 .").sweep (space, 0, 32, 20, 55); } },
        { "Rusty Gate", [] (Line& l) { l.length (16).play ("D2 . D2 D3 . D2 . F2 D2 . C3 . D2 . G#2 .").move (ratio, 0, { 50, -1, 62, 75, -1, 50, -1, 20, 50, -1, 87, -1, 50, -1, 37, -1 }); } },
        { "Uneven Floor", [] (Line& l) { l.length (32).play ("F2 . F3 . C3 . D#3 F2 . F2 . C3 G#2 . G2 .").sweep (cutoffOne, 0, 32, 55, 80); } },
        { "Lighthouse", [] (Line& l) { l.length (64).play ("E3 - - - . . . . B3 - - - . . . . G3 - - - . . . . F#3 - - - . . D3 .").sweep (modulation, 0, 64, 0, 25); } },
        { "Tin Birds", [] (Line& l) { l.length (32).play ("G3 A3 . D4 . . B3 . G4 . E4 . . D4 . . G3 . C4 . . B3 A3 . D4 . . G4 . E4 . .").sweep (ratio, 0, 32, 60, 95); } },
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
} // namespace omega::volcamodular
