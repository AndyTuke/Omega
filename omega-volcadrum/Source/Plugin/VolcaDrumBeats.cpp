#include "Plugin/VolcaDrumBeats.h"

#include "Audio/VolcaDrumParams.h"

#include <Sequencer/BeatWriter.h>

#include <functional>
#include <map>

namespace omega::volcadrum
{
namespace
{
using Beat = BeatWriter;
constexpr float one = 1.0f / semitonesOfPitch; // a semitone, in PITCH's travel
constexpr float from (int semitone) { return one * (float) semitone; } // above the lowest, an E: 12 is an octave up
enum Part { kick, snare, closedHat, openHat, tuned, extra };

// The rows are written in bars, the numbers under them in ninths: how likely a hit is, how many slices, how hard, or a knob's place.
const std::map<std::string_view, std::function<void (Beat&)>>& beats()
{
    static const std::map<std::string_view, std::function<void (Beat&)>> all
    {
        { "Init", [] (Beat& b) { b.row (kick, "x...x...x...x...").row (snare, "....x.......x...").row (closedHat, "x.x.x.x.x.x.x.x."); } },
        { "First Light", [] (Beat& b)
          {
              b.length (64).row (kick, "x.....x...x.....").row (snare, "....x.......x...").ninths (snare, stress, "....7.......9...").row (closedHat, "xxx.xxx.xxx.xxx.").ninths (closedHat, stress, "9.......6.......")
               .row (openHat, "..............x.").row (tuned, "..x..x.....x..x.").places (tuned, pitch, from (41), one, "..0..3.....0..5...0..3.....7..3.").row (extra, "................................................" "............x.x.")
               .ninths (closedHat, slices, "................" "..........1....." "................" "..........3.....");
              b.next().row (kick, "x..x..x...x..x..").row (extra, "............x...");
          } },
        { "Glass Bottles", [] (Beat& b)
          {
              b.length (64).row (kick, "x.......x.x.....").row (snare, "....x.......x...").row (closedHat, "x.xxx.x.x.xxx.x.").ninths (closedHat, chance, "9.569.5.9.569.5.").row (openHat, "......x.")
               .row (tuned, "x..x..x..x..x.x.").places (tuned, pitch, from (55), one, "5..8..c..a..f.c.5..8..a..8..5.3.").row (extra, "..x....x........").ninths (extra, chance, "..6....4........")
               .move (waveVoice, waveTune, 0, { 72 }).move (waveVoice, waveTune, 32, { 77 }).move (waveVoice, waveTune, 48, { 68 });
          } },
        { "Rust Belt", [] (Beat& b)
          {
              b.length (32).row (kick, "x...x...x...x..x").ninths (kick, stress, "9...6...9...6...").row (snare, "....x..x....x...").ninths (snare, stress, "....9.......9...").row (closedHat, "xxxxxxxxxxxxxxxx").ninths (closedHat, stress, "....5.......5...")
               .row (openHat, "..x...x...x...x.").row (tuned, "...x..x....x.x..").ninths (tuned, rate, "...7..5....8.3..").row (extra, "............................x...").ninths (snare, slices, "................" ".......4........");
          } },
        { "Pocket Tabla", [] (Beat& b)
          {
              b.length (56).row (kick, "x.....x...x...").row (snare, "..x.x...x..x.x").ninths (snare, stress, "....8.......6.").places (snare, pitch, from (48), one, "..3.3...6..8.3").row (closedHat, "x.xx.xx.xx.xx.").ninths (closedHat, chance, "9.59.59.59.59.")
               .row (openHat, "....x.......x.").row (tuned, "......x.....x.").ninths (tuned, amount, "......2.....7.").row (extra, "x..x...x..x...").ninths (extra, chance, "9..6...7..5...")
               .ninths (snare, slices, "..........................................." "..x..2..").move (snare, slices, 53, { 7 });
          } },
        { "Circuit Rain", [] (Beat& b)
          {
              // Every part has steps of its own to leave out, so they drift against one another.
              b.length (64).row (kick, "x...x...x...x...").row (snare, "....x.......x...").row (closedHat, "x.x.x.xxx.x.x.x.").leaveOut (closedHat, "..............xx").row (openHat, "..x....x..x.....").leaveOut (openHat, ".............xxx")
               .row (tuned, "x..x.x..x.x..x..").leaveOut (tuned, "...........xxxxx").row (extra, ".....x.....x....").leaveOut (extra, "............xxxx").ninths (extra, chance, ".....6.....8....")
               .ninths (closedHat, slices, "......1.......2.");
          } },
        { "Heavy Water", [] (Beat& b)
          {
              b.length (64).row (kick, "x.........x.....x.......x.x.....").row (snare, "........x.......").row (closedHat, "x..x..x...x..x..").ninths (closedHat, chance, "9..7..9...7..8..").row (openHat, "..............x.................")
               .row (tuned, "......x......x..").places (tuned, pitch, from (22), one, "......5......8........5......0..").row (extra, "...x........x..............x....").move (waveVoice, waveTune, 0, { 30 }).move (waveVoice, waveTune, 32, { 34 }).move (waveVoice, waveTune, 48, { 26 });
          } },
        { "Paper Tiger", [] (Beat& b)
          {
              b.length (32).row (kick, "x..x..x.x..x..x.").row (snare, "....x.......x..x").ninths (snare, stress, "....9.......9..2").row (closedHat, "xx.xxx.xxx.xxx.x").row (openHat, "..x...x...x...x.").row (tuned, "x.x..x.x..x.x...").places (tuned, pitch, from (39), one, "7.a..7.5..7.e...7.a..7.5..c.a...")
               .row (extra, "............................x...").ninths (closedHat, slices, "........1.......").ninths (extra, slices, "............................2...");
          } },
        { "Night Factory", [] (Beat& b)
          {
              b.length (64).row (kick, "x...x...x...x...").ninths (kick, stress, "9").row (snare, "............x.....x.........x...").row (closedHat, "x.xxx.xxx.xxx.xx").row (openHat, "..x...x...x...x.").row (tuned, "x..x..x..x..x..x")
               .ninths (tuned, rate, "9..7..5..8..6..9").ninths (tuned, release, "4..5..3..6..4..3").row (extra, "......................x.........").move (kick, slices, 60, { 15 }).move (waveVoice, waveDecay, 32, { 70 }).move (waveVoice, waveDecay, 0, { 45 });
          } },
        { "Marble Run", [] (Beat& b)
          {
              // Five parts of five lengths, all in one scale.
              b.length (64).row (kick, "x.....x...").leaveOut (kick, "............xxxx").row (snare, "x..x......x.....").leaveOut (snare, "...........xxxxx").row (closedHat, "x.x.x.x.x.x.x.x.").leaveOut (closedHat, "..............xx")
               .row (openHat, "...x.....x......").leaveOut (openHat, ".............xxx").row (tuned, "x.x..x.x..x.x..x").places (tuned, pitch, from (44), one, "0.4..7.4..c.9..2").row (extra, ".x...x..........").leaveOut (extra, ".........xxxxxxx");
          } },
        { "Bad Wiring", [] (Beat& b)
          {
              b.length (32).row (kick, "x..x....x.x...x.").row (snare, "....x..x....x...").ninths (snare, rate, "....9..4....9.......9..2....7...").row (closedHat, "xxxxxxxxxxxxxxxx").ninths (closedHat, chance, "9595959595959595").row (openHat, "..x....x..x..x..").ninths (openHat, chance, "..7....6..8..5..")
               .row (tuned, "...x.x....x..x..").ninths (tuned, pitch, "...2.5....1..4..").row (extra, "..............x.").ninths (extra, slices, "..............3...............7.");
          } },
        { "Long Corridor", [] (Beat& b)
          {
              b.length (64).row (kick, "x.......x.......").row (snare, "....x.......x...").row (closedHat, "..x...x...x...x.").row (openHat, "...............................x................x...............").row (tuned, "x.....x.....x...").places (tuned, pitch, from (46), one, "7.....a.....5...7.....a.....e...").row (extra, "............................x...");
          } },
        { "Wooden Spoons", [] (Beat& b)
          {
              b.length (48).row (kick, "x.....x.....").row (snare, "x.xx.xx.x.x.").ninths (snare, stress, "9...6...9...").row (closedHat, "xxxxxx").ninths (closedHat, stress, "7..").row (openHat, "...x.....x.x").row (tuned, "x..x..x..x..x..x..x.xx..").places (tuned, pitch, from (43), one, "5..8..5..0..5..8..3.58..")
               .row (extra, "......x...........x.....").ninths (snare, slices, "...................................." ".........2..");
          } },
        { "Deep Six", [] (Beat& b)
          {
              b.length (64).row (kick, "x...x...x...x...").row (snare, "....x.......x...").row (closedHat, "x.x.x.x.x.x.x.x.").ninths (closedHat, stress, "..7...7...7...7.").row (openHat, "......x.......x.").row (tuned, "..xx..xx..x.x.xx").places (tuned, pitch, from (12), one, "..00..03..0.5.37")
               .places (tuned + numParts, pitch, from (24), one, "..00..03..0.5.37").row (extra, "............................x..x");
          } },
        { "Tin Angels", [] (Beat& b)
          {
              b.length (64).row (kick, "x.....x...x.....").row (snare, "........x.......").row (closedHat, "x.x.x.xxx.x.x.x.").row (openHat, "...........x....").row (tuned, "x....x....x....x").places (tuned, pitch, from (58), one, "7....a....5....7").row (extra, "..x.............x.....x.........").places (extra, pitch, from (53), one, "..5.............0.....7.........")
               .ninths (closedHat, slices, "..............................4.");
          } },
        { "Slow Machines", [] (Beat& b)
          {
              b.length (32).row (kick, "x.......x..x....").row (snare, "....x.......x...").row (closedHat, "x..xx..xx..xx..x").row (openHat, "x...............").row (tuned, "x...x...x...x...").places (tuned, pitch, from (27), one, "5...8...5...0...").ninths (tuned, rate, "5...7...4...8...6...3...7...9...").row (extra, "..........x...x.");
          } },
        { "Clean Slate", [] (Beat& b) { b.length (16).row (kick, "x...x...x...x..."); } },
    };
    return all;
}
} // namespace

void playBeat (std::string_view preset, DrumSequencer& sequencer, MotionMemory& memory)
{
    if (const auto found = beats().find (preset); found != beats().end())
    {
        Beat beat (sequencer, memory, numSequences);
        found->second (beat);
    }
}
} // namespace omega::volcadrum
