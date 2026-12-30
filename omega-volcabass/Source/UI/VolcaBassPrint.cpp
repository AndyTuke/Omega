#include "UI/VolcaBassPrint.h"

#include <UI/PanelArt.h>

namespace omega::volcabass
{
using namespace omega::ui;

namespace
{
const juce::Colour ink (0xff1c1c1d), white (0xfff2f2f0), gold (0xffb59c62), black (0xff0c0c0d), light (0xffff5048);
constexpr float name = 15.5f, heading = 19.0f, small = 13.5f;
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, float size = name, juce::Colour c = ink, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };

    // The top strip
    {
        juce::Path on;
        const auto c = p.map.at (127, 50);
        on.addCentredArc (c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        on.startNewSubPath (c.translated (0.0f, -8.5f));
        on.lineTo (c.translated (0.0f, -1.0f));
        g.setColour (ink);
        g.strokePath (on, juce::PathStrokeType (1.6f));
    }
    say ("DC 9V", 248, 49);
    p.mark (192, 185);
    p.line ({ { 357, 41 }, { 357, 214 } }, ink, 1.4f);
    p.line ({ { 957, 41 }, { 957, 214 } }, ink, 1.4f);
    p.line ({ { 22, 225 }, { 1578, 225 } }, ink, 1.4f);
    say ("EG", 657, 50, heading);
    say ("TEMPO", top[0], 84);
    say ("ATTACK", top[1], 84);
    say ("DECAY/", top[2], 73);
    say ("RELEASE", top[2], 97);
    say ("CUTOFF", top[3], 73);
    say ("EG INT", top[3], 97);
    say ("MIDI IN", 1089, 48);
    say ("IN", 1234, 48);
    say ("SYNC", 1287, 48);
    say ("OUT", 1336, 48);
    p.line ({ { 1246, 48 }, { 1262, 48 } });
    p.line ({ { 1311, 48 }, { 1318, 48 } });
    say ("PHONES", 1433, 48);
    p.say (title, 1347, 180, 18.0f, Face::square, ink);

    // The knobs, with marks all round, and a light under the clear ones
    const auto ring = [&] (float x, float y, float inner, float outer) { p.marks (p.map.at (x, y), -145.0f, 145.0f, 11, inner, outer, 1.3f); };
    const auto clear = [&] (float x, float y)
    {
        art::glow (g, p.map.at (x, y), 28.0f, light.withAlpha (0.22f));
        ring (x, y, 25.0f, 30.0f);
    };
    for (const float x : top)
        clear (x, topY);
    for (int i = 4; i < 7; ++i)
        clear (columns[i], knobY);
    for (const float x : { octaveX, peakX, rateX, intX, volumeX })
        ring (x, knobY, 41.0f, 47.5f);
    ring (cutoffX, knobY, 62.0f, 69.0f);
    say ("VCF", 388, 251, heading);
    say ("LFO", 799, 251, heading);
    say ("VCO", 1181, 251, heading);
    say ("OCTAVE", octaveX, 283);
    say ("PEAK", peakX, 283);
    say ("CUTOFF", cutoffX, 261);
    say ("RATE", rateX, 283);
    say ("INT", intX, 283);
    say ("PITCH 1", columns[4], 283);
    say ("PITCH 2", columns[5], 283);
    say ("PITCH 3", columns[6], 283);
    say ("VOLUME", volumeX, 283);

    // The buttons, and what they do with FUNC, on the line that runs from it
    p.solid (1406, 478, 1534, 582, 5.0f, black);
    say ("FUNC", columns[7], 498, name, white);
    say ("MEMORY", columns[0], 498);
    say ("STEP MODE", columns[1], 498);
    {
        const auto c = p.map.at (columns[2], 497);
        juce::Path triangle;
        triangle.addTriangle (c.translated (-6.5f, -6.5f), c.translated (7.5f, 0.0f), c.translated (-6.5f, 6.5f));
        g.setColour (ink);
        g.fillPath (triangle);
        p.dot (p.map.at (columns[3], 497), 6.0f, ink);
    }
    say ("VCO1", columns[4], 498);
    say ("VCO2", columns[5], 498);
    say ("VCO3", columns[6], 498);
    static constexpr const char* second[7] = { "WRITE", "SLIDE EDIT", "ACTIVE STEP", "STEP REC", "MUTE", "MUTE", "MUTE" };
    static constexpr float half[7] = { 30, 48, 54, 42, 26, 26, 26 };
    for (int i = 0; i < 7; ++i)
    {
        say (second[i], columns[i], 596, small);
        p.line ({ { columns[i] + half[i], 595 }, { i < 6 ? columns[i + 1] - half[i + 1] : columns[7], 595 } }, ink, 1.2f);
    }
    p.line ({ { columns[7], 595 }, { columns[7], 582 } }, ink, 1.2f);

    // The keys, a bar over every four, and what they do with FUNC under them
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    for (int i = 0; i < 4; ++i)
        p.solid (x (4 * i) - 35, 658, x (4 * i + 3) + 35, 662, 0.0f, gold);
    const PanelPrinter golden (g, picture, gold);
    const auto over = [&] (const char* text, int first, int last) { golden.heading (text, 0.5f * (x (first) + x (last)), 814, x (first) - 35, x (last) + 35, small, Face::narrowBold, 1.2f); };
    over ("VCO GROUP", 0, 2);
    over ("LFO TARGET", 3, 5);
    over ("VCO WAVE", 7, 9);
    over ("CLEAR", 12, 15);
    say ("LFO WAVE", x (6), 814, small, gold);
    say ("SUSTAIN", x (10), 814, small, gold);
    say ("AMP", x (11), 814, small, gold);
    static constexpr const char* jobs[16] = { "", "", "", "AMP", "PITCH", "CUTOFF", "", "", "", "", "ON", "EG ON", "SLIDE", "ACT.STEP", "PART", "ALL" };
    for (int i = 0; i < 16; ++i)
        say (jobs[i], x (i), 834, small, gold);
    // The three oscillators as blocks, those that go together in one
    for (int i = 0; i < 3; ++i)
    {
        static constexpr float edges[3][4] = { { -35, -12, 12, 35 }, { -35, 12, 12, 35 }, { -35, 35, 35, 35 } };
        for (int b = 0; b < 3; ++b)
            if (edges[i][b + 1] - edges[i][b] > 1.0f)
                p.solid (x (i) + edges[i][b] + 1, 828, x (i) + edges[i][b + 1] - 1, 840, 0.0f, gold);
    }
    // Which wave each of the two is: the first with the lamp dark, in a filled box
    const auto wave = [&] (float cx, bool isSquare, bool isTriangle, juce::Colour c)
    {
        const auto at = p.map.at (cx, 834);
        juce::Path w;
        w.startNewSubPath (at.translated (-10.0f, isTriangle ? 0.0f : 4.0f));
        if (isSquare)
        {
            w.lineTo (at.translated (-7.0f, 4.0f));
            w.lineTo (at.translated (-7.0f, -4.0f));
            w.lineTo (at.translated (0.0f, -4.0f));
            w.lineTo (at.translated (0.0f, 4.0f));
            w.lineTo (at.translated (7.0f, 4.0f));
            w.lineTo (at.translated (7.0f, -4.0f));
            w.lineTo (at.translated (10.0f, -4.0f));
        }
        else if (isTriangle)
        {
            w.lineTo (at.translated (-5.0f, -4.0f));
            w.lineTo (at.translated (5.0f, 4.0f));
            w.lineTo (at.translated (10.0f, 0.0f));
        }
        else
        {
            w.lineTo (at.translated (-7.0f, 4.0f));
            w.lineTo (at.translated (-7.0f, -4.0f));
            w.lineTo (at.translated (7.0f, 4.0f));
            w.lineTo (at.translated (7.0f, -4.0f));
            w.lineTo (at.translated (10.0f, -4.0f));
        }
        g.setColour (c);
        g.strokePath (w, juce::PathStrokeType (1.3f));
    };
    for (const int key : { 6, 7, 8, 9 })
    {
        p.solid (x (key) - 35, 826, x (key) + 1, 842, 0.0f, gold);
        wave (x (key) - 17, false, key == 6, black);
        wave (x (key) + 19, true, false, gold);
    }

    TouchKeyEditor::printPages (p, pages);
}
} // namespace omega::volcabass
