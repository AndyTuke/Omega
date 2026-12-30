#pragma once

#include "Sequencer/OxiOneConvert.h"
#include "Sequencer/OxiOneProject.h"

#include <Plugin/FactoryPreset.h>

#include <functional>
#include <string>
#include <vector>

namespace omega::oxione
{
// Our own music, written out as text: a word for each step. A dot is a rest; else notes with their octave (C3 is 60), joined
// by / for a chord, then any of: _ tied on, ' louder, , softer, *3 three times, ? every other time.
namespace write
{
inline int noteIn (const std::string& w, size_t& i)
{
    constexpr int ofLetter[] = { 9, 11, 0, 2, 4, 5, 7 }; // A to G
    int note = ofLetter[w[i++] - 'A'];
    if (i < w.size() && w[i] == '#') { ++note; ++i; }
    const bool below = i < w.size() && w[i] == '-';
    if (below) ++i;
    const int octave = w[i++] - '0';
    return note + (2 + (below ? -octave : octave)) * 12;
}
inline void line (Pattern& p, int row, const std::string& text, int gatePercent = 50)
{
    int at = 0;
    for (size_t i = 0; i < text.size() && at < maxSteps;)
    {
        const size_t end = std::min (text.find (' ', i), text.size());
        const auto w = text.substr (i, end - i);
        i = end + 1;
        if (w.empty())
            continue;
        auto& step = p.steps[(size_t) row][(size_t) at++];
        if (w == ".")
            continue;
        size_t c = 0;
        std::uint64_t notes = 0;
        if (w[0] == 'x') // a drum's hit: the track's own note
        {
            notes = Notes::only (p.tracks[(size_t) row].note);
            ++c;
        }
        else
            do
                notes = Notes::with (notes, noteIn (w, c), 7);
            while (c < w.size() && w[c] == '/' && ++c);
        step.notes = notes;
        step.changeSound ([&] (Sound& s)
        {
            s.gate = gatePercent;
            for (; c < w.size(); ++c)
                switch (w[c])
                {
                    case '_':  s.gate = gate::tie; break;
                    case '\'': s.velocity = 112; break;
                    case ',':  s.velocity = 42; break;
                    case '?':  s.trig = when::firstRatio + 1; break;
                    case '*':  s.repeats = std::max (1, w[++c] - '0'); break;
                    default: break;
                }
        });
    }
    p.tracks[(size_t) row].end = (std::uint8_t) std::max (0, at - 1);
}
} // namespace write

struct GridPreset
{
    const char* name;
    float tempo;
    std::function<void (std::array<Pattern, numSequencers>&)> fill;
};

inline const std::vector<GridPreset>& gridPresets()
{
    using P = std::array<Pattern, numSequencers>;
    const auto drums = [] (Pattern& p, std::initializer_list<std::pair<int, const char*>> lines) // on channel 10, a note and its hits
    {
        p.mode = (std::uint8_t) Mode::multitrack;
        int row = 0;
        for (const auto& [note, text] : lines)
        {
            p.tracks[(size_t) row].channel = 9;
            p.tracks[(size_t) row].note = (std::uint8_t) note;
            write::line (p, row++, text);
        }
        for (; row < numRows; ++row)
            p.tracks[(size_t) row].channel = 9;
    };
    const auto tune = [] (Pattern& p, int scale, int root, const char* text, int gatePercent = 50)
    {
        p.scale = (std::uint8_t) scale;
        p.root = (std::uint8_t) root;
        write::line (p, 0, text, gatePercent);
    };
    const auto chords = [tune] (Pattern& p, int scale, int root, const char* text) { p.mode = (std::uint8_t) Mode::poly; tune (p, scale, root, text, 90); };

    static const std::vector<GridPreset> presets
    {
        { "Four Friends", 122.0f, [=] (P& q)
          {
              tune (q[0], 2, 33, "A0 . A0 . . A0 C1' . A0 . A0 E1 . G0 . G0*2");
              chords (q[1], 2, 57, "A2/C3/E3_ A2/C3/E3 . . . . . . F2/A2/C3_ F2/A2/C3 . . . . G2/B2/D3, .");
              q[1].tracks[0].division = 3;
              tune (q[2], 2, 69, "E4 . . C4, . A3 . . B3' . . G3, . . D4? .");
              q[2].tracks[0].end = 14;
              drums (q[3], { { 36, "x' . . . x . . . x' . . . x . . ." }, { 38, ". . . . x' . . . . . . . x' . . x,?" }, { 42, "x, . x . x, . x . x, . x . x, . x x,*2" }, { 46, ". . . . . . . . . . . . . . x ." } });
          } },
        { "Uneven Table", 104.0f, [=] (P& q)
          {
              tune (q[0], 3, 38, "D1' . . D1 . F1 . . D1 . A0 . C1");
              tune (q[1], 3, 62, "D3 F3, A3 . C4 . A3 F3, G3 . E3");
              tune (q[2], 3, 74, "A4, . . . . D4, .");
              for (int i = 0; i < maxSteps; ++i)
                  q[2].steps[0][(size_t) i].changeClimb ([] (Climb& c) { c.amount = 2; c.up = 7; c.mode = Climb::pendulum; });
              drums (q[3], { { 36, "x' . . . . x . ." }, { 37, ". . x . . . . x, . . ." }, { 42, "x x, x,"  }, { 39, ". . . . x' . . . . . . . . . . ." } });
          } },
        { "Climbing Out", 128.0f, [=] (P& q)
          {
              tune (q[0], 1, 48, "C2 . C2 G2 . C2 . E2");
              for (int i = 0; i < maxSteps; ++i)
                  q[0].steps[0][(size_t) i].changeClimb ([] (Climb& c) { c.amount = 1; c.up = 6; });
              tune (q[1], 1, 36, "C1_ C1_ C1_ C1 . . . . A0_ A0_ A0 . F0_ F0 G0_ G0");
              drums (q[2], { { 36, "x' . . . x' . . . x' . . . x' . . x,?" }, { 42, ". . x . . . x . . . x . . . x*3 ." }, { 39, ". . . . x . . . . . . . x . . ." } });
          } },
        { "Slow Tide", 72.0f, [=] (P& q)
          {
              chords (q[0], 5, 53, "F2/C3/E3/A3_ F2/C3/E3/A3_ F2/C3/E3/A3_ F2/C3/E3/A3 D2/A2/C3/F3_ D2/A2/C3/F3_ D2/A2/C3/F3 G2/B2/E3/A3");
              q[0].tracks[0].division = 2;
              tune (q[1], 5, 65, "F4, . . C4, . . E4 . A3, . . . G4, . B3 .");
              q[1].tracks[0].division = 3;
              q[1].tracks[0].direction = (std::uint8_t) Direction::drunk;
              tune (q[2], 5, 29, "F0_ F0_ F0_ F0 D0_ D0_ D0 G0");
              q[2].tracks[0].division = 2;
          } },
        { "Hand Made", 96.0f, [=] (P& q)
          {
              drums (q[0], { { 36, "x' . . x, . . x . . . x . . . . ." }, { 38, ". . . . x' . . x, . x, . . x' . . x,*2" }, { 42, "x x, x x, x x, x x, x x, x x, x x, . ." },
                             { 46, ". . . . . . . . . . . . . . x ." }, { 45, ". . . . . . . . . . . . . x? . x?" } });
              q[0].swing = 60;
              for (int i = 0; i < 16; ++i) // the snare a little behind, the hats a little loose
              {
                  q[0].steps[1][(size_t) i].changeSound ([] (Sound& s) { s.offset = 6; });
                  q[0].steps[2][(size_t) i].changeSound ([i] (Sound& s) { s.offset = (i * 5) % 7 - 3; });
              }
              tune (q[1], 9, 40, "E1' . . E1 . G1 . . A1 . . G1, . D1 . .", 70);
              q[1].swing = 60;
              chords (q[2], 9, 64, ". . . . E3/G3/B3/D4 . . . . . . E3/G3/A3/D4, . . . .");
              q[2].swing = 60;
          } },
        { "Weather House", 84.0f, [=] (P& q)
          {
              // Chords that lead; a bass, a run of notes and a tune by luck, all of the chord there is.
              q[0].mode = (std::uint8_t) Mode::chord;
              tune (q[0], 2, 57, "A2_ A2_ A2_ A2 F2_ F2_ F2_ F2 C3_ C3_ C3_ C3 G2_ G2_ E2_ E2", 95);
              q[0].tracks[0].division = 3;
              for (int i = 0; i < 16; ++i)
                  q[0].steps[0][(size_t) i].changeChord ([i] (Chord& c) { c.type = i < 12 ? 1 : 11; c.voicing = Chord::automatic; c.strum = 12; });
              tune (q[1], 0, 33, "A0' . . A0, . . A0 . . . A0 . A#0 . B0 .");
              tune (q[2], 0, 69, "A3, . B3 A#3, . C4 . B3 A3, . D4 .");
              q[3].mode = (std::uint8_t) Mode::stochastic;
              q[3].root = 72;
              for (int c = 0; c < 12; ++c)
                  q[3].tune.notes[(size_t) c] = (std::uint8_t) (c < 5 ? 6 - c : 0);
              q[3].tune.density = 3;
              for (const size_t follower : { 1u, 2u, 3u })
                  q[follower].leader = 1;
          } },
        { "Loose Threads", 118.0f, [=] (P& q)
          {
              // Four tracks of lanes that are all of different lengths, over drums made up as they play.
              auto& p = q[0];
              p.mode = (std::uint8_t) Mode::matriceal;
              p.scale = 9;
              p.root = 45;
              const auto lane = [&p] (int row, int kind, std::initializer_list<int> values)
              {
                  auto& l = p.matrix[(size_t) row].lanes[(size_t) kind];
                  size_t i = 0;
                  for (const int v : values)
                      l.steps[i++].value = (std::int8_t) v;
                  (kind == Lane::trigger ? p.tracks[(size_t) row].end : l.end) = (std::uint8_t) (values.size() - 1);
              };
              constexpr int roots[] = { 33, 57, 69, 81 };
              for (int row = 0; row < numMatrixTracks; ++row)
              {
                  p.tracks[(size_t) row].note = (std::uint8_t) roots[row];
                  p.tracks[(size_t) row].channel = (std::uint8_t) row;
              }
              lane (0, Lane::trigger, { 1, 0, 0, 1, 0, 0, 1, 0 });
              lane (0, Lane::note, { 0, 0, 0, 2, 0, 0, 1, 0, 0, 0, 0, -1 });
              lane (1, Lane::trigger, { 1, 0, 1, 0, 1, 1, 0 });
              lane (1, Lane::note, { 0, 1, 2, 3, 4 });
              lane (1, Lane::velocity, { 100, 50, 75 });
              lane (2, Lane::trigger, { 0, 0, 1, 0, 0 });
              lane (2, Lane::interval, { 1, 0, 0 });
              lane (2, Lane::retrigger, { 1, 1, 1, 3 });
              lane (3, Lane::trigger, { 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 });
              lane (3, Lane::note, { 0, 2, 4 });
              lane (3, Lane::gate, { 100 });
              drums (q[4], { { 36, "." }, { 38, "." }, { 42, "." } });
              for (auto& t : q[4].tracks)
                  t.end = 31;
              q[4].drums.density[0] = 35;
              q[4].drums.density[1] = 25;
              q[4].drums.density[2] = 60;
              q[4].drums.x = 40;
              q[4].drums.chaos = 15;
          } },
        { "Seven Over Five", 112.0f, [=] (P& q)
          {
              // A domino of seven notes over a rhythm of five in a bar, over a saga whose steps are never the same length.
              auto& p = q[0];
              tune (p, 2, 69, "A3' . . C4 . . E4, . . G4 . . D4 . . .");
              convert::toDomino (p);
              p.mode = (std::uint8_t) Mode::domino;
              write::line (p, 1, "A3 C4, E4 G4, D4' B3 E3,", 60);
              p.steps[0][12].changeSound ([] (Sound& s) { s.repeats = 2; });
              auto& s = q[1];
              tune (s, 2, 33, "A0' . . . . . A0 . G0 . . . . F0 . . . . . . E0 . . E1 . . G0 . D0 . . .", 80);
              convert::toSaga (s);
              s.mode = (std::uint8_t) Mode::saga;
              chords (q[2], 2, 57, "A2/C3/E3_ A2/C3/E3_ A2/C3/E3 . F2/A2/C3_ F2/A2/C3 G2/B2/D3 .");
              q[2].tracks[0].division = 2;
              drums (q[3], { { 36, "x' . . . . . x . x . . . . . . ." }, { 37, ". . . x, . . . . . . x . . . x, ." }, { 42, "x x, . x, x . x, . x x, . x, x . x, x,*2" } });
          } },
        { "Empty", 120.0f, [] (P&) {} },
    };
    return presets;
}
} // namespace omega::oxione
