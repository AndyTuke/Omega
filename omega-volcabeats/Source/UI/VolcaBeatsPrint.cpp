#include "UI/VolcaBeatsPrint.h"

#include "Audio/VolcaBeatsParams.h"

#include <UI/PanelArt.h>

namespace omega::volcabeats
{
using namespace omega::ui;

namespace
{
const juce::Colour ink (0xffc4c4c2), gold (0xffb59c62), amber (0xfff7ad1f), cream (0xfff5dc8e), black (0xff101011), light (0xffff5048);
constexpr float name = 15.5f, small = 13.5f;
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, float size = name, juce::Colour c = ink, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };

    // The top strip
    {
        juce::Path on;
        const auto c = p.map.at (126, 43);
        on.addCentredArc (c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        on.startNewSubPath (c.translated (0.0f, -8.5f));
        on.lineTo (c.translated (0.0f, -1.0f));
        g.setColour (ink);
        g.strokePath (on, juce::PathStrokeType (1.6f));
    }
    say ("DC 9V", 247, 43);
    say ("MIDI IN", 1088, 43);
    say ("IN", 1234, 43);
    say ("SYNC", 1282, 43);
    say ("OUT", 1333, 43);
    p.line ({ { 1246, 43 }, { 1257, 43 } });
    p.line ({ { 1306, 43 }, { 1316, 43 } });
    say ("PHONES", 1433, 43);
    {
        // The maker's mark is lettered at one size everywhere, so it sits in its own box.
        const PanelPrinter maker (g, picture, amber);
        maker.mark (1472, 188);
    }
    p.line ({ { 22, 223 }, { 1578, 223 } }, ink, 1.5f);

    // The stutter: two big knobs in grey rings, black marks round their edges
    say ("STUTTER", 212, 248);
    say ("TIME", stutter[0], 283);
    say ("DEPTH", stutter[1], 283);
    {
        const PanelPrinter ring (g, picture, black);
        for (const float x : stutter)
            ring.marks (p.map.at (x, stutterY), -145.0f, 145.0f, 11, 41.0f, 47.5f, 1.4f);
    }

    // The drums' knobs; a clear one's light falls on the panel round it.
    static constexpr const char* names[3][4] = { { "CLICK", "SNAPPY", "HI PITCH", "CLOSED DECAY" }, { "PITCH", "PITCH", "LO PITCH", "OPEN DECAY" }, { "DECAY", "DECAY", "DECAY", "GRAIN" } };
    static constexpr const char* drums[4] = { "KICK", "SNARE", "TOM", "HAT" };
    const auto glow = [&] (float x, float y) { art::glow (g, p.map.at (x, y), 28.0f, light.withAlpha (0.30f)); };
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 3; ++row)
            say (names[row][column], columns[column], rows[row] - 52);
        glow (columns[column], rows[0]);
        if (column > 1)
            glow (columns[column], rows[1]);
        p.solid (columns[column] - 61, 579, columns[column] + 63, 609, 4.0f, cream);
        say (drums[column], columns[column] + 1, 594, name, black);
        p.line ({ { columns[column] - 71, 233 }, { columns[column] - 71, 616 } }, ink, 1.5f);
    }
    p.line ({ { 963, 233 }, { 963, 616 } }, ink, 1.5f);

    static constexpr const char* globals[4] = { "PCM SPEED", "TEMPO", "PART LEVEL", "VOLUME" };
    glow (right[1], rows[0]);
    for (int i = 0; i < 4; ++i)
    {
        say (globals[i], right[i], rows[0] - 52);
        p.line ({ { right[i] + 71, 233 }, { right[i] + 71, 362 } }, ink, 1.5f);
    }
    g.setColour (ink);
    g.drawEllipse (juce::Rectangle<float> (48.0f, 48.0f).withCentre (p.map.at (right[0], rows[0])), 3.4f);

    // The buttons, and what they do with FUNC under them
    const auto arrow = [&p] (float x, float way) { p.line ({ { x + way * 9, 377 }, { x - way * 9, 386 }, { x + way * 9, 395 } }, ink, 1.6f); };
    arrow (1036, 1);
    arrow (1181, -1);
    say ("PART", 1108, 386);
    say ("MUTE", right[2], 386);
    p.solid (1419, 371, 1520, 400, 4.0f, ink);
    say ("FUNC", right[3], 386, name, black);
    say ("MEMORY", right[0], 488);
    say ("STEP MODE", right[1], 488);
    {
        const auto c = p.map.at (right[2], 488);
        juce::Path triangle;
        triangle.addTriangle (c.translated (-6.5f, -6.5f), c.translated (7.5f, 0.0f), c.translated (-6.5f, 6.5f));
        g.setColour (ink);
        g.fillPath (triangle);
        p.dot (p.map.at (right[3], 488), 6.0f, ink);
    }
    static constexpr const char* held[4] = { "WRITE", "STEP JUMP", "ACTIVE STEP", "STEP REC" };
    for (int i = 0; i < 4; ++i)
        say (held[i], right[i], 576, small);
    p.line ({ { 1007, 616 }, { 1490, 616 } }, amber, 1.4f);
    p.say (title, 1490, 602, 15.0f, Face::square, amber, -1);

    // The keys: a bar over every four, and what they do with FUNC under them
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    for (int i = 0; i < 4; ++i)
        p.solid (x (4 * i) - 35, 658, x (4 * i + 3) + 35, 662, 0.0f, gold);
    static constexpr const char* jobs[16] = { "KICK", "SNARE", "LO TOM", "HI TOM", "CL HAT", "OP HAT", "CLAP", "CLAVES", "AGOGO", "CRASH", "STUTTER", "SPEED", "STUTTER", "ACT.STEP", "PART", "ALL" };
    for (int i = 0; i < 16; ++i)
        say (jobs[i], x (i), 836, small, gold);
    const PanelPrinter golden (g, picture, gold);
    const auto heading = [&] (const char* text, int first, int last) { golden.heading (text, 0.5f * (x (first) + x (last)), 816, x (first) - 35, x (last) + 35, small, Face::narrowBold, 1.2f); };
    heading ("ANALOGUE", kick, openHat);
    heading ("PCM", clap, crash);
    heading ("MOTION REC", 10, 11);
    say ("GLOBAL", x (12), 816, small, gold);
    heading ("CLEAR", 13, 15);

    TouchKeyEditor::printPages (p, pages);
}
} // namespace omega::volcabeats
