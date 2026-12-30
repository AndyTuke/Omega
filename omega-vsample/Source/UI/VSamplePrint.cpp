#include "UI/VSamplePrint.h"

#include "Audio/VSampleParams.h"

#include <UI/PanelArt.h>

namespace omega::vsample
{
using namespace omega::ui;

namespace
{
const juce::Colour ink (0xff1c1c1d), grey (0xff77777a), red (0xffd8322b), pale (0xfff2f2f0), light (0xffff5048);
constexpr float name = 15.5f, small = 14.5f;

void drawIsolatorCurves (const PanelPrinter& p)
{
    // Two bands crossing between the knobs: bass falling away to the right, treble to the left.
    const auto curve = [&p] (float from, float turn, float way)
    {
        juce::Path c;
        c.startNewSubPath (p.map.at (from, 423));
        c.lineTo (p.map.at (turn, 423));
        c.quadraticTo (p.map.at (turn + way * 32, 423), p.map.at (turn + way * 46, 474));
        p.g.setColour (grey);
        p.g.strokePath (c, juce::PathStrokeType (1.3f));
    };
    curve (84, 138, 1);
    curve (338, 282, -1);
    curve (210, 208, -1);
    curve (210, 212, 1);
}
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, float size, juce::Colour c, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };

    // The top strip
    {
        juce::Path on;
        const auto c = p.map.at (124, 165);
        on.addCentredArc (c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        on.startNewSubPath (c.translated (0.0f, -8.5f));
        on.lineTo (c.translated (0.0f, -1.0f));
        g.setColour (grey);
        g.strokePath (on, juce::PathStrokeType (1.6f));
    }
    say ("DC 9V", 247, 165, name, grey);
    say ("USB", 935, 165, name, grey);
    say ("MIDI IN", 1088, 165, name, grey);
    say ("IN", 1234, 165, name, grey);
    say ("SYNC", 1283, 165, name, grey);
    say ("OUT", 1333, 165, name, grey);
    p.line ({ { 1247, 165 }, { 1259, 165 } }, grey);
    p.line ({ { 1306, 165 }, { 1315, 165 } }, grey);
    say ("PHONES", 1433, 165, name, grey);
    {
        // The maker's mark is lettered at one size everywhere, so it sits in its own box.
        const PanelPrinter maker (g, picture, grey);
        maker.mark (136, 306);
    }
    p.say (title, 256, 291, 27.0f, Face::square, red, 1);
    p.say ("DIGITAL SAMPLE SEQUENCER", 257, 330, 12.5f, Face::narrowThin, red, 1);

    // The isolator
    say ("ANALOGUE ISOLATOR", 210, 371, name, grey);
    say ("BASS", 114, 405, name, grey);
    say ("TREBLE", 304, 405, name, grey);
    drawIsolatorCurves (p);

    // The knobs in the grey field; the light in them falls on the panel round them.
    static constexpr const char* names[3][4] = { { "SAMPLE", "START POINT", "LENGTH", "HI CUT" }, { "SPEED", "EG INT", "ATTACK", "DECAY" }, { "LEVEL", "PAN", "ATTACK", "DECAY" } };
    static constexpr const char* groups[3] = { "SAMPLE", "PITCH", "AMP" };
    for (int row = 0; row < 3; ++row)
    {
        for (int column = 0; column < 4; ++column)
        {
            if (row + column > 0)
                art::glow (g, p.map.at (columns[column], rows[row]), 34.0f, light.withAlpha (0.75f));
            say (names[row][column], columns[column], rows[row] - 51, name, ink);
        }
        say (groups[row], 672, rows[row] + 17, name, ink);
    }
    say ("STEP PROGRAMMABLE PARAMETERS", 672, 713, name, ink);

    static constexpr const char* globals[4] = { "TEMPO", "SWING", "REVERB MIX", "VOLUME" };
    art::glow (g, p.map.at (right[0], rows[0]), 32.0f, light.withAlpha (0.6f));
    for (int i = 0; i < 4; ++i)
        say (globals[i], right[i], rows[0] - 51, name, grey);

    // The buttons: what one does on its own in black, with FUNC in white
    const auto arrow = [&p] (float x, float way) { p.line ({ { x + way * 9, 477 }, { x - way * 9, 486 }, { x + way * 9, 495 } }, ink, 1.6f); };
    arrow (1036, 1);
    arrow (1181, -1);
    say ("PART", 1108, 486, name, ink);
    say ("MUTE", right[2], 486, name, ink);
    say ("REVERSE", right[0], 511, small, pale);
    say ("REVERB", right[1], 511, small, pale);
    say ("SOLO", right[2], 511, small, pale);
    p.solid (1422, 490, 1520, 518, 4.0f, pale);
    say ("FUNC", right[3], 504, name, grey);
    say ("MEMORY", right[0], 607, name, ink);
    say ("STEP MODE", right[1], 607, name, ink);
    {
        const auto c = p.map.at (right[2], 607);
        juce::Path triangle;
        triangle.addTriangle (c.translated (-6.5f, -6.5f), c.translated (7.5f, 0.0f), c.translated (-6.5f, 6.5f));
        g.setColour (ink);
        g.fillPath (triangle);
        p.dot (p.map.at (right[3], 607), 6.0f, ink);
    }
    static constexpr const char* held[4] = { "WRITE", "STEP JUMP", "ACTIVE STEP", "STEP REC" };
    for (int i = 0; i < 4; ++i)
        say (held[i], right[i], 704, small, pale);

    // The keys: a bar over every four, and what they do with FUNC under them
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    for (int i = 0; i < 4; ++i)
        p.solid (x (4 * i) - 36, 780, x (4 * i + 3) + 34, 784, 0.0f, grey);
    for (int i = 0; i < numParts; ++i)
        say (juce::String (i + 1).toRawUTF8(), x (i), 943, small, ink);
    p.heading ("PART", x (4) + 45, 922, x (0) - 34, x (9) + 36, small, Face::narrowBold, 1.2f);
    say ("ALT", x (8) + 45, 943, small, ink);
    p.line ({ { x (8) + 12, 943 }, { x (8) + 27, 943 } });
    p.line ({ { x (8) + 63, 943 }, { x (8) + 76, 943 } });
    say ("LOOP", x (10), 922, small, ink);
    say ("ON/OFF", x (10), 943, small, ink);
    p.heading ("MOTION SEQ", x (11) + 47, 922, x (11) - 32, x (12) + 38, small, Face::narrowBold, 1.2f);
    say ("ON/OFF", x (11), 943, small, ink);
    say ("CLEAR", x (12), 943, small, ink);
    p.heading ("CLEAR", x (14), 922, x (13) - 33, x (15) + 38, small, Face::narrowBold, 1.2f);
    say ("ACT.STEP", x (13), 943, small, ink);
    say ("PART", x (14), 943, small, ink);
    say ("ALL", x (15), 943, small, ink);

    // Under them, the length and the pages, lettered as the rest
    say ("LENGTH", lengthX - 42, pageY, name, grey, -1);
    say ("DOUBLE", lengthX + 42, pageY, small, grey, 1);
    for (const int way : { 1, -1 })
    {
        const float at = way > 0 ? pageKeys[0] - 52 : pageKeys[1] + 52;
        p.line ({ { at + (float) way * 7, pageY - 9 }, { at - (float) way * 7, pageY }, { at + (float) way * 7, pageY + 9 } }, grey, 1.6f);
    }
    for (int i = 0; i < numPages; ++i)
        say (juce::String (i + 1).toRawUTF8(), pageLampX + pageLampStep * (float) i, pageLampY - 21, small, grey);
}
} // namespace omega::vsample
