#include "UI/VolcaModularPrint.h"

#include <UI/PanelArt.h>

namespace omega::volcamodular
{
using namespace omega::ui;

namespace
{
const juce::Colour ink (0xff232f46), paper (0xffe4e5e6), faint (0xffb9bbbe), glowRed (0xffff3a30);
constexpr float name = 17.0f, small = 12.5f;

enum class Sign { gate, trigger, pitch, wave, steps, glide };

// The small drawings that say what a pin carries, in the panel's own pixels.
void drawSign (juce::Graphics& g, Sign sign, juce::Point<float> c, juce::Colour colour)
{
    juce::Path p;
    const auto through = [&] (std::initializer_list<juce::Point<float>> points)
    {
        bool isFirst = true;
        for (const auto q : points)
        {
            isFirst ? p.startNewSubPath (c + q) : p.lineTo (c + q);
            isFirst = false;
        }
    };
    switch (sign)
    {
        case Sign::gate:    through ({ { -7, 4 }, { -4, 4 }, { -4, -4 }, { 4, -4 }, { 4, 4 }, { 7, 4 } }); break;
        case Sign::trigger: through ({ { -7, 4 }, { -2, 4 }, { -2, -4 }, { 1, -4 }, { 1, 4 }, { 7, 4 } }); break;
        case Sign::wave:    through ({ { -7, 2 }, { -3, -4 }, { 3, 4 }, { 7, -2 } }); break;
        case Sign::steps:   through ({ { -7, 3 }, { -7, -1 }, { -3, -1 }, { -3, -5 }, { 0, -5 }, { 0, 4 }, { 4, 4 }, { 4, -4 }, { 7, -4 }, { 7, 1 } }); break;
        case Sign::glide:
            p.startNewSubPath (c.translated (-7, 3));
            p.cubicTo (c.translated (-4, -9), c.translated (-3, -5), c.translated (-1, 2));
            p.cubicTo (c.translated (1, 8), c.translated (2, -8), c.translated (4, -4));
            p.lineTo (c.translated (7, 2));
            break;
        case Sign::pitch: // one key of a keyboard
            through ({ { -6, 4 }, { 6, 4 } });
            through ({ { 1.5f, 4 }, { 1.5f, -5 } });
            through ({ { -1.5f, 4 }, { -1.5f, 0 }, { 1.5f, 0 } });
            break;
    }
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (1.5f));
}
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, float size = name, juce::Colour c = ink, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };
    const auto sign = [&] (Sign s, float x, float y, juce::Colour c = paper) { drawSign (g, s, p.map.at (x, y), c); };
    const auto label = [&] (Sign s, float x, float y) { p.solid (x - 17, y - 11, x + 17, y + 11, 1.0f); sign (s, x, y); };
    const auto line = [&] (std::initializer_list<juce::Point<float>> points) { p.line (points, ink, 1.6f); };
    const auto normal = [&] (std::initializer_list<juce::Point<float>> points) { p.line (points, faint, 1.6f); }; // what is joined with no cable in

    // What is joined to what until a cable says otherwise
    normal ({ { 554, 136 }, { 554, 152 }, { 517, 152 }, { 517, 181 } });                                                      // GATE to the envelope
    normal ({ { 336, 222 }, { 467, 222 }, { 467, 594 }, { 814, 594 }, { 814, 186 }, { 826, 186 } });                          // CARRIER to the first gate
    normal ({ { 517, 566 }, { 517, 586 }, { 806, 586 }, { 806, 168 }, { 882, 168 }, { 882, 181 } });                          // the envelope to its level
    normal ({ { 942, 222 }, { 951, 222 }, { 951, 244 }, { 1195, 244 }, { 1195, 186 }, { 1290, 186 } });                       // both gates to the room
    normal ({ { 1107, 222 }, { 1116, 222 }, { 1116, 244 } });

    // The pins' frames: inputs on an outline, outputs on ink, a round corner where sound is meant to go
    constexpr float overX = 19.0f, overY = 26.0f;
    for (const auto& b : blocks)
    {
        // The block itself is on the face.
        const juce::Graphics::ScopedSaveState keep (g);
        g.excludeClipRegion (juce::Rectangle<float> ((float) b.across * pinCell + 2.0f, (float) b.down * pinCell + 2.0f).withCentre (p.map.at (b.x, b.y)).toNearestInt());
        const bool isColumn = b.across == 1;
        const float w = 0.5f * (float) (b.across - 1) * pinX + overX, h = 0.5f * (float) (b.down - 1) * pinY + overY;
        const float l = b.x - w, t = b.y - h, r = b.x + w, bottom = b.y + h;
        const auto dot = [&] (float x, float y, juce::Colour fill, bool outlined)
        {
            const auto c = p.map.at (x, y);
            p.dot (c, 13.0f, ink);
            if (outlined)
                p.dot (c, 11.4f, fill);
        };
        const bool soundIn = b.ids[0] == std::string_view ("lpg1") || b.ids[0] == std::string_view ("lpg2") || b.ids[0] == std::string_view ("space") || b.ids[0] == std::string_view ("sample");
        const bool soundOut = b.ids.back() == std::string_view ("carrier") || b.ids.back() == std::string_view ("lpg1Out") || b.ids.back() == std::string_view ("lpg2Out") || b.ids.back() == std::string_view ("spaceOut");
        if (soundIn)
            dot (l + 1, t + 1, paper, true);
        if (soundOut)
            dot (r - 1, bottom - 1, ink, false);
        if (b.ids[0] == std::string_view ("cvOut"))
            dot (l + 1, t + 1, ink, false);
        p.solid (l, t, r, bottom, 0.0f);
        if (b.inputs > 0)
        {
            const float to = isColumn || b.inputs == b.across ? r - 2 : b.x + ((float) b.inputs - 0.5f * (float) b.across) * pinX;
            p.solid (l + 2, t + 2.6f, to, bottom - 2.6f, 0.0f, paper);
            if (soundIn) // the corner opens into the frame
                p.dot (p.map.at (l + 1, t + 1), 11.4f, paper);
        }
    }

    // The top strip
    {
        juce::Path on;
        const auto c = p.map.at (125, 47);
        on.addCentredArc (c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        on.startNewSubPath (c.translated (0.0f, -8.5f));
        on.lineTo (c.translated (0.0f, -1.0f));
        g.setColour (ink);
        g.strokePath (on, juce::PathStrokeType (1.6f));
    }
    say ("DC 9V", 248, 47);
    say ("CLOCK", clockX, 47);
    say ("56", 349, 146, small);
    say ("240", 415, 146, small);
    line ({ { clockX, 141 }, { clockX, 188 }, { 470, 160 }, { 470, 128 } });
    p.solid (485, 52, 608, 75, 1.0f);
    say ("/4", 495, 63, 12.0f, paper);
    say ("/3", 520, 63, 12.0f, paper);
    say ("/2", 545, 63, 12.0f, paper);
    sign (Sign::gate, 570, 63);
    sign (Sign::pitch, 596, 63);
    say ("WOGGLE", 722, 46);
    label (Sign::trigger, 648, 126);
    p.solid (736, 65, 769, 143, 1.0f);
    sign (Sign::steps, 752, 85);
    sign (Sign::glide, 752, 122);
    say ("SPLIT", 911, 46);
    say ("CV-IN", 1092, 46);
    label (Sign::pitch, 997, 126);
    line ({ { 1055, socketY }, { 1094, socketY } });
    say ("IN", 1235, 46);
    say ("SYNC", 1284, 46);
    say ("OUT", 1334, 46);
    line ({ { 1247, 46 }, { 1262, 46 } });
    line ({ { 1306, 46 }, { 1318, 46 } });
    {
        const auto c = p.map.at (1432, 46);
        juce::Path band;
        band.addCentredArc (c.x, c.y + 1.0f, 7.5f, 8.0f, 0.0f, -1.7f, 1.7f, true);
        g.setColour (ink);
        g.strokePath (band, juce::PathStrokeType (1.6f));
        for (const float side : { -1.0f, 1.0f })
            g.fillRoundedRectangle (c.x + side * 6.5f - 1.8f, c.y + 1.0f, 3.6f, 7.5f, 1.5f);
    }
    for (const auto& [x, isOut] : { std::pair { 1134.0f, false }, { 1234.0f, false }, { 1333.0f, true }, { 1432.0f, true } }) // a ring for in, a disc for out
    {
        const auto c = p.map.at (x, socketY);
        p.dot (c, 30.0f, ink);
        if (! isOut)
            p.dot (c, 28.4f, paper);
    }

    // SOURCE
    say ("SOURCE", 248, 163);
    label (Sign::pitch, 190, 244);
    label (Sign::wave, 292, 243);
    line ({ { 210, 229 }, { 210, 262 }, { 187, 286 } });
    line ({ { 235, 229 }, { 235, 318 }, { 257, 352 }, { 252, 372 } });
    line ({ { 261, 229 }, { 261, 262 }, { 302, 290 } });
    {
        const auto c = p.map.at (ratioX, knobRow);
        static constexpr float angles[] = { -145, -101.5f, -72.5f, 0, 72.5f, 145 };
        static constexpr const char* words[] = { "1:4", "1:2", "1:1", "2:1", "3:1", "4:1" };
        static constexpr float places[][2] = { { -52, 41 }, { -58, 17 }, { -58, -10 }, { -17, -45 }, { 46, -10 }, { 50, 41 } };
        for (int i = 0; i < 6; ++i)
        {
            p.marks (c, angles[i], angles[i], 1, 24.0f, 29.0f, 1.6f);
            say (words[i], ratioX + places[i][0], knobRow + places[i][1], small);
        }
    }

    // The crests behind the knobs: broken up for MOD and FOLD, a hill for a cutoff or a level
    const auto crest = [&] (float x, float y, int kind)
    {
        const auto c = p.map.at (x, y);
        juce::Path hill;
        hill.startNewSubPath (c.translated (-31, 9));
        hill.cubicTo (c.translated (-38, -34), c.translated (6, -56), c.translated (44, -20));
        hill.cubicTo (c.translated (54, -10), c.translated (58, -2), c.translated (62, 9));
        hill.closeSubPath();
        hill.applyTransform (juce::AffineTransform::scale (0.86f, 0.8f, c.x, c.y));
        g.setColour (ink);
        g.fillPath (hill);
        g.saveState();
        g.reduceClipRegion (hill);
        g.setColour (paper);
        if (kind == 1)
            for (const float a : { -0.5f, -0.28f, -0.12f, 0.02f, 0.18f, 0.34f, 0.54f, 0.72f, 0.92f, 1.08f, 1.24f })
                g.drawLine (c.x + 24.0f * std::sin (a), c.y - 24.0f * std::cos (a), c.x + 66.0f * std::sin (a), c.y - 66.0f * std::cos (a), a < 0.0f || a > 0.8f ? 1.2f : 2.0f);
        else if (kind == 2)
            for (const float a : { -0.55f, 0.05f, 0.62f, 1.02f, 1.3f })
            {
                juce::Path bite;
                bite.addPieSegment (c.x - 70, c.y - 70, 140, 140, a - 0.075f, a + 0.075f, 0.42f);
                g.fillPath (bite);
            }
        else if (kind == 0)
        {
            juce::Path turned; // where a filter stops
            turned.startNewSubPath (c.translated (22, -30));
            turned.cubicTo (c.translated (40, -14), c.translated (38, -8), c.translated (20, -3));
            g.strokePath (turned, juce::PathStrokeType (1.6f));
        }
        g.restoreState();
        p.dot (c, 24.5f, paper);
    };
    crest (modX, knobRow, 1);
    crest (foldX, lowerRow, 2);
    crest (gateOneX, knobRow, 0);
    crest (gateTwoX, knobRow, 0);
    crest (volumeX, knobRow, 3);
    say ("RATIO", ratioX, 360);
    say ("MOD", modX, 360);
    say ("FOLD", foldX, 477);

    // FUNCTIONS
    say ("FUNCTIONS", 624, 161);
    label (Sign::gate, 512, 243);
    label (Sign::trigger, 677, 243);
    for (const float x : { holdX, riseX })
    {
        line ({ { x, 229 }, { x, 256 }, { x - 23, 266 }, { x - 14, 284 } });
        line ({ { x + 25, 229 }, { x + 25, 256 }, { x + 76, 290 }, { x + 62, 366 }, { x + 26, 398 } });
        for (const float y : { knobRow, lowerRow })
            for (const float a : { -145.0f, 0.0f, 145.0f })
                p.marks (p.map.at (x, y), a, a, 1, 24.0f, 30.0f, 1.6f);
        // What comes out
        p.solid (x - 42, 542, x + 42, 562, 1.0f);
        say ("+", x - pinX, 552, 14.0f, paper);
        p.line ({ { x - 6, 552 }, { x + 6, 552 } }, paper, 1.6f);
        sign (Sign::trigger, x + pinX, 552);
    }
    say ("ATTACK", holdX, 360);
    say ("RELEASE", holdX, 474);
    say ("SHAPE", riseX, 360);
    say ("TIME", riseX, 474);
    // The shapes beside the four knobs: what is on the left at one end of the knob, on the right at the other
    const auto shapeAt = [&] (float x, float y, std::initializer_list<juce::Point<float>> corners, int curved)
    {
        const auto c = p.map.at (x, y);
        juce::Path s;
        int i = 0;
        juce::Point<float> before;
        for (const auto q : corners)
        {
            if (i == 0)
                s.startNewSubPath (c + q);
            else if (i == curved)
                s.quadraticTo (c + juce::Point<float> (before.y > q.y ? before.x : q.x, before.y > q.y ? q.y : before.y) , c + q);
            else
                s.lineTo (c + q);
            before = q;
            ++i;
        }
        s.closeSubPath();
        g.setColour (ink);
        g.fillPath (s);
    };
    shapeAt (holdX - 46, knobRow, { { -6, 6 }, { -5, -6 }, { 6, -6 }, { 6, 6 } }, 9);
    shapeAt (holdX + 47, knobRow, { { -9, 6 }, { 2, -6 }, { 9, -6 }, { 9, 6 } }, 1);
    shapeAt (holdX - 46, lowerRow, { { -6, -6 }, { 3, -6 }, { 6, 6 }, { -6, 6 } }, 9);
    shapeAt (holdX + 47, lowerRow, { { -9, -6 }, { -1, -6 }, { 10, 6 }, { -9, 6 } }, 9);
    shapeAt (riseX - 48, knobRow, { { -9, 6 }, { -7, -7 }, { 9, 6 } }, 9);
    shapeAt (riseX + 48, knobRow, { { -9, 6 }, { 7, -7 }, { 9, 6 } }, 9);
    shapeAt (riseX - 45, lowerRow, { { -5, 6 }, { 0, -7 }, { 5, 6 } }, 9);
    shapeAt (riseX + 48, lowerRow, { { -10, 6 }, { -5, -4 }, { 0, -7 }, { 5, -4 }, { 10, 6 } }, 9);

    // DUAL LPG and the sums
    say ("DUAL LPG", 928, 157, 14.5f);
    say ("CUTOFF", gateOneX, 360);
    say ("CUTOFF", gateTwoX, 360);
    p.solid (888, 376, 911, 452, 1.0f);
    say ("a", 899.5f, 397, 15.0f, paper);
    say ("b", 899.5f, 432, 15.0f, paper);
    line ({ { 883, 468 }, { 902, 468 }, { 922, 484 }, { 943, 460 } });
    p.solid (990, 381, 1014, 404, 1.0f);
    say ("c", 1002, 391, 15.0f, paper);
    p.solid (1088, 377, 1168, 463, 1.0f);
    say ("a+bxc", 1128, 403, 14.5f, paper);
    say ("a-bxc", 1128, 437, 14.5f, paper);

    // SPACE OUT: the rings of a pebble dropped in water
    say ("SPACE OUT", 1376, 161, 16.0f);
    line ({ { 1340, 229 }, { 1340, 246 }, { 1352, 262 }, { 1322, 280 } });
    {
        const auto c = p.map.at (spaceX, knobRow);
        const auto pebble = [&] (float size, juce::Colour colour, float dx)
        {
            juce::Path s;
            for (int i = 0; i < 48; ++i)
            {
                const float a = juce::MathConstants<float>::twoPi * (float) i / 48.0f, r = size * (1.0f + 0.07f * std::sin (3.0f * a + 0.6f) + 0.04f * std::cos (2.0f * a));
                const auto q = c.translated (dx + r * std::sin (a), -r * std::cos (a));
                i == 0 ? s.startNewSubPath (q) : s.lineTo (q);
            }
            s.closeSubPath();
            g.setColour (colour);
            g.fillPath (s);
        };
        pebble (36.5f, ink, 2.5f);
        pebble (32.0f, paper, 1.5f);
        pebble (30.8f, ink, 1.5f);
        pebble (27.6f, paper, 0.8f);
        pebble (26.4f, ink, 0.8f);
        p.dot (c, 24.5f, paper);
    }
    say ("AMOUNT", spaceX, 378);
    p.solid (spaceX - 59, 392, spaceX + 59, 416, 1.0f);
    say ("MICROTUNE", spaceX, 404, 15.5f, paper);
    say ("VOLUME", volumeX, 360);

    p.say (title, 76, 527, 36.0f, Face::wide, ink, 1);
    say ("MICRO MODULAR SYNTHESIZER", 76, 566, small, ink, 1);
    for (const float x : { 1134.0f, 1234.0f, 1333.0f, 1432.0f })
        art::roundJack (g, p.map.at (x, socketY));
    p.mark (1478, 432);

    // The buttons, and what they do with FUNC, on the line that runs to it
    {
        const auto c = p.map.at (buttons[0], 496);
        juce::Path triangle;
        triangle.addTriangle (c.translated (-6.0f, -6.0f), c.translated (7.0f, 0.0f), c.translated (-6.0f, 6.0f));
        g.setColour (ink);
        g.fillPath (triangle);
        p.dot (p.map.at (buttons[1], 496), 6.0f, ink);
    }
    say ("MEMORY", buttons[2], 496);
    p.frame (buttons[3] - 41, 480, buttons[3] + 41, 505, 1.0f, ink, 1.6f);
    say ("FUNC", buttons[3], 492.5f);
    for (const float x : buttons)
    {
        art::glow (g, p.map.at (x, buttonY), 34.0f, glowRed.withAlpha (0.13f));
        p.frame (x - 43, buttonY - 28, x + 43, buttonY + 28, 4.0f, juce::Colour (0xffe9c9cc), 3.0f);
    }
    say ("ACT. STEP", buttons[0], 590);
    say ("STEP REC.", buttons[1], 590);
    say ("WRITE", buttons[2], 590);
    line ({ { buttons[0] + 47, 590 }, { buttons[1] - 48, 590 } });
    line ({ { buttons[1] + 48, 590 }, { buttons[2] - 32, 590 } });
    line ({ { buttons[2] + 32, 590 }, { buttons[3], 590 }, { buttons[3], 579 } });

    // What the keys do with FUNC, over the lamps, and the scales under them
    const juce::Colour light (0xffdfe3ee);
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    static constexpr const char* jobs[16] = { "", "", "EDIT", "CLEAR", "DOWN", "UP", "NOTE", "ACT. STEP", "", "LONG", "BOUNCE", "STOCH.", "ON/OFF", "CLEAR", "ACT. STEP", "ALL" };
    for (int i = 0; i < 16; ++i)
        say (jobs[i], x (i), 753, 13.0f, isWhiteKey (i) ? ink : light);
    say ("MICRO-", x (8), 740, 13.0f, light);
    say ("TUNING", x (8), 758, 13.0f, light);
    {
        const PanelPrinter q (g, picture, light);
        const auto group = [&] (const char* text, int from, int to) { q.heading (text, 0.5f * (x (from) + x (to)), 795, x (from) - 38, x (to) + 38, small, Face::narrowBold, 1.2f); };
        say ("SCALE", x (0), 795, small, light);
        say ("TONIC", x (1), 795, small, light);
        group ("MICROTUNING", 2, 3);
        group ("OCTAVE", 4, 5);
        group ("RANDOMIZE", 6, 8);
        say ("GATE", x (9), 795, small, light);
        group ("MODE", 10, 11);
        group ("MOTION", 12, 13);
        group ("CLEAR", 14, 15);
        static constexpr const char* scaleWords[] = { "CHROMA", "MAJOR", "minor", "HARM.m.", "MELO.m.", "DORIAN", "PHRYG.", "LYDIAN", "EXOTIC1", "EXOTIC2", "JAPANESE", "m.PENTA.", "M.PENTA.", "REVERSE" };
        for (int i = 0; i < 14; ++i)
            say (scaleWords[i], x (i + 2), 838, small, light);
        q.line ({ { x (0) - 32, 795 }, { x (0) - 44, 795 }, { x (0) - 44, 838 }, { x (2) - 34, 838 } }, light, 1.2f);
    }
    TouchKeyEditor::printPages (p, pages);
}
} // namespace omega::volcamodular
