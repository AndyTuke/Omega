#include "Plugin/VolcaBassLines.h"

#include "Audio/VolcaBassParams.h"

#include <Sequencer/SequenceWriter.h>

#include <functional>
#include <map>
#include <string>

namespace omega::volcabass
{
namespace
{
constexpr int peakEnd = numMotionKnobs, cutoffEnd = peakEnd + 1, lfoIntEnd = peakEnd + 3; // the lanes for where a knob ends its step

const std::map<std::string_view, std::function<void (SequenceWriter&)>>& lines()
{
    using W = SequenceWriter;
    static const std::map<std::string_view, std::function<void (W&)>> all
    {
        { "Init", [] (W& w) { w.line (0, "A1 . A1 A2 . A1 . C2 A1 . A1 A2 . G1 . E1"); } },
        { "Low Tide", [] (W& w)
          {
              w.length (64).line (0, "A1 - . . A1 . . C2 - . . . E2 . D2 . F1 - . . F1 . . A1 - . . . C2 . B1 . D1 - . . D1 . . F1 - . . . A1 . G1 . E1 - . . E1 . . G1 - . . . B1 . G#1 .")
               .sweep (cutoff, cutoffEnd, 32, 32, 42, 66);
          } },
        { "Acid Reflex", [] (W& w)
          {
              w.length (64).line (0, "A1 A1~ A2 . A1 C2~ A1 . A1 A2 G1~ A1 . E2~ D2 C2")
               .sweep (cutoff, cutoffEnd, 0, 32, 28, 62).sweep (cutoff, cutoffEnd, 32, 32, 62, 30).sweep (peak, peakEnd, 0, 64, 55, 86);
              w.next().line (0, "D1 D1~ D2 . F1 . D1~ C2 D1 A1~ A#1 A1 . F1~ E1 D1");
          } },
        { "Three Deep", [] (W& w)
          {
              w.length (64).line (0, "A1 . . A1 . . A1 . A1 . . A1 . . G1 .").line (1, "A2 - - - - - - - - - - - - - - - G2 - - - - - - - F2 - - - E2 - - -")
               .line (2, ". . E3 . . A3 . . . G3 . . E3 . . . . . D3 . . G3 . . . F3 . . C3 . . .");
          } },
        { "Wobble Board", [] (W& w)
          {
              w.length (32).line (0, "E1 - - - - - . . E1 - - - G1 - . . E1 - - - - - . . A#1 - - - A1 - . .")
               .move (lfoRate, 0, { 58, -1, -1, -1, 58, -1, -1, -1, 72, -1, -1, -1, 72, -1, -1, -1, 47, -1, -1, -1, 47, -1, -1, -1, 65, -1, -1, -1, 80 });
              w.next().line (0, "E1 - - - . . E2 . D1 - - - . . D2 . C1 - - - - - - - B1 - - - . . D#1 .");
          } },
        { "Fifth Column", [] (W& w)
          {
              w.length (64).line (0, "A1 . A1 . . A1 . . C2 . C2 . . C2 . D2 F1 . F1 . . F1 . . G1 . G1 . . G1 . E1")
               .sweep (egInt, -1, 0, 32, 20, 55);
          } },
        { "Rubber Room", [] (W& w) { w.length (32).line (0, "C1' . C2' . . C1' . D#1' . G1' . C1' C2' . A#1' . G#1' . G#2' . . G#1' . C2' . A#1' . F1' A#1' . D2' .")
                                          .move (decay, 0, { 20, -1, 40, -1, -1, 20, -1, 30, -1, 45, -1, 20, 55, -1, 35, -1, 20, -1, 50, -1, -1, 25, -1, 35, -1, 45, -1, 30, 55, -1, 60 }); } },
        { "Night Bus", [] (W& w)
          {
              w.length (64).line (0, "D1 - - . . . D1 . . . F1 . - . A1 . C1 - - . . . C1 . . . E1 . - . G1 . A#1 - - . . . A#1 . . . D2 . - . F2 . A1 - - . . . A1 . . . C#2 . E2 . A1~ G1");
          } },
        { "Square Dance", [] (W& w) { w.length (32).line (0, "G1 . G2 . D2 . G2 . G1 . G2 . F2 . D2 . D#1 . D#2 . A#1 . D#2 . F1 . F2 . C2 . A1 .").line (2, "G3 . . A#3 . . D4 . . C4 . . A#3 . A3 . G3 . . . D#3 . . . F3 . G3 . A3 . . ."); } },
        { "Tidal Drone", [] (W& w)
          {
              w.length (64).line (0, "D1 - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - C1 - - - - - - - - - - - - - - - A#1 - - - - - - - A1 - - - - - - -")
               .sweep (cutoff, cutoffEnd, 0, 32, 30, 72).sweep (cutoff, cutoffEnd, 32, 32, 72, 30).sweep (peak, peakEnd, 0, 32, 20, 80).sweep (peak, peakEnd, 32, 32, 80, 20);
          } },
        { "Hoover Dam", [] (W& w) { w.length (32).line (0, "A1 - - . A1 . C2 - - . A1 . G1 . A1 . A1 - - . A1 . D#2 - - . D2 . C2 . G1 ."); } },
        { "Pocket Funk", [] (W& w)
          {
              w.length (32).line (0, "E1 . . E2' . D2~ E2 . . G1 . A1' . A#1~ B1 . E1 . . E2' . D2~ E2 . B1 . A1 . G1' . D1~ E1");
              w.next().line (0, "A1 . . A2' . G2~ A2 . . C2 . D2' . D#2~ E2 . B1 . . B2' . A2~ B2 . F#1 . A1 . B1' . D1~ D#1");
          } },
        { "Self Portrait", [] (W& w)
          {
              w.length (64).line (0, "A1 . . . E1 . . . A1 . . . C2 . B1 .")
               .move (cutoff, 0, { 40, 47, 52, 47, 55, 52, 47, 40, 44, 47, 52, 59, 55, 52, 47, 44 }).move (cutoff, 32, { 59, 55, 52, 47, 44, 47, 52, 55, 62, 59, 55, 52, 55, 52, 47, 40 });
          } },
        { "Seven League", [] (W& w) { w.length (56).line (0, "A1 . A2 . E1 . G1 A1 . A2 . C2 . B1").line (1, "A1 . . . . . . C2 . . . . . .").line (2, ". . E3 . . A3 . . . D3 . . G3 ."); } },
        { "Steam Hammer", [] (W& w)
          {
              w.length (32).line (0, "F1 F1 . F1 . F1 F1 . F1 . F1 F1 G#1 . A#1 .")
               .move (octave, 0, { 30, -1, -1, -1, -1, 45, 30, -1, -1, -1, -1, 45, 30, -1, -1, -1, 30, -1, -1, 60, -1, 45, 30, -1, -1, -1, -1, 60, 45, -1, 30 });
          } },
        { "Organ Loft", [] (W& w) { w.length (64).line (0, "A2 - - - - - . . A2 - - . C3 - - . F2 - - - - - . . F2 - - . A2 - - . C3 - - - - - . . C3 - - . E3 - - . G2 - - - - - . . B2 - - . D3 - - ."); } },
        { "Slow Worm", [] (W& w)
          {
              w.length (64).line (0, "C2~ D#2~ G2~ F2~ D#2~ C2~ A#1~ C2~ G1~ G#1~ C2~ D#2~ D2~ A#1~ G1~ A#1~")
               .sweep (cutoff, cutoffEnd, 0, 64, 35, 70).sweep (lfoInt, lfoIntEnd, 32, 32, 0, 45);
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
} // namespace omega::volcabass
