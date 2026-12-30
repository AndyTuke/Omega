#include "Plugin/VolcaNubassLines.h"

#include "Audio/VolcaNubassParams.h"

#include <Sequencer/SequenceWriter.h>

#include <functional>
#include <map>
#include <string>

namespace omega::volcanubass
{
namespace
{
constexpr int endOf (int knob) { return numMotionKnobs + knob - 1; } // the lane for where a knob ends its step

// A line and its marks: ^ for an octave up and ^^ for two, * for a half accent and ! for a full one, ~ for a short slide and = for a long one.
class Line
{
public:
    Line (DrumSequencer& s, StepNotes& n, MotionMemory& m) : steps (s), notes (n), writer (s, n, m) {}

    Line& length (int count) { writer.length (count); return *this; }
    Line& play (std::string_view text)
    {
        writer.line (stepRow, text);
        std::string rows[numRows];
        size_t at = 0;
        for (int step = 0; step < steps.lengthOf (now); ++step)
        {
            at = text.find_first_not_of (' ', at) == std::string_view::npos ? text.find_first_not_of (' ') : text.find_first_not_of (' ', at);
            const auto word = text.substr (at, text.find (' ', at) - at);
            at = std::min (at + word.size(), text.size());
            const auto has = [word] (const char* mark) { return word.find (mark) != std::string_view::npos; };
            const bool there[numRows] = { false, has ("^") && ! has ("^^"), has ("^^"), has ("!"), has ("*"), has ("="), has ("~") };
            for (int r = octaveRow; r < numRows; ++r)
                steps.setHit (now, r, step, there[r]);
            if (auto n = notes.note (now, 0, step); n.isThere())
            {
                n.slide = there[longSlideRow] || there[shortSlideRow];
                notes.setNote (now, 0, step, n);
            }
        }
        return *this;
    }
    Line& sweep (int knob, int from, int count, int start, int finish) { writer.sweep (knob, endOf (knob), from, count, start, finish); return *this; }
    Line& move (int knob, int from, std::initializer_list<int> places) { writer.move (knob, from, places); return *this; }
    Line& next() { writer.next(); ++now; return *this; }

private:
    DrumSequencer& steps;
    StepNotes& notes;
    SequenceWriter writer;
    int now = 0;
};

const std::map<std::string_view, std::function<void (Line&)>>& lines()
{
    static const std::map<std::string_view, std::function<void (Line&)>> all
    {
        { "Init", [] (Line& l) { l.play ("A1! . A1 A1^* . A1 C2~ A1 . A1! A1^ . G1 . E1* G1"); } },
        { "Warm Glass", [] (Line& l) { l.length (64).play ("D1! . . D1 . F1* . . G1 . . G1^ . A1~ C2 . D1! . . D1 . F1* . . A#1 . . A1 . G1~ F1 .").sweep (cutoff, 32, 32, 38, 62); } },
        { "Copper Snake", [] (Line& l)
          {
              l.length (64).play ("A1! A1^~ A1 A1 C2* A1^= G1 A1 A1! . A1^ E1~ G1 A1^^* D2= A1").sweep (cutoff, 0, 32, 20, 58).sweep (cutoff, 32, 32, 58, 24).sweep (peak, 0, 48, 55, 92).sweep (decay, 32, 32, 25, 60);
              l.next().play ("F1! F1^~ F1 F1 A1* F1^= D#1 F1 F1! . F1^ C1~ D#1 F1^^* G#1= F1");
          } },
        { "Night Shift", [] (Line& l) { l.length (32).play ("E1! - . . E1 . G1 . A1 - . B1* . . D2~ B1 E1! - . . E1 . G1 . C2 - . B1* . . A1~ G1"); } },
        { "Burnt Toast", [] (Line& l) { l.length (32).play ("G1! G1 . G1^* . G1 A#1! . G1 G1 . F1^* . D1 F1! ."); } },
        { "Lighthouse", [] (Line& l) { l.length (64).play ("C2 - - - - - - - - - - - - - - - G#1 - - - - - - - - - - - - - - - F1 - - - - - - - - - - - - - - - G1 - - - - - - - A#1 - - - - - - -").sweep (cutoff, 0, 16, 25, 55).sweep (cutoff, 16, 16, 55, 25).sweep (cutoff, 32, 16, 25, 65).sweep (cutoff, 48, 16, 65, 25); } },
        { "Walking Pace", [] (Line& l) { l.length (64).play ("A1! - . . C2 - . . E2* - . . G2 - . F#2~ F2! - . . E2 - . . C2* - . . D2 - . G#1~ A1! - . . E1 - . . G1* - . . A1 - . B1~ C2! - . . D2 - . . D#2* - . . E2 - . G#1~"); } },
        { "Square Meal", [] (Line& l) { l.length (32).play ("C1! . C1^ . C1 . D#1^* . C1 C1^~ G1 . A#1! . G1 .").move (egInt, 0, { 60, -1, 30, -1, 60, -1, 75, -1, 45, -1, 30, -1, 80, -1, 50, -1, 60, -1, 30, -1, 60, -1, 75, -1, 45, -1, 30, -1, 90, -1, 70 }); } },
        { "Bent Fork", [] (Line& l) { l.length (48).play ("D1! . D1^ A1~ . D1 F1* . D1= C2 . D1 G1! . D1^^ . F1~ D1 . E1* . D1 C1 ."); } },
        { "Overtime", [] (Line& l) { l.length (32).play ("F1! F1 F1^ F1 G#1* F1 F1^ F1 F1! F1 F1^ D#1 C1* D#1 F1^ G#1").sweep (saturation, 0, 32, 10, 95); } },
        { "Sleepwalker", [] (Line& l) { l.length (64).play ("G1= A#1= D2= C2= A#1= G1= F1= G1= D#1= G1= A#1= A1= G1= D1= F1= F#1=").sweep (lfoInt, 0, 64, 0, 40); } },
        { "Rust And Dust", [] (Line& l) { l.length (32).play ("E1! . . E1 E1^* . E1 . . E1! . G1 . A1~ A#1 B1 E1! . . E1 E1^* . E1 . . D1! . E1 . D2~ B1 G1"); } },
        { "Long Goodbye", [] (Line& l) { l.length (64).play ("B1 - - - . . F#1 - - - . . A1 - . . G1 - - - . . D1 - - - . . E1 - F#1 -"); } },
        { "Tick Follows Tock", [] (Line& l) { l.length (56).play ("A1! . A1^ . E1 . G1* A1 . A1^ . C2 . B1~").move (decay, 0, { 20, -1, 45, -1, 20, -1, 60, 20, -1, 45, -1, 30, -1, 70 }); } },
        { "Deep Field", [] (Line& l) { l.length (64).play ("C1! - - - - - - . . . . . C1^* . G1^ . A#1! - - - - - - . . . . . F1^* . D1^ .").sweep (level, 0, 64, 30, 90); } },
        { "Hot Cathode", [] (Line& l) { l.length (32).play ("D1! D1^~ D1^^ D1 . F1* D1^ . D1! C2~ D1^ D1 . G1= G#1 A1").sweep (peak, 0, 32, 50, 95); } },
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
} // namespace omega::volcanubass
