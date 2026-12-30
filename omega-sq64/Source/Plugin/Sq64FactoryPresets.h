#pragma once

#include "Sequencer/Sq64Project.h"

#include <Sequencer/NoteName.h>

#include <memory>
#include <string>
#include <vector>

namespace omega::sq64
{
// Our own music, written out as text: a word for each step. A dot is a rest, x a drum's hit; else notes (C4 is 60), joined by
// / for a chord, then any of: _ tied on, ~ tied and sliding, ! loud, , soft, *3 in three slices, ? every other time, % half the times.
namespace write
{
inline void line (Pattern& p, const std::string& text, int gatePercent = 50)
{
    int at = 0;
    for (size_t i = 0; i < text.size() && at < maxSteps;)
    {
        const size_t end = std::min (text.find (' ', i), text.size());
        const auto word = text.substr (i, end - i);
        i = end + 1;
        if (word.empty())
            continue;
        auto& step = p.steps[(size_t) at++];
        if (word == ".")
            continue;
        size_t c = word[0] == 'x' ? 1 : 0;
        std::uint64_t notes = 0;
        if (c == 0)
            do
                notes = NoteSet::with (notes, noteIn (word, c), mostNotes);
            while (c < word.size() && word[c] == '/' && ++c);
        step.notes = notes;
        step.change ([&] (Sound& s)
        {
            s.isOn = true;
            s.gate = gatePercent;
            for (; c < word.size(); ++c)
                switch (word[c])
                {
                    case '_': s.gate = gates::tie; break;
                    case '~': s.gate = gates::tie + 40; break;
                    case '!': s.mod = 244; break;
                    case ',': s.mod = 110; break;
                    case '?': s.plays = when::firstRatio + 1; break;
                    case '%': s.plays = 50; break;
                    case '*': s.slice = slices::of (slices::flat, std::max (1, word[++c] - '0')); break;
                    default: break;
                }
        });
    }
    p.length = (std::uint8_t) std::max (1, at);
}
inline void tune (Content& c, int track, int pattern, int scale, int root, const char* text, int gatePercent = 50)
{
    auto& p = c.patterns[(size_t) track][(size_t) pattern];
    p.scale = (std::uint8_t) scale;
    p.root = (std::uint8_t) root;
    line (p, text, gatePercent);
}
inline void drum (Content& c, int which, int pattern, const char* text) { line (c.patterns[(size_t) (numMelody + which)][(size_t) pattern], text, 30); }
inline void chain (Content& c, int track, std::initializer_list<int> patterns)
{
    size_t i = 0;
    for (const int p : patterns)
        c.chains[(size_t) track][i++] = (std::uint8_t) p;
    c.isChained[(size_t) track] = 1;
}
} // namespace write

struct SongPreset
{
    const char* name;
    float tempo, swing; // percent
    void (*fill) (Content&);

