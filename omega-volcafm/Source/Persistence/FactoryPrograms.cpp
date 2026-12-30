#include "Persistence/ProgramBank.h"

#include <algorithm>

namespace omega::volcafm
{
namespace
{
// One operator. Its pitch is the note's times ratio (0 is a half) and hundredths more; a fixed one is in hertz: ten to the
// power of ratio, times hundredths. Rates and levels are the envelope's four.
struct Op
{
    int ratio = 1, hundredths = 0, level = 0;
    std::array<int, 4> rates { 99, 99, 99, 99 }, levels { 99, 99, 99, 0 };
    int velocity = 0, detune = 0, faster = 0; // faster: how much quicker its envelope is up the keyboard
    int above = 0;                            // how much quieter above middle C
    int sway = 0;                             // how far the LFO moves its level
    bool fixed = false;
};
struct Shared
{
    int algorithm = 1, feedback = 0;
    int lfoSpeed = 35, lfoDelay = 0, vibrato = 0, tremolo = 0, lfoWave = 4; // 0 triangle, 1 down, 2 up, 3 square, 4 sine, 5 random
    int octaves = 0;
    std::array<int, 4> pitchRates { 99, 99, 99, 99 }, pitchLevels { 50, 50, 50, 50 };
};

Program make (std::string_view called, const Shared& all, const std::array<Op, 6>& ops)
{
    Program p {};
    const auto put = [&p] (int which, int value) { p[(size_t) which] = (std::uint8_t) std::clamp (value, 0, mostOf (which)); };
    for (int i = 0; i < 6; ++i)
    {
        const auto& o = ops[(size_t) i];
        const auto at = [i] (int which) { return byte::of (i, which); };
        for (int r = 0; r < 4; ++r)
        {
            put (at (byte::rate1 + r), o.rates[(size_t) r]);
            put (at (byte::level1 + r), o.levels[(size_t) r]);
        }
        put (at (byte::breakPoint), 39);
        put (at (byte::rightDepth), o.above);
        put (at (byte::rateScaling), o.faster);
        put (at (byte::ampSensitivity), o.sway);
        put (at (byte::velocity), o.velocity);
        put (at (byte::level), o.level);
        put (at (byte::mode), o.fixed ? 1 : 0);
        put (at (byte::coarse), o.ratio);
        put (at (byte::fine), o.hundredths);
        put (at (byte::detune), 7 + o.detune);
    }
    for (int r = 0; r < 4; ++r)
    {
        put (byte::pitchRate1 + r, all.pitchRates[(size_t) r]);
        put (byte::pitchLevel1 + r, all.pitchLevels[(size_t) r]);
    }
    put (byte::algorithm, all.algorithm - 1);
    put (byte::feedback, all.feedback);
    put (byte::oscSync, 1);
    put (byte::lfoSpeed, all.lfoSpeed);
    put (byte::lfoDelay, all.lfoDelay);
    put (byte::lfoPitchDepth, all.vibrato);
    put (byte::lfoAmpDepth, all.tremolo);
    put (byte::lfoWave, all.lfoWave);
    put (byte::pitchSensitivity, 3);
    put (byte::transpose, 24 + 12 * all.octaves);
    setName (p, called);
    return p;
}
} // namespace

Program plainProgram() { return make ("PLAIN", {}, { Op { .level = 90, .rates = { 99, 99, 99, 80 } } }); }

const std::vector<Program>& factoryPrograms()
{
    using R = std::array<int, 4>;
    static const std::vector<Program> all = []
    {
        std::vector<Program> v;
        const auto add = [&v] (std::string_view name, const Shared& s, const std::array<Op, 6>& ops) { v.push_back (make (name, s, ops)); };

        // ---- Keys. Three pairs: a body, a body that brightens with the touch, and the tine
        add ("TINES", { .algorithm = 5, .feedback = 5 },
             { Op { .level = 87, .rates = R { 96, 30, 24, 62 }, .levels = R { 99, 84, 0, 0 }, .velocity = 2, .faster = 2 }, { .ratio = 14, .level = 56, .rates = R { 97, 52, 35, 70 }, .levels = R { 99, 55, 0, 0 }, .velocity = 6, .faster = 3, .above = 20 },
               { .level = 85, .rates = R { 95, 28, 22, 60 }, .levels = R { 99, 82, 0, 0 }, .velocity = 2, .detune = 2, .faster = 2 }, { .level = 74, .rates = R { 96, 35, 22, 62 }, .levels = R { 99, 76, 0, 0 }, .velocity = 5, .detune = -1, .faster = 2, .above = 16 },
               { .level = 80, .rates = R { 95, 30, 24, 60 }, .levels = R { 99, 80, 0, 0 }, .velocity = 2, .detune = -3, .faster = 2 }, { .level = 66, .rates = R { 95, 38, 24, 62 }, .levels = R { 99, 72, 0, 0 }, .velocity = 5, .detune = 3, .faster = 2 } });
        add ("REED PNO", { .algorithm = 5, .feedback = 6, .lfoSpeed = 40, .tremolo = 18 },
             { Op { .level = 87, .rates = R { 95, 32, 26, 66 }, .levels = R { 99, 82, 0, 0 }, .velocity = 2, .faster = 2, .sway = 1 }, { .ratio = 2, .level = 70, .rates = R { 97, 42, 28, 66 }, .levels = R { 99, 70, 0, 0 }, .velocity = 6, .faster = 2, .above = 18 },
               { .level = 82, .rates = R { 95, 32, 26, 66 }, .levels = R { 99, 82, 0, 0 }, .velocity = 2, .detune = 3, .faster = 2, .sway = 1 }, { .ratio = 3, .level = 60, .rates = R { 97, 45, 28, 66 }, .levels = R { 99, 64, 0, 0 }, .velocity = 6, .faster = 2, .above = 20 },
               { .level = 76, .rates = R { 97, 50, 40, 70 }, .levels = R { 99, 60, 0, 0 }, .velocity = 4, .faster = 2 }, { .ratio = 7, .level = 58, .rates = R { 97, 60, 45, 70 }, .levels = R { 99, 50, 0, 0 }, .velocity = 6, .faster = 3 } });
        add ("WIRE KEYS", { .algorithm = 3, .feedback = 5 },
             { Op { .level = 92, .rates = R { 97, 45, 32, 82 }, .levels = R { 99, 80, 0, 0 }, .velocity = 1, .faster = 3 }, { .ratio = 3, .level = 78, .rates = R { 98, 48, 30, 80 }, .levels = R { 99, 78, 0, 0 }, .velocity = 4, .faster = 2, .above = 20 }, { .ratio = 0, .level = 74, .rates = R { 98, 55, 40, 80 }, .levels = R { 99, 70, 0, 0 }, .velocity = 3 },
               { .level = 90, .rates = R { 97, 48, 34, 82 }, .levels = R { 99, 78, 0, 0 }, .velocity = 1, .detune = 3, .faster = 3 }, { .ratio = 5, .level = 74, .rates = R { 98, 52, 34, 80 }, .levels = R { 99, 72, 0, 0 }, .velocity = 5, .faster = 2, .above = 24 }, { .level = 72, .rates = R { 98, 60, 40, 80 }, .levels = R { 99, 66, 0, 0 }, .velocity = 3 } });
        add ("GRAND ISH", { .algorithm = 3, .feedback = 4 },
             { Op { .level = 89, .rates = R { 97, 34, 24, 64 }, .levels = R { 99, 80, 0, 0 }, .velocity = 2, .faster = 3 }, { .ratio = 3, .level = 68, .rates = R { 97, 44, 26, 62 }, .levels = R { 99, 66, 0, 0 }, .velocity = 5, .faster = 2, .above = 30 }, { .level = 66, .rates = R { 97, 40, 26, 62 }, .levels = R { 99, 70, 0, 0 }, .velocity = 4 },
               { .level = 87, .rates = R { 97, 36, 25, 64 }, .levels = R { 99, 78, 0, 0 }, .velocity = 2, .detune = 2, .faster = 3 }, { .level = 78, .rates = R { 97, 38, 25, 62 }, .levels = R { 99, 76, 0, 0 }, .velocity = 4, .detune = -2, .faster = 2, .above = 26 }, { .ratio = 5, .level = 60, .rates = R { 98, 58, 36, 62 }, .levels = R { 99, 50, 0, 0 }, .velocity = 5 } });
        // ---- Bells and struck things: ratios that are not whole
        add ("BIG BELL", { .algorithm = 5, .feedback = 4 },
             { Op { .level = 90, .rates = R { 96, 28, 20, 30 }, .levels = R { 99, 80, 0, 0 }, .velocity = 2 }, { .ratio = 3, .hundredths = 50, .level = 78, .rates = R { 96, 30, 18, 30 }, .levels = R { 99, 76, 0, 0 }, .velocity = 3 },
               { .level = 86, .rates = R { 96, 26, 20, 30 }, .levels = R { 99, 80, 0, 0 }, .velocity = 2, .detune = 5 }, { .ratio = 2, .hundredths = 76, .level = 74, .rates = R { 96, 30, 20, 30 }, .levels = R { 99, 74, 0, 0 }, .velocity = 3 },
               { .ratio = 2, .level = 76, .rates = R { 97, 40, 26, 34 }, .levels = R { 99, 66, 0, 0 }, .velocity = 3 }, { .ratio = 5, .hundredths = 40, .level = 70, .rates = R { 97, 44, 26, 34 }, .levels = R { 99, 60, 0, 0 }, .velocity = 4 } });
        add ("GLASS TAP", { .algorithm = 5, .feedback = 2 },
             { Op { .level = 90, .rates = R { 97, 42, 32, 44 }, .levels = R { 99, 74, 0, 0 }, .velocity = 2, .faster = 2 }, { .ratio = 7, .level = 58, .rates = R { 98, 55, 36, 46 }, .levels = R { 99, 50, 0, 0 }, .velocity = 5 },
               { .ratio = 2, .level = 82, .rates = R { 97, 46, 34, 44 }, .levels = R { 99, 68, 0, 0 }, .velocity = 2, .detune = 3, .faster = 2 }, { .ratio = 6, .hundredths = 21, .level = 56, .rates = R { 98, 58, 36, 46 }, .levels = R { 99, 50, 0, 0 }, .velocity = 5 },
               { .ratio = 4, .level = 72, .rates = R { 98, 56, 40, 48 }, .levels = R { 99, 58, 0, 0 }, .velocity = 4 }, { .ratio = 11, .level = 50, .rates = R { 98, 62, 40, 48 }, .levels = R { 99, 40, 0, 0 }, .velocity = 5 } });
        add ("WOOD BARS", { .algorithm = 7, .feedback = 0 },
             { Op { .level = 98, .rates = R { 98, 58, 44, 60 }, .levels = R { 99, 74, 0, 0 }, .velocity = 2, .faster = 3 }, { .ratio = 4, .level = 62, .rates = R { 99, 72, 50, 66 }, .levels = R { 99, 40, 0, 0 }, .velocity = 5, .faster = 2 },
               { .ratio = 3, .level = 78, .rates = R { 99, 74, 56, 66 }, .levels = R { 99, 50, 0, 0 }, .velocity = 4, .faster = 3 }, { .ratio = 9, .level = 60, .rates = R { 99, 78, 60, 66 }, .levels = R { 99, 30, 0, 0 }, .velocity = 5 }, { .ratio = 1, .level = 50, .rates = R { 99, 80, 60, 66 }, .levels = R { 99, 20, 0, 0 } }, {} });
        add ("THUMB BOX", { .algorithm = 5, .feedback = 3 },
             { Op { .level = 94, .rates = R { 98, 50, 38, 56 }, .levels = R { 99, 74, 0, 0 }, .velocity = 2, .faster = 2 }, { .ratio = 5, .hundredths = 8, .level = 62, .rates = R { 99, 66, 45, 56 }, .levels = R { 99, 45, 0, 0 }, .velocity = 5 },
               { .ratio = 3, .hundredths = 2, .level = 70, .rates = R { 98, 60, 45, 56 }, .levels = R { 99, 56, 0, 0 }, .velocity = 3 }, { .ratio = 8, .level = 56, .rates = R { 99, 72, 50, 56 }, .levels = R { 99, 36, 0, 0 }, .velocity = 5 }, {}, {} });
        // ---- Basses
        add ("SOLID BASS", { .algorithm = 16, .feedback = 7, .octaves = -1 },
             { Op { .level = 95, .rates = R { 97, 42, 30, 80 }, .levels = R { 99, 88, 60, 0 }, .velocity = 1 }, { .level = 78, .rates = R { 98, 55, 30, 78 }, .levels = R { 99, 74, 40, 0 }, .velocity = 4 },
               { .ratio = 2, .level = 72, .rates = R { 98, 60, 35, 78 }, .levels = R { 99, 66, 30, 0 }, .velocity = 4 }, { .level = 60, .rates = R { 98, 62, 35, 78 }, .levels = R { 99, 60, 20, 0 } }, { .ratio = 0, .level = 72, .rates = R { 98, 48, 30, 78 }, .levels = R { 99, 78, 50, 0 }, .velocity = 2 }, { .ratio = 7, .level = 52, .rates = R { 99, 75, 50, 78 }, .levels = R { 99, 30, 0, 0 }, .velocity = 4 } });
        add ("SLAP TOP", { .algorithm = 5, .feedback = 6, .octaves = -1 },
             { Op { .level = 95, .rates = R { 98, 40, 28, 80 }, .levels = R { 99, 86, 40, 0 }, .velocity = 1 }, { .level = 76, .rates = R { 99, 52, 32, 80 }, .levels = R { 99, 72, 30, 0 }, .velocity = 5 },
               { .ratio = 2, .level = 82, .rates = R { 99, 62, 40, 80 }, .levels = R { 99, 60, 0, 0 }, .velocity = 4 }, { .ratio = 5, .level = 76, .rates = R { 99, 64, 42, 80 }, .levels = R { 99, 56, 0, 0 }, .velocity = 5 },
               { .ratio = 0, .level = 86, .rates = R { 97, 42, 30, 80 }, .levels = R { 99, 84, 40, 0 } }, { .ratio = 9, .level = 60, .rates = R { 99, 78, 55, 80 }, .levels = R { 99, 25, 0, 0 }, .velocity = 6 } });
        add ("LATE NIGHT", { .algorithm = 1, .feedback = 2, .octaves = -1 },
             { Op { .level = 97, .rates = R { 95, 40, 26, 76 }, .levels = R { 99, 90, 70, 0 }, .velocity = 1 }, { .level = 66, .rates = R { 96, 45, 28, 76 }, .levels = R { 99, 72, 40, 0 }, .velocity = 3 },
               { .ratio = 0, .level = 84, .rates = R { 90, 40, 26, 76 }, .levels = R { 99, 92, 80, 0 } }, { .level = 50, .rates = R { 95, 50, 30, 76 }, .levels = R { 99, 60, 30, 0 } }, {}, {} });
        add ("WIRED BASS", { .algorithm = 17, .feedback = 7, .octaves = -1 },
             { Op { .level = 96, .rates = R { 99, 50, 30, 85 }, .levels = R { 99, 90, 75, 0 } }, { .level = 80, .rates = R { 99, 56, 35, 85 }, .levels = R { 99, 76, 55, 0 }, .velocity = 4 }, { .level = 74, .rates = R { 99, 62, 38, 85 }, .levels = R { 99, 62, 40, 0 }, .velocity = 4, .detune = 4 },
               { .ratio = 3, .level = 66, .rates = R { 99, 66, 40, 85 }, .levels = R { 99, 50, 25, 0 } }, { .ratio = 0, .level = 74, .rates = R { 99, 50, 30, 85 }, .levels = R { 99, 80, 60, 0 }, .detune = -4 }, { .ratio = 2, .level = 60, .rates = R { 99, 60, 35, 85 }, .levels = R { 99, 60, 30, 0 } } });
        // ---- Brass, wind and strings: the brightness comes after the sound
        add ("BRASS ROW", { .algorithm = 22, .feedback = 6, .lfoSpeed = 34, .lfoDelay = 45, .vibrato = 6 },
             { Op { .level = 86, .rates = R { 72, 60, 40, 66 }, .levels = R { 99, 92, 88, 0 }, .velocity = 1 }, { .level = 74, .rates = R { 60, 45, 30, 66 }, .levels = R { 92, 86, 78, 0 }, .velocity = 4, .above = 14 },
               { .level = 81, .rates = R { 70, 60, 40, 66 }, .levels = R { 99, 92, 88, 0 }, .velocity = 1, .detune = -4 }, { .level = 84, .rates = R { 70, 60, 40, 66 }, .levels = R { 99, 92, 88, 0 }, .velocity = 1, .detune = 4 }, { .level = 84, .rates = R { 72, 60, 40, 66 }, .levels = R { 99, 90, 86, 0 }, .velocity = 1, .detune = 2 },
               { .level = 76, .rates = R { 58, 42, 30, 66 }, .levels = R { 94, 88, 80, 0 }, .velocity = 4, .above = 14 } });
        add ("SOFT HORN", { .algorithm = 18, .feedback = 4, .lfoSpeed = 32, .lfoDelay = 55, .vibrato = 5 },
             { Op { .level = 96, .rates = R { 58, 50, 40, 60 }, .levels = R { 99, 95, 92, 0 }, .velocity = 1 }, { .level = 60, .rates = R { 52, 40, 30, 60 }, .levels = R { 90, 82, 76, 0 }, .velocity = 4 }, { .level = 66, .rates = R { 48, 40, 30, 60 }, .levels = R { 90, 80, 72, 0 }, .velocity = 3, .above = 16 },
               { .ratio = 3, .level = 44, .rates = R { 60, 45, 30, 60 }, .levels = R { 90, 60, 50, 0 } }, {}, {} });
        add ("AIR FLUTE", { .algorithm = 16, .feedback = 7, .lfoSpeed = 38, .lfoDelay = 40, .vibrato = 7, .tremolo = 8 },
             { Op { .level = 96, .rates = R { 64, 50, 40, 66 }, .levels = R { 99, 94, 92, 0 }, .velocity = 1, .sway = 1 }, { .level = 48, .rates = R { 60, 45, 30, 66 }, .levels = R { 95, 80, 75, 0 }, .velocity = 4 },
               { .ratio = 2, .level = 40, .rates = R { 66, 45, 30, 66 }, .levels = R { 95, 70, 62, 0 } }, {}, { .ratio = 3, .level = 46, .rates = R { 78, 62, 40, 70 }, .levels = R { 99, 50, 38, 0 } }, { .ratio = 13, .hundredths = 37, .level = 86, .rates = R { 80, 62, 40, 70 }, .levels = R { 99, 74, 66, 0 } } });
        add ("REED PIPE", { .algorithm = 14, .feedback = 3, .lfoSpeed = 36, .lfoDelay = 50, .vibrato = 5 },
             { Op { .level = 93, .rates = R { 68, 50, 40, 70 }, .levels = R { 99, 95, 93, 0 }, .velocity = 1 }, { .ratio = 2, .level = 72, .rates = R { 62, 45, 30, 70 }, .levels = R { 95, 88, 84, 0 }, .velocity = 3, .above = 18 },
               { .ratio = 3, .level = 64, .rates = R { 68, 50, 40, 70 }, .levels = R { 99, 88, 84, 0 } }, { .ratio = 2, .level = 54, .rates = R { 60, 45, 30, 70 }, .levels = R { 95, 80, 76, 0 } }, {}, {} });
        add ("STRING BED", { .algorithm = 2, .feedback = 6, .lfoSpeed = 33, .lfoDelay = 30, .vibrato = 5 },
             { Op { .level = 88, .rates = R { 46, 40, 35, 42 }, .levels = R { 99, 96, 94, 0 }, .detune = -4 }, { .level = 74, .rates = R { 44, 35, 30, 42 }, .levels = R { 95, 88, 84, 0 }, .velocity = 2, .detune = 3, .above = 22 },
               { .level = 88, .rates = R { 44, 40, 35, 42 }, .levels = R { 99, 96, 94, 0 }, .detune = 5 }, { .ratio = 2, .level = 66, .rates = R { 42, 35, 30, 42 }, .levels = R { 95, 86, 82, 0 }, .velocity = 2, .above = 22 }, { .ratio = 3, .level = 50, .rates = R { 45, 35, 30, 42 }, .levels = R { 95, 80, 76, 0 } }, { .level = 50, .rates = R { 45, 35, 30, 42 }, .levels = R { 95, 80, 76, 0 } } });
        add ("COLD WIND", { .algorithm = 30, .feedback = 6, .lfoSpeed = 14, .vibrato = 3, .tremolo = 40 },
             { Op { .level = 86, .rates = R { 38, 30, 30, 30 }, .levels = R { 99, 95, 95, 0 }, .detune = -5, .sway = 1 }, { .level = 84, .rates = R { 36, 30, 30, 30 }, .levels = R { 99, 95, 95, 0 }, .detune = 5 },
               { .ratio = 2, .level = 80, .rates = R { 30, 30, 30, 30 }, .levels = R { 99, 90, 90, 0 }, .sway = 2 }, { .ratio = 3, .level = 62, .rates = R { 26, 24, 24, 30 }, .levels = R { 99, 80, 84, 0 } }, { .ratio = 7, .level = 56, .rates = R { 28, 24, 24, 30 }, .levels = R { 99, 70, 80, 0 } }, { .ratio = 0, .level = 82, .rates = R { 38, 30, 30, 30 }, .levels = R { 99, 95, 95, 0 } } });
        // ---- Organs
        add ("DRAWBARS", { .algorithm = 32, .feedback = 2, .lfoSpeed = 45, .vibrato = 4 },
             { Op { .ratio = 0, .level = 86, .rates = R { 97, 99, 99, 90 } }, { .level = 86, .rates = R { 97, 99, 99, 90 } }, { .ratio = 1, .hundredths = 50, .level = 80, .rates = R { 97, 99, 99, 90 } }, { .ratio = 2, .level = 76, .rates = R { 97, 99, 99, 90 } }, { .ratio = 4, .level = 68, .rates = R { 97, 99, 99, 90 } },
               { .ratio = 3, .level = 74, .rates = R { 99, 62, 50, 90 }, .levels = R { 99, 30, 0, 0 } } });
        add ("CHURCH", { .algorithm = 32, .feedback = 5 },
             { Op { .level = 82, .rates = R { 64, 99, 99, 52 }, .detune = -2 }, { .ratio = 2, .level = 78, .rates = R { 66, 99, 99, 52 }, .detune = 2 }, { .ratio = 4, .level = 70, .rates = R { 68, 99, 99, 54 } }, { .ratio = 6, .level = 60, .rates = R { 70, 99, 99, 55 } }, { .ratio = 0, .level = 82, .rates = R { 60, 99, 99, 50 } }, { .ratio = 8, .level = 58, .rates = R { 70, 99, 99, 56 } } });
        add ("CLUB ORGAN", { .algorithm = 5, .feedback = 3 },
             { Op { .level = 95, .rates = R { 99, 60, 40, 86 }, .levels = R { 99, 88, 76, 0 }, .velocity = 1 }, { .ratio = 2, .level = 70, .rates = R { 99, 65, 45, 86 }, .levels = R { 99, 74, 60, 0 }, .velocity = 3 },
               { .ratio = 3, .level = 78, .rates = R { 99, 66, 45, 86 }, .levels = R { 99, 72, 55, 0 } }, { .ratio = 3, .level = 56, .rates = R { 99, 70, 45, 86 }, .levels = R { 99, 60, 40, 0 } }, { .ratio = 0, .level = 82, .rates = R { 99, 60, 40, 86 }, .levels = R { 99, 88, 76, 0 } }, { .ratio = 1, .level = 50, .rates = R { 99, 70, 45, 86 }, .levels = R { 99, 60, 40, 0 } } });
        // ---- For dancing to
        add ("CHORD HIT", { .algorithm = 22, .feedback = 7 },
             { Op { .level = 90, .rates = R { 99, 52, 40, 70 }, .levels = R { 99, 78, 0, 0 }, .velocity = 1 }, { .level = 80, .rates = R { 99, 56, 40, 70 }, .levels = R { 99, 66, 0, 0 }, .velocity = 4 }, { .level = 86, .rates = R { 99, 52, 40, 70 }, .levels = R { 99, 78, 0, 0 }, .detune = 5 },
               { .ratio = 2, .level = 82, .rates = R { 99, 54, 40, 70 }, .levels = R { 99, 74, 0, 0 }, .detune = -5 }, { .ratio = 0, .level = 84, .rates = R { 99, 52, 40, 70 }, .levels = R { 99, 78, 0, 0 } }, { .level = 80, .rates = R { 99, 55, 40, 70 }, .levels = R { 99, 68, 0, 0 }, .velocity = 4 } });
        add ("BLEEPER", { .algorithm = 1, .feedback = 0 },
             { Op { .level = 97, .rates = R { 99, 65, 50, 80 }, .levels = R { 99, 90, 0, 0 } }, { .level = 30, .rates = R { 99, 70, 50, 80 }, .levels = R { 99, 50, 0, 0 }, .velocity = 5 }, {}, {}, {}, {} });
        add ("SAW STACK", { .algorithm = 1, .feedback = 7 },
             { Op { .level = 90, .rates = R { 90, 50, 40, 64 }, .levels = R { 99, 96, 94, 0 }, .detune = -6 }, { .level = 80, .rates = R { 90, 50, 40, 64 }, .levels = R { 99, 92, 90, 0 }, .velocity = 2 }, { .level = 90, .rates = R { 90, 50, 40, 64 }, .levels = R { 99, 96, 94, 0 }, .detune = 6 },
               { .level = 76, .rates = R { 90, 50, 40, 64 }, .levels = R { 99, 92, 90, 0 }, .velocity = 2 }, { .level = 58, .rates = R { 90, 50, 40, 64 }, .levels = R { 99, 88, 84, 0 } }, { .level = 70, .rates = R { 90, 50, 40, 64 }, .levels = R { 99, 92, 88, 0 } } });
        add ("SQUARE UP", { .algorithm = 1, .feedback = 0 },
             { Op { .level = 95, .rates = R { 97, 50, 40, 74 }, .levels = R { 99, 94, 90, 0 } }, { .ratio = 2, .level = 76, .rates = R { 97, 50, 40, 74 }, .levels = R { 99, 90, 84, 0 }, .velocity = 4 }, {}, {}, {}, {} });
        add ("METAL PLK", { .algorithm = 8, .feedback = 6 },
             { Op { .level = 93, .rates = R { 99, 55, 38, 66 }, .levels = R { 99, 70, 0, 0 }, .velocity = 1, .faster = 2 }, { .ratio = 3, .level = 72, .rates = R { 99, 62, 40, 66 }, .levels = R { 99, 56, 0, 0 }, .velocity = 5 },
               { .level = 86, .rates = R { 99, 58, 40, 66 }, .levels = R { 99, 68, 0, 0 }, .detune = 4, .faster = 2 }, { .level = 74, .rates = R { 99, 64, 40, 66 }, .levels = R { 99, 56, 0, 0 }, .velocity = 4 }, { .ratio = 6, .hundredths = 27, .level = 64, .rates = R { 99, 70, 44, 66 }, .levels = R { 99, 40, 0, 0 }, .velocity = 5 }, { .ratio = 2, .level = 60, .rates = R { 99, 70, 44, 66 }, .levels = R { 99, 40, 0, 0 } } });
        add ("SLOW GLOW", { .algorithm = 6, .feedback = 5, .lfoSpeed = 20, .vibrato = 2 },
             { Op { .level = 90, .rates = R { 42, 30, 25, 34 }, .levels = R { 99, 94, 92, 0 }, .detune = -3 }, { .level = 72, .rates = R { 24, 20, 20, 30 }, .levels = R { 99, 60, 74, 0 }, .velocity = 2 }, { .level = 88, .rates = R { 40, 30, 25, 34 }, .levels = R { 99, 94, 92, 0 }, .detune = 3 },
               { .ratio = 3, .level = 64, .rates = R { 20, 18, 18, 30 }, .levels = R { 99, 50, 66, 0 } }, { .ratio = 2, .level = 78, .rates = R { 36, 30, 25, 34 }, .levels = R { 99, 90, 88, 0 } }, { .ratio = 5, .level = 56, .rates = R { 18, 18, 18, 30 }, .levels = R { 99, 40, 60, 0 } } });
        add ("TALK BACK", { .algorithm = 4, .feedback = 7, .lfoSpeed = 48, .lfoWave = 0 },
             { Op { .level = 94, .rates = R { 95, 50, 40, 74 }, .levels = R { 99, 95, 92, 0 } }, { .level = 80, .rates = R { 45, 40, 40, 74 }, .levels = R { 95, 60, 72, 0 }, .velocity = 3 }, { .ratio = 3, .level = 60, .rates = R { 50, 44, 40, 74 }, .levels = R { 99, 40, 60, 0 } }, { .level = 86, .rates = R { 95, 50, 40, 74 }, .levels = R { 99, 95, 92, 0 }, .detune = 4 },
               { .ratio = 2, .level = 74, .rates = R { 40, 38, 40, 74 }, .levels = R { 99, 50, 66, 0 } }, { .level = 56, .rates = R { 95, 50, 40, 74 }, .levels = R { 99, 80, 76, 0 } } });
        // ---- Drums and noises
        add ("FM KICK", { .algorithm = 1, .feedback = 0, .octaves = -1, .pitchRates = { 99, 82, 70, 99 }, .pitchLevels = { 99, 56, 50, 50 } },
             { Op { .level = 99, .rates = R { 99, 62, 50, 70 }, .levels = R { 99, 80, 0, 0 } }, { .level = 60, .rates = R { 99, 82, 60, 70 }, .levels = R { 99, 30, 0, 0 }, .velocity = 5 }, {}, {}, {}, {} });
        add ("FM SNARE", { .algorithm = 1, .feedback = 7, .pitchRates = { 99, 84, 70, 99 }, .pitchLevels = { 75, 52, 50, 50 } },
             { Op { .level = 92, .rates = R { 99, 72, 60, 72 }, .levels = R { 99, 50, 0, 0 } }, { .ratio = 1, .hundredths = 57, .level = 70, .rates = R { 99, 78, 60, 72 }, .levels = R { 99, 40, 0, 0 } },
               { .ratio = 3, .hundredths = 21, .level = 88, .rates = R { 99, 66, 54, 70 }, .levels = R { 99, 58, 0, 0 }, .velocity = 2 }, { .ratio = 11, .hundredths = 73, .level = 90, .rates = R { 99, 60, 50, 70 }, .levels = R { 99, 80, 0, 0 } }, { .ratio = 17, .hundredths = 41, .level = 90, .rates = R { 99, 60, 50, 70 }, .levels = R { 99, 80, 0, 0 } }, { .ratio = 7, .hundredths = 91, .level = 90, .rates = R { 99, 60, 50, 70 }, .levels = R { 99, 80, 0, 0 } } });
        add ("TIN CAN", { .algorithm = 5, .feedback = 7 },
             { Op { .ratio = 2, .hundredths = 41, .level = 92, .rates = R { 99, 64, 50, 66 }, .levels = R { 99, 60, 0, 0 }, .velocity = 2 }, { .ratio = 3, .hundredths = 73, .level = 86, .rates = R { 99, 60, 46, 66 }, .levels = R { 99, 66, 0, 0 } }, { .ratio = 5, .hundredths = 19, .level = 84, .rates = R { 99, 70, 54, 66 }, .levels = R { 99, 50, 0, 0 }, .velocity = 2 },
               { .ratio = 1, .hundredths = 41, .level = 78, .rates = R { 99, 64, 50, 66 }, .levels = R { 99, 60, 0, 0 } }, { .level = 80, .rates = R { 99, 58, 46, 66 }, .levels = R { 99, 60, 0, 0 } }, { .ratio = 9, .hundredths = 31, .level = 76, .rates = R { 99, 76, 54, 66 }, .levels = R { 99, 36, 0, 0 } } });
        add ("LASER", { .algorithm = 1, .feedback = 5, .pitchRates = { 99, 58, 50, 99 }, .pitchLevels = { 99, 20, 20, 50 } },
             { Op { .level = 90, .rates = R { 99, 56, 44, 66 }, .levels = R { 99, 74, 0, 0 } }, { .ratio = 2, .level = 72, .rates = R { 99, 56, 44, 66 }, .levels = R { 99, 60, 0, 0 } }, { .ratio = 3, .level = 78, .rates = R { 99, 60, 44, 66 }, .levels = R { 99, 64, 0, 0 }, .detune = 5 }, { .ratio = 1, .level = 70, .rates = R { 99, 60, 44, 66 }, .levels = R { 99, 60, 0, 0 } }, {}, {} });

        // The other places are free, each one sine wave to begin from.
        v.resize ((size_t) ProgramBank::size, plainProgram());
        return v;
    }();
    return all;
}
} // namespace omega::volcafm
