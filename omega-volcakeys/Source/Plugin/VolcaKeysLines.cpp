#include "Plugin/VolcaKeysLines.h"

#include "Audio/VolcaKeysParams.h"

#include <Sequencer/SequenceWriter.h>

#include <functional>
#include <map>

namespace omega::volcakeys
{
namespace
{
constexpr int endOf (int knob) { return numMotionKnobs + knob; } // the lane for where a knob ends its step

const std::map<std::string_view, std::function<void (SequenceWriter&)>>& lines()
{
    using W = SequenceWriter;
    static const std::map<std::string_view, std::function<void (W&)>> all
    {
        { "Init", [] (W& w) { w.line (0, "A2+C3+E3 . . A2+C3+E3 . . F2+A2+C3 . . . G2+B2+D3 . . . E3 ."); } },
        { "Paper Lantern", [] (W& w)
          {
              w.length (64).line (0, "A2+C3+E3 - - - - - - - - - - - - . . . F2+A2+C3 - - - - - - - - - - - - . . . C3+E3+G3 - - - - - - - - - - - - . . . G2+B2+D3 - - - - - - - - - - - - . . .")
               .sweep (cutoff, endOf (cutoff), 0, 32, 45, 68).sweep (cutoff, endOf (cutoff), 32, 32, 68, 45);
          } },
        { "Stab City", [] (W& w)
          {
              w.length (32).line (0, "D3+F3+A3' . . D3+F3+A3' . . D3+F3+A3' . . . C3+E3+G3' . . D3+F3+A3' . . D3+F3+A3' . . D3+F3+A3' . . F3+A3+C4' . . . E3+G3+B3' . C3+E3+G3' . .")
               .move (feedback, 0, { 30, -1, -1, 30, -1, -1, 72, -1, -1, -1, 30, -1, -1, 72 });
              w.next().line (0, "A#2+D3+F3' . . A#2+D3+F3' . . A#2+D3+F3' . . . C3+E3+G3' . . D3+F3+A3' . .");
          } },
        { "Fat Controller", [] (W& w)
          {
              w.length (64).line (0, "A2 - A2 . C3 . A2 - . A2 E3 - D3 . C3 . F2 - F2 . A2 . F2 - . F2 C3 - B2 . A2 . G2 - G2 . B2 . G2 - . G2 D3 - C3 . B2 . E3 - - . D3 - . C3 B2 - G2 . B2 . G#2 .")
               .sweep (cutoff, endOf (cutoff), 48, 16, 55, 80);
          } },
        { "Two Storeys", [] (W& w) { w.length (32).line (0, "E3 . G3 . B3 . . A3 . G3 . E3 D3 . . . C3 . E3 . G3 . . F#3 . D3 . F#3 A3 - - ."); } },
        { "Perfect Stranger", [] (W& w)
          {
              w.length (64).line (0, "F2 - - F2 . . G#2 - - G2 - . F2 - . . C3 - - C3 . . A#2 - - G#2 - . G2 - . . C#3 - - C#3 . . C3 - - G#2 - . F2 - . . D#3 - - C#3 . . C3 - - A#2 - . G2 - C3 -")
               .move (cutoffEg, 0, { 30, -1, -1, 55, -1, -1, 30 });
          } },
        { "Bell Foundry", [] (W& w)
          {
              w.length (32).line (0, "A3 . . . E3 . . . G3 . . C4 . . . . F3 . . . D3 . . E3 . . . . A2 . . .")
               .move (detune, 0, { 90, -1, -1, -1, 75, -1, -1, -1, 97, -1, -1, 60, -1, -1, -1, -1, 84, -1, -1, -1, 100, -1, -1, 70, -1, -1, -1, -1, 95 });
          } },
        { "Robot Choir", [] (W& w)
          {
              w.length (32).line (0, "C3+D#3+G3 - - - - - . . C3+F3+G#3 - - - - - . . A#2+D3+G3 - - - - - . . B2+D3+F3 - - - - - . .")
               .sweep (cutoff, endOf (cutoff), 0, 16, 35, 75).sweep (cutoff, endOf (cutoff), 16, 16, 75, 35);
          } },
        { "Sunday Drive", [] (W& w)
          {
              w.length (64).line (0, "D3+F#3+A3 - - . . . D3+F#3+A3 . . . B2+D3+F#3 - - . . . B2+D3+F#3 - - . . . B2+D3+F#3 . . . G2+B2+D3 - - . . . G2+B2+D3 - - . . . G2+B2+D3 . . . A2+C#3+E3 - - . . . A2+C#3+E3 - - . . . E3 . F#3 . G3 . . . A3 . . .");
          } },
        { "Glass Stairs", [] (W& w)
          {
              w.length (48).line (0, "C3 E3 G3 B3 G3 E3 D3 F3 A3 C4 A3 F3 E3 G3 B3 D4 B3 G3 F3 A3 C4 E4 C4 A3 G3 B3 D4 F4 D4 B3 A3 C4 E4 G4 E4 C4 F3 A3 C4 E4 C4 A3 G3 B3 D4 F4 D4 B3")
               .sweep (delayTime, endOf (delayTime), 24, 24, 45, 70);
          } },
        { "Slow Tram", [] (W& w)
          {
              w.length (64).line (0, "G2+A#2+D3 - - - - - - - - - - - - - - - D#3+G3+A#3 - - - - - - - - - - - - - - - C3+D#3+G3 - - - - - - - - - - - - - - - D3+F#3+A3 - - - - - - - D3+F3+A#3 - - - - - - .");
          } },
        { "Siren Song", [] (W& w)
          {
              w.length (32).line (0, "A2 - - - - - - - - - - - . . . . C3 - - - - - - - - - G2 - - . . .")
               .sweep (lfoRate, endOf (lfoRate), 0, 12, 35, 75).sweep (lfoRate, endOf (lfoRate), 16, 10, 60, 30);
          } },
        { "Penny Whistle", [] (W& w) { w.length (32).line (0, "D3 - E3 F#3 A3 - F#3 . E3 - D3 . B2 . . . D3 - E3 F#3 A3 - B3 . A3 - F#3 . E3 . . ."); } },
        { "Dub Office", [] (W& w)
          {
              w.length (64).line (0, ". . . . E3+G3+B3' . . . . . . . E3+G3+B3' . . . . . . . E3+G3+B3' . . . . . . E3+G3+B3' . . D3+F#3+A3' . . . . . C3+E3+G3' . . . . . . . C3+E3+G3' . . . . . . . D3+F#3+A3' . . . . . . D3+F#3+A3' . . B2+D3+F#3' . . .")
               .move (feedback, 0, { 45, -1, -1, -1, 45, -1, -1, -1, -1, -1, -1, -1, 80, 86, 86, 80, 70, 60, 45 }).move (feedback, 48, { 45, -1, -1, 80, 88, 88, 88, 82, 70, 55 });
          } },
        { "Night Shift", [] (W& w)
          {
              w.length (64).line (0, "A2 . A2 A2 . A2 . G2 A2 . C3 . A2 . E3 D3").sweep (cutoff, endOf (cutoff), 0, 32, 35, 70).sweep (cutoff, endOf (cutoff), 32, 32, 70, 35);
              w.next().line (0, "F2 . F2 F2 . F2 . G2 F2 . A2 . F2 . C3 B2");
          } },
        { "Marble Run", [] (W& w)
          {
              w.length (56).line (0, "A3 . E3 . C3 . B2 C3 . G3 . E3 . D3 F3 . C3 . A2 . G2 G2 . D3 . B2 . E3")
               .move (decay, 0, { 25, -1, 35, -1, 45, -1, 55, 25, -1, 35, -1, 45, -1, 60 });
          } },
        { "Harbour Lights", [] (W& w)
          {
              w.length (64).line (0, "E3+G#3+B3 - - - - - - - - - - . E3+F#3+B3 - - . C#3+E3+G#3 - - - - - - - - - - . C#3+F#3+G#3 - - . A2+C#3+E3 - - - - - - - - - - . B2+C#3+E3 - - . B2+D#3+F#3 - - - - - - - - - - . B2+E3+F#3 - - .")
               .sweep (lfoCutoff, endOf (lfoCutoff), 0, 32, 5, 25).sweep (lfoCutoff, endOf (lfoCutoff), 32, 32, 25, 5);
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
} // namespace omega::volcakeys