    std::unique_ptr<Content> make() const
    {
        auto c = std::make_unique<Content>();
        if (fill != nullptr)
        {
            c->name = Name::of (name);
            fill (*c);
        }
        return c;
    }
};

inline const std::vector<SongPreset>& songPresets()
{
    enum { kick, snare, closedHat, openHat, clap, rim, lowTom, highTom };
    enum { equal, major, minor, dorian };
    static const std::vector<SongPreset> presets
    {
        { "Homeward", 118.0f, 54.0f, [] (Content& c)
          {
              write::tune (c, 0, 0, minor, 9, "A2! . A2, . . A2 E2 . G2! . G2, . . G2 D2 F2, "
                                              "F2! . F2, . . F2 C2 . E2! . E2, . G2 . G#2 .");
              write::tune (c, 1, 0, minor, 9, "A3/C4/E4_ A3/C4/E4 . . . A3/C4/E4, . . G3/B3/D4_ G3/B3/D4 . . . G3/B3/D4, . . "
                                              "F3/A3/C4_ F3/A3/C4 . . . F3/A3/C4, . . E3/G3/B3_ E3/G3/B3 . . E3/G#3/B3_ E3/G#3/B3 . .");
              write::tune (c, 2, 0, minor, 9, ". . . . E5 . D5, C5 . . . . B4 . . . . . . . A4 . C5, E5 . . . . D5~ B4 . .");
              write::drum (c, kick, 0, "x! . . . x . . . x! . . . x . . x,?");
              write::drum (c, snare, 0, ". . . . x! . . . . . . . x! . . .");
              write::drum (c, closedHat, 0, "x x, . x x x, . x x x, . x x x, . x*2");
              write::drum (c, openHat, 0, ". . x . . . x . . . x . . . x .");
          } },
        { "Sixty 4", 126.0f, 50.0f, [] (Content& c)
          {
              // One line of all 64 steps over a bass of a bar.
              write::tune (c, 0, 0, dorian, 2, "D2! . D3, D2 . D2 . C2 . D2 . F2 . D2, G2 A2,");
              write::tune (c, 1, 0, dorian, 2, "A4 . . F4 . . D4 . E4 . F4 . . . . . G4 . . E4 . . C4 . D4 . E4 . . . . . "
                                               "A4 . . F4 . . D4 . E4 . F4 . G4 . A4 . C5! . . B4 . . A4 . G4~ A4 . . F4 . E4 .");
              write::tune (c, 2, 0, dorian, 2, "D4/F4/A4, . . . . . . . . . . . . . . . C4/E4/G4, . . . . . . . . . . . . . . . "
                                               "D4/F4/A4, . . . . . . . . . . . . . . . G3/B3/D4, . . . . . . . . . . . . . . .", 95);
              write::drum (c, kick, 0, "x! . . . x! . . . x! . . . x! . . .");
              write::drum (c, clap, 0, ". . . . x . . . . . . . x . . x,?");
              write::drum (c, closedHat, 0, ". . x . . . x . . . x . . . x x,%");
              write::drum (c, lowTom, 0, ". . . . . . . x% . . . . . . . . . . . . . . . . . . . x . x x, x*3");
          } },
        { "Odd Feet", 108.0f, 50.0f, [] (Content& c)
          {
              // Every line a length of its own, and none of them waits for the others.
              write::tune (c, 0, 0, minor, 4, "E2! . . E2 . G2 .");
              write::tune (c, 1, 0, minor, 4, "B3 E4, . G4 .");
              write::tune (c, 2, 0, minor, 4, "E5, . . . D5, . . B4, . . .");
              write::drum (c, kick, 0, "x! . . x . . x .");
              write::drum (c, rim, 0, ". . x . . x, . . . x .");
              write::drum (c, closedHat, 0, "x x, x,");
              write::drum (c, clap, 0, ". . . . x . . . . . . . x . .");
              for (auto& line : c.patterns)
                  line[0].isFree = 1;
          } },
        { "Kettle", 96.0f, 62.0f, [] (Content& c)
          {
              // An arpeggio of chords, and drums that fill themselves in.
              write::tune (c, 0, 0, major, 5, "F2_ F2 . F2 . . C2 . D2_ D2 . D2 . F2, C2 .", 70);
              write::tune (c, 1, 0, major, 5, "F3/A3/C4/E4_ F3/A3/C4/E4_ F3/A3/C4/E4_ F3/A3/C4/E4 D3/F3/A3/C4_ D3/F3/A3/C4_ D3/F3/A3/C4_ D3/F3/A3/C4");
              c.patterns[1][0].voicing = (std::uint8_t) Voicing::arp;
              c.patterns[1][0].division = sixteenths + 2;
              c.patterns[1][0].arpRate = 2;
              write::tune (c, 2, 0, major, 5, "C5 . . A4, . . . . . . F4 . G4, . A4 .");
              c.patterns[2][0].order = (std::uint8_t) Order::stochastic;
              write::drum (c, kick, 0, "x! . . . . . x . . x . . . . . .");
              write::drum (c, snare, 0, ". . . . x! . . x, . . . . x! . . .");
              write::drum (c, closedHat, 0, "x . x . x . x . x . x . x . x .");
              c.patterns[(size_t) (numMelody + closedHat)][0].fill = 40;
          } },
        { "Two Halves", 130.0f, 50.0f, [] (Content& c)
          {
              // Two patterns of each melody track in a chain, the first of them more often.
              write::tune (c, 0, 0, minor, 0, "C2! C2, . C2 . . C2 . C2! C2, . C2 . A#1 . .");
              write::tune (c, 0, 1, minor, 0, "G#1! G#1, . G#1 . . G#1 . A#1! A#1, . A#1 . B1 . .");
              write::tune (c, 1, 0, minor, 0, "G4 . D#4, . C4 . D#4, . G4 . D#4, . C4 . A#3 .");
              write::tune (c, 1, 1, minor, 0, "G#4 . D#4, . C4 . D#4, . A#4 . F4, . D4 . B3 .");
              write::tune (c, 2, 0, minor, 0, "C4/D#4/G4 . . . . . . C4/D#4/G4, . . . . . . . .", 80);
              write::tune (c, 2, 1, minor, 0, "G#3/C4/D#4 . . . . . . . A#3/D4/F4 . . . . . B3/D4/G4, .", 80);
              for (int track = 0; track < numMelody; ++track)
                  write::chain (c, track, { 1, 1, 1, 2 });
              write::drum (c, kick, 0, "x! . . . x! . . . x! . . . x! . x, .");
              write::drum (c, snare, 0, ". . . . x! . . . . . . . x! . . x,%");
              write::drum (c, closedHat, 0, "x, . x x, x, . x x, x, . x x, x, . x x*4");
              write::drum (c, openHat, 0, ". . . . . . . . . . . . . . x? .");
          } },
        { "Pebbles", 140.0f, 50.0f, [] (Content& c)
          {
              // Slices, there and back, and a tune by luck out of one scale.
              write::tune (c, 0, 0, dorian, 7, "G2! . . . F2 . . . G2 . . A#2 . . C3 .", 85);
              write::tune (c, 1, 0, dorian, 7, "G4 A4, A#4 . D5 . C5, A4*3");
              c.patterns[1][0].order = (std::uint8_t) Order::bounce;
              write::tune (c, 2, 0, dorian, 7, "D4, . F4, . A4, . . C5,");
              c.patterns[2][0].order = (std::uint8_t) Order::random;
              c.patterns[2][0].division = sixteenths + 2;
              write::drum (c, kick, 0, "x! . . . . . x . . . x . . . . .");
              write::drum (c, snare, 0, ". . . . . . . . x! . . . . . . x,*4");
              write::drum (c, rim, 0, ". . x . . x . . . . . x . x . .");
              write::drum (c, closedHat, 0, "x x, x, x x, x, x x, x x, x, x x, x, x x*2");
          } },
        { "Empty", 120.0f, 50.0f, nullptr },
    };
    return presets;
}
} // namespace omega::sq64
