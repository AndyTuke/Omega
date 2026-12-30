#include "UI/VolcaKickPrint.h"

#include <UI/PanelArt.h>

namespace omega::volcakick
{
using namespace omega::ui;

namespace
{
const juce::Colour ink (0xfff4f5f5), dark (0xff121213), glowRed (0xffff3a30);
constexpr float name = 16.0f, small = 13.0f, big = 19.0f;
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, float size = name, juce::Colour c = ink, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };
    const auto boxed = [&] (const char* text, float x, float y, float halfWidth) // dark on a white block: what FUNC turns something into
    {
        p.solid (x - halfWidth, y - 12, x + halfWidth, y + 12, 3.0f, ink);
        say (text, x, y, 14.5f, dark);
    };

    // The top strip
    {
        juce::Path on;
        const auto c = p.map.at (127, 48);
        on.addCentredArc (c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        on.startNewSubPath (c.translated (0.0f, -8.5f));
        on.lineTo (c.translated (0.0f, -1.0f));
        g.setColour (ink);
        g.strokePath (on, juce::PathStrokeType (1.6f));
    }
    say ("DC 9V", 247, 48);
    say ("PULSE", 512, 62);
    say ("COLOUR", colourX, 92);
    say ("LEVEL", pulseX, 92);
    p.line ({ { 657, 82 }, { 657, 202 } }, ink, 1.5f);
    say ("AMP", 802, 62);
    say ("ATTACK", attackX, 92);
    say ("DECAY", decayX, 92);
    say ("MIDI IN", 1090, 49);
    say ("IN", 1236, 49);
    say ("SYNC", 1288, 49);
    say ("OUT", 1338, 49);
    p.line ({ { 1248, 49 }, { 1263, 49 } });
    p.line ({ { 1313, 49 }, { 1321, 49 } });
    say ("PHONES", 1434, 49);

    // The knobs, with a ring of marks round each but PITCH and its two neighbours
    const auto ring = [&] (float x, float y, float inner, float outer, juce::Colour lit = {})
    {
        if (! lit.isTransparent())
            art::glow (g, p.map.at (x, y), 30.0f, lit.withAlpha (0.45f));
        p.marks (p.map.at (x, y), -150.0f, 150.0f, 11, inner, outer, 1.4f);
    };
    for (const float x : { colourX, pulseX, attackX, decayX })
        ring (x, topRow, 25.0f, 31.0f, glowRed);
    ring (tempoX, knobRow, 25.0f, 31.0f, glowRed);
    ring (accentX, knobRow, 25.0f, 31.0f);
    ring (swingX, knobRow, 25.0f, 31.0f);
    for (const float x : { driveX, toneX, volumeX })
        ring (x, knobRow, 42.0f, 50.0f);
    say ("DRIVE", driveX, 288);
    say ("TONE", toneX, 288);
    say ("ACCENT", accentX, 290);
    say ("SWING", swingX, 290);
    say ("TEMPO", tempoX, 290);
    say ("VOLUME", volumeX, 290);

    // The resonator in its frame, broken by its name
    {
        const auto tl = p.map.at (397, 239), br = p.map.at (974, 482);
        const float gapL = p.map.at (603, 0).x, gapR = p.map.at (769, 0).x, r = 5.0f;
        juce::Path f;
        f.startNewSubPath (gapL, tl.y);
        f.lineTo (tl.x + r, tl.y);
        f.quadraticTo (tl.x, tl.y, tl.x, tl.y + r);
        f.lineTo (tl.x, br.y - r);
        f.quadraticTo (tl.x, br.y, tl.x + r, br.y);
        f.lineTo (br.x - r, br.y);
        f.quadraticTo (br.x, br.y, br.x, br.y - r);
        f.lineTo (br.x, tl.y + r);
        f.quadraticTo (br.x, tl.y, br.x - r, tl.y);
        f.lineTo (gapR, tl.y);
        g.setColour (ink);
        g.strokePath (f, juce::PathStrokeType (2.4f));
    }
    say ("RESONATOR", 686, 239, 23.0f);
    say ("PITCH", 460, 274, big);
    boxed ("OCTAVE", 542, 274, 41);
    say ("BEND", bendX, 291, big);
    say ("TIME", timeX, 291, big);

    p.say (title, 1522, 203, 30.0f, Face::wide, ink, -1);
    say ("ANALOGUE KICK GENERATOR", 1523, 240, small, ink, -1);
    p.mark (140, 197);

    // The buttons in their white frames, and what they do with FUNC, on the line that runs to it
    {
        const auto c = p.map.at (columns[0], 505);
        juce::Path triangle;
        triangle.addTriangle (c.translated (-6.5f, -6.5f), c.translated (7.5f, 0.0f), c.translated (-6.5f, 6.5f));
        g.setColour (ink);
        g.fillPath (triangle);
        p.dot (p.map.at (columns[1], 505), 6.0f, ink);
    }
    for (int i = 0; i < 8; ++i)
    {
        if (i < 7)
            art::glow (g, p.map.at (columns[i], buttonY), 38.0f, glowRed.withAlpha (0.28f));
        p.frame (columns[i] - 40, buttonY - 29, columns[i] + 40, buttonY + 29, 4.0f, i < 7 ? juce::Colour (0xffffb8b4) : juce::Colour (0xffb8bcbe), 3.0f);
    }
    say ("STEP MODE", columns[2], 505);
    say ("TOUCH FX", columns[3], 505);
    say ("ACCENT", columns[4], 505);
    say ("ACTIVE STEP", columns[5], 505);
    say ("MEMORY", columns[6], 505);
    boxed ("FUNC", columns[7], 502, 33);
    boxed ("SLIDE", columns[4], 602, 35);
    boxed ("BEND REVERSE", columns[5], 602, 73);
    boxed ("WRITE", columns[6], 602, 37);
    p.line ({ { columns[4] + 35, 602 }, { columns[5] - 73, 602 } }, ink, 1.4f);
    p.line ({ { columns[5] + 73, 602 }, { columns[6] - 37, 602 } }, ink, 1.4f);
    p.line ({ { columns[6] + 37, 602 }, { columns[7], 602 }, { columns[7], 585 } }, ink, 1.4f);

    // What the keys do with FUNC
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    static constexpr const char* jobs[16] = { "1/4", "1/2", "1/1", "4/3", "2/1", "3/1", "1 OCT UP", "2 OCT UP", "SUSTAIN", "ON/OFF", "CLEAR", "ACT. STEP", "ACCENT", "SLIDE", "", "ALL" };
    for (int i = 0; i < 16; ++i)
        say (jobs[i], x (i), 764, i < 6 ? 14.0f : small, isBlackKey (i) ? ink : dark);
    say ("BEND", x (14), 744, small, dark);
    say ("REVERSE", x (14), 764, small, dark);
    const auto under = [&] (const char* text, int from, int to) { p.heading (text, 0.5f * (x (from) + x (to)), 804, x (from) - 36, x (to) + 36, small, Face::narrowBold, 1.2f); };
    under ("ROLL", 0, 5);
    say ("MOTION SEQUENCE", 0.5f * (x (9) + x (10)), 804, small);
    under ("CLEAR", 11, 15);
    for (int beat = 0; beat < 4; ++beat) // a line over every four keys
        p.line ({ { x (4 * beat) - 36, 660 }, { x (4 * beat + 3) + 36, 660 } }, ink, 1.4f);
    TouchKeyEditor::printPages (p, pages);
}
} // namespace omega::volcakick
