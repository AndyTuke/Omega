#include "Plugin/VolcaFmLines.h"

#include "Audio/VolcaFmParams.h"

#include <Sequencer/SequenceWriter.h>

#include <functional>
#include <map>

namespace omega::volcafm
{
namespace
{
constexpr int endOf (int knob) { return numMotionKnobs + knob; } // the lane for where a knob ends its step

const std::map<std::string_view, std::function<void (SequenceWriter&)>>& lines()
{
    using W = SequenceWriter;
    static const std::map<std::string_view, std::function<void (W&)>> all
    {
        { "Init", [] (W& w) { w.line (0, "C3+E3+G3 . . C3+E3+G3 . . A2+C3+E3 . . . F2+A2+C3 . G2+B2+D3 . . ."); } },
        { "Corner Table", [] (W& w)
          {
              w.length (64).line (0, "D3+F3+A3+C4 - - - - . F3+A3' . . D3+F3+A3+C4 - . . . E3 . G2+D3+F3+B3 - - - - . F3+B3' . . G2+D3+F3+B3 - . . D3 . . C3+E3+G3+B3 - - - - - - - . G3 . E3 . D3 . . A2+C#3+G3+B3 - - - - . . . A2+C#3+G3 - . . E3 . F3 .");
          } },
        { "Lately Again", [] (W& w)
          {
              w.length (32).line (0, "D2 . . D2 . . D3 . . D2 . C3 . A2 . . D2 . . D2 . . D3 . F2 . . G2 . A2 C3 .").move (modDecay, 0, { 50, -1, -1, 50, -1, -1, 66, -1, -1, 50, -1, 62, -1, 40 });
              w.next().line (0, "A#1 . . A#1 . . A#2 . . A#1 . A2 . F2 . . C2 . . C2 . . C3 . C2 . . E2 . G2 A#2 .");
          } },
        { "Bus Shelter", [] (W& w)
          {
              w.length (48).line (0, "A3 . . . E4 . C4 . . . . . G3 . . . D4 . B3 . . . . . F3 . . . C4 . A3 . . . . . E3 . . . B3 . G3 . . G#3 . .");
          } },
        { "Hoist The Flag", [] (W& w)
          {
              w.length (64).line (0, "C3+E3+G3 - - . C3+E3+G3' . C3+E3+G3 - - . D3+F3+A3 - - . . . E3+G3+B3 - - - - . D3+F3+A3 - - . . . C3+E3+G3 - - . A2+C3+F3 - - . A2+C3+F3' . A2+C3+F3 - - . C3+E3+G3 - - . . . D3+G3+B3 - - - - - - - . . . . . . . .")
               .sweep (modAttack, endOf (modAttack), 44, 8, 50, 75);
          } },
        { "Bamboo Lift", [] (W& w)
          {
              w.length (64).line (0, "A2+C3+E3 - - - - - - - - - - - - - - . F2+A2+C3 - - - - - - - - - - - - - . . C3+E3+G3 - - - - - - - - - - - - - . . G2+B2+D3 - - - - - - - - - - - - - .");
              for (int s = 48; s < 64; ++s)
                  w.move (arpDiv, s, { 40 });
          } },
        { "Warehouse Door", [] (W& w)
          {
              w.length (32).line (0, "F2+G#2+C3+D#3 . . F2+G#2+C3+D#3 . . F2+G#2+C3+D#3 . . . F2+G#2+C3+D#3 . . G#2+B2+D#3+F#3 . . F2+G#2+C3+D#3 . . F2+G#2+C3+D#3 . . F2+G#2+C3+D#3 . . . A#2+C#3+F3+G#3 . . . G#2+B2+D#3+F#3 .");
          } },
        { "Slow Ferry", [] (W& w)
          {
              w.length (64).line (0, "E2+B2+G3 - - - - - - - - - - - - - - - C2+G2+E3 - - - - - - - - - - - - - - - G2+D3+B3 - - - - - - - - - - - - - - - D2+A2+F#3 - - - - - - - D2+A2+G3 - - - - - - -")
               .sweep (modAttack, endOf (modAttack), 0, 32, 60, 35).sweep (modAttack, endOf (modAttack), 32, 32, 35, 60);
          } },
        { "Thumbs Up", [] (W& w)
          {
              w.length (64).line (0, "E2 . . E2 . E3 . D3 . E2 . . G2 . G#2 . A2 . . A2 . A3 . G3 . A2 . E2 . D2 . D#2 E2 . . E2 . E3 . D3 . E2 . . B2 . D3 . A2 . . A2 . A3 . G3 . E3 . D3 . B2 . D2");
          } },
        { "Bleep Street", [] (W& w)
          {
              w.length (32).line (0, "A3 . . A3 . . E4 . . . A3 . . C4 . . A3 . . A3 . . G3 . . . E4 . . D4 . .").move (transpose, 24, { 50, -1, -1, -1, 67, -1, -1, 50 });
          } },
        { "Pier Organ", [] (W& w)
          {
              w.length (64).line (0, "G2 . B2+D3' . G2 . B2+D3' . D2 . B2+D3' . D2 . B2+D3' . C3 . E3+G3' . C3 . E3+G3' . G2 . E3+G3' . G2 . E3+G3' . D2 . A2+C3' . D2 . F#2+C3' . A2 . F#2+C3' . D2 . F#2+C3' . G2 . B2+D3' . B2 . D3+G3' . G3+B3+D4 - - . D2 . D#2 .");
          } },
        { "Six Abreast", [] (W& w)
          {
              w.length (64).line (0, "A1 . A2 A1 . A1 A2 . A1 . G2 A1 . A2 C3 . A1 . A2 A1 . A1 A2 . A1 . E3 D3 . C3 A2 . F1 . F2 F1 . F1 F2 . F1 . E2 F1 . F2 A2 . G1 . G2 G1 . G1 G2 . G1 . D3 C3 . B2 G2 .")
               .sweep (modAttack, endOf (modAttack), 0, 32, 80, 50);
          } },
        { "Ice Cream Van", [] (W& w)
          {
              w.length (64).line (0, "C3+E3+G3 - - - - - - . C3+F3+A3 - - - - - - . C3+E3+G3 - - - - - - . D3+G3+B3 - - - - - - . A2+C3+E3 - - - - - - . D3+F3+A3 - - - - - - . D3+G3+B3 - - - - - - . C3+E3+G3 - - - - - - .");
          } },
        { "Kettle Song", [] (W& w)
          {
              w.length (64).line (0, "E3 - - - G3 - A3 - B3 - - - - - A3 - G3 - - - E3 - D3 - E3 - - - - - . . B3 - - - D4 - B3 - A3 - - - G3 - A3 - E3 - - - - - - - - - . . . . . .")
               .sweep (lfoDepth, endOf (lfoDepth), 8, 6, 50, 60).sweep (lfoDepth, endOf (lfoDepth), 48, 10, 50, 62);
          } },
        { "Changing Trains", [] (W& w)
          {
              w.length (56).line (0, "D3 A3 . F3 . A3 D3 . C4 . A3 F3 . D3 A#2 F3 . D3 . F3 A#2 . A3 . F3 D3 . C3").move (algorithm, 0, { 24, -1, -1, -1, 10, -1, -1, 57, -1, -1, 24, -1, -1, -1, 42, -1, -1, -1, 24, -1, -1, 90, -1, -1, 24 });
          } },
        { "Long Exposure", [] (W& w)
          {
              w.length (64).line (0, "D2+A2+F3+C4 - - - - - - - - - - - - - - - - - - - - - - - - - - - - - . . A#1+F2+D3+A3 - - - - - - - - - - - - - - - C2+G2+E3+B3 - - - - - - - - - - - - . . .")
               .sweep (modDecay, endOf (modDecay), 0, 64, 40, 65);
          } },
        { "Scrap Yard", [] (W& w)
          {
              w.length (32).line (0, "C2 . . C4 . . C2 . G#3 . . C2 . D3 . . C2 . . C4 . C4 . C2 G#3 . C2 . . F3 . D#3")
               .move (algorithm, 0, { 13, -1, -1, 50, -1, -1, 13, -1, 78, -1, -1, 13, -1, 34 });
          } },
    };
    return all;
}
} // namespace

void playLines (std::string_view preset, DrumSequencer& steps, StepNotes& notes, MotionMemory& memory)
{
    if (const auto found = lines().find (preset); found != lines().end())
    {
        SequenceWriter writer (steps, notes, memory);
        found->second (writer);
    }
}
} // namespace omega::volcafm
