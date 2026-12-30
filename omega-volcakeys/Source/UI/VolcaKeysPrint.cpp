#include "UI/VolcaKeysPrint.h"

#include <UI/PanelArt.h>

namespace omega::volcakeys
{
using namespace omega::ui;

namespace
{
const juce::Colour ink (0xff1c1a18), white (0xfff6f4f0), gold (0xffc4a36a), keyInk (0xff2a2114), light (0xffff5048);
constexpr float name = 15.5f, heading = 27.0f, small = 13.0f;
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, float size = name, juce::Colour c = ink, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };

    // The top strip
    {
        juce::Path on;
        const auto c = p.map.at (127, 45);
        on.addCentredArc (c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        on.startNewSubPath (c.translated (0.0f, -8.5f));
        on.lineTo (c.translated (0.0f, -1.0f));
        g.setColour (ink);
        g.strokePath (on, juce::PathStrokeType (1.6f));
    }
    say ("DC 9V", 247, 45);
    {
        const PanelPrinter pale (g, picture, white);
        pale.mark (384, 70);
        pale.say (title, 467, 72, 24.0f, Face::square, white, 1);
    }
    say ("MIDI IN", 1089, 46);
    say ("IN", 1233, 46);
    say ("OUT", 1332, 46);
    p.line ({ { 1245, 46 }, { 1262, 46 } });
    p.line ({ { 1307, 46 }, { 1316, 46 } });
    say ("SYNC", 1284, 46); // it is a word to click
    say ("PHONES", 1432, 46);

    // The two choosers, a mark at each place
    const auto chooser = [&] (float y, std::initializer_list<std::pair<const char*, juce::Point<float>>> words, int firstMarked)
    {
        int i = 0;
        for (const auto& [text, at] : words)
        {
            const bool toLeft = i < 3;
            say (text, at.x, at.y, name, ink, toLeft ? -1 : i == 3 ? 0 : 1);
            if (i >= firstMarked)
                p.marks (p.map.at (chooserX, y), -90.0f + 30.0f * (float) i, -90.0f + 30.0f * (float) i + 0.1f, 2, 43.0f, 49.0f, 1.4f);
            ++i;
        }
    };
    chooser (voiceY, { { "POLY", { 108, 252 } }, { "UNISON", { 117, 209 } }, { "OCTAVE", { 147, 177 } }, { "FIFTH", { 191, 161 } }, { "UNISON", { 237, 165 } }, { "POLY", { 264, 212 } } }, 2);
    say ("RING", 237, 186, name, ink, 1);
    say ("RING", 264, 232, name, ink, 1);
    chooser (octaveY, { { "32'", { 114, 443 } }, { "16'", { 122, 399 } }, { "8'", { 150, 368 } }, { "4'", { 192, 352 } }, { "2'", { 237, 367 } }, { "1'", { 264, 399 } } }, 1);

    // The four columns
    static constexpr const char* heads[4] = { "VCO", "VCF", "LFO", "EG" };
    static constexpr const char* names[4][3] = { { "DETUNE", "PORTAMENTO", "EG INT" }, { "CUTOFF", "PEAK", "EG INT" }, { "RATE", "PITCH INT", "CUTOFF INT" }, { "ATTACK", "DECAY/RELEASE", "SUSTAIN" } };
    static constexpr float nameY[3] = { 248, 359, 481 };
    for (int c = 0; c < 4; ++c)
    {
        say (heads[c], columns[c], 135, heading);
        for (int r = 0; r < 3; ++r)
        {
            art::glow (g, p.map.at (columns[c], rows[r]), 26.0f, light.withAlpha (0.20f));
            say (names[c][r], columns[c], nameY[r]);
        }
        p.line ({ { columns[c] + 79, 121 }, { columns[c] + 79, 508 } }, ink, 1.7f);
    }

    // The right-hand side
    say ("DELAY", 1106, 240, 23.0f);
    static constexpr const char* rightNames[4] = { "TIME", "FEEDBACK", "TEMPO", "VOLUME" };
    for (int i = 0; i < 4; ++i)
        say (rightNames[i], right[i], 351);
    art::glow (g, p.map.at (right[2], rightY), 26.0f, light.withAlpha (0.20f));
    {
        const auto c = p.map.at (right[0], 393);
        juce::Path triangle;
        triangle.addTriangle (c.translated (-6.5f, -6.5f), c.translated (7.5f, 0.0f), c.translated (-6.5f, 6.5f));
        g.setColour (ink);
        g.fillPath (triangle);
        p.dot (p.map.at (right[1], 393), 6.0f, ink);
    }
    say ("MEMORY", right[2], 394);
    p.frame (right[3] - 50, 381, right[3] + 50, 407, 5.0f, ink, 1.2f);
    say ("FUNC", right[3], 394);
    for (const float x : right)
        p.frame (x - 38, buttonY - 30, x + 38, buttonY + 30, 4.0f, juce::Colour (0xffdfe3ea), 3.0f);
    static constexpr const char* second[3] = { "ACTIVE STEP", "ERASE", "WRITE" };
    static constexpr float half[3] = { 58, 32, 32 };
    for (int i = 0; i < 3; ++i)
    {
        say (second[i], right[i], 492, 14.0f);
        p.line ({ { right[i] + half[i], 491 }, { i < 2 ? right[i + 1] - half[i + 1] : right[3], 491 } }, ink, 1.2f);
    }
    p.line ({ { right[3], 491 }, { right[3], 481 } }, ink, 1.2f);

    // On the keys, and the brackets under them
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    static constexpr const char* jobs[16] = { "ON/OFF", "SMOOTH", "CLEAR", "SAW", "TRI", "SQUARE", "SYNC", "1/1", "1/2", "1/4", "NOME", "TRIGGER", "DELAY", "FLUX", "ACT.STP", "ALL" };
    static constexpr const char* above[16] = { "", "", "", "", "", "", "TRIGGER", "", "", "", "METRO-", "STEP", "TEMPO", "", "", "" };
    for (int i = 0; i < 16; ++i)
    {
        say (jobs[i], x (i), 803, small, keyInk);
        say (above[i], x (i), 785, small, keyInk);
        if (i < 8)
            say (("M" + juce::String (i + 1)).toRawUTF8(), x (i), 752, 14.5f, keyInk);
    }
    const PanelPrinter golden (g, picture, gold);
    const auto under = [&] (const char* text, int from, int to) { golden.heading (text, 0.5f * (x (from) + x (to)), 831, x (from) - 34, x (to) + 34, small, Face::narrowBold, 1.2f); };
    under ("MOTION SEQUENCE", 0, 2);
    under ("LFO", 3, 6);
    under ("TEMPO", 7, 9);
    under ("CLEAR", 14, 15);
    TouchKeyEditor::printPages (golden, pages);
}
} // namespace omega::volcakeys
