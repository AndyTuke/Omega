#include "UI/VolcaFmPrint.h"

#include <UI/PanelArt.h>

namespace omega::volcafm
{
using namespace omega::ui;

namespace
{
const juce::Colour ink (0xffe2c3a4), brown (0xff33211b), keyInk (0xff21180f), light (0xffff4a60);
constexpr float word = 15.5f, small = 13.0f;
} // namespace

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, float size = word, juce::Colour c = ink, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };
    const auto boxed = [&] (const char* text, float x, float y, float halfWidth) // dark on a block of the lettering's colour
    {
        const auto a = p.map.at (x - halfWidth, y - 11), b = p.map.at (x + halfWidth, y + 11);
        g.setColour (ink);
        g.fillRect (juce::Rectangle<float> (a, b));
        say (text, x, y, word, brown);
    };

    // The top strip
    {
        juce::Path on;
        const auto c = p.map.at (126, 46);
        on.addCentredArc (c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        on.startNewSubPath (c.translated (0.0f, -8.5f));
        on.lineTo (c.translated (0.0f, -1.0f));
        g.setColour (ink);
        g.strokePath (on, juce::PathStrokeType (1.6f));
    }
    say ("DC 9V", 247, 46);
    for (const auto& [middle, name, a, b] : { std::tuple { 1088.0f, "MIDI", 1036.0f, 1137.0f }, { 1287.0f, "SYNC", 1234.0f, 1334.0f } })
    {
        say ("IN", a, 47);
        say ("OUT", b, 47);
        say (name, middle - 4, 47); // SYNC is a word to click
        p.line ({ { a + 14, 47 }, { middle - 27, 47 } }, ink, 1.2f);
        p.line ({ { middle + 18, 47 }, { b - 17, 47 } }, ink, 1.2f);
    }
    say ("PHONES", 1434, 47);
    p.mark (1222, 185);
    p.say (title, 1456, 183, 27.0f, Face::square, ink, 0);

    // The sliders, in a black pit with a rib down its middle
    {
        const auto pit = juce::Rectangle<float> (p.map.at (123, 188), p.map.at (283, 486));
        g.setColour (juce::Colour (0xff050506));
        g.fillRoundedRectangle (pit, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.20f));
        g.drawRoundedRectangle (pit, 4.0f, 0.8f);
        g.setGradientFill ({ juce::Colour (0xff1a1a1f), pit.getX(), 0.0f, juce::Colour (0xff0a0a0c), pit.getRight(), 0.0f, false });
        g.fillRoundedRectangle (pit.reduced (3.0f), 3.0f);
        const auto rib = juce::Rectangle<float> (p.map.at (194, 192), p.map.at (212, 482));
        g.setGradientFill ({ juce::Colour (0xff2b2b32), rib.getX(), 0.0f, juce::Colour (0xff131316), rib.getRight(), 0.0f, false });
        g.fillRect (rib);
        for (const float x : sliders)
        {
            const auto slot = juce::Rectangle<float> (p.map.at (x - 10, 204), p.map.at (x + 10, 470));
            g.setColour (juce::Colours::black);
            g.fillRect (slot);
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.fillRect (slot.withLeft (slot.getRight() - 0.8f));
        }
    }
    say ("TRANSPOSE", 157, 167);
    say ("VELOCITY", 252, 167);
    boxed ("VALUE", 241, 501, 39);

    // The columns
    static constexpr const char* heads[3] = { "MODULATOR", "CARRIER", "LFO" };
    static constexpr const char* names[3][2] = { { "ATTACK", "DECAY" }, { "ATTACK", "DECAY" }, { "RATE", "P.DEPTH" } };
    for (int c = 0; c < 3; ++c)
    {
        say (heads[c], columns[c], 146, 16.5f);
        say (names[c][0], columns[c], 172);
        say (names[c][1], columns[c], 283);
        p.line ({ { columns[c] + 73, 140 }, { columns[c] + 73, 360 } }, ink, 1.5f);
    }
    say ("PROGRAM", columns[3], 146, 16.5f);
    boxed ("PARAM", columns[3], 171, 52);
    p.line ({ { columns[2] + 73, 257 }, { 901, 257 } }, ink, 1.5f);
    say ("ALGRTM", columns[3], 283, 16.5f);
    say ("ARP", 1109, 231, 17.0f);
    static constexpr const char* rightNames[4] = { "TYPE", "DIV", "TEMPO", "VOLUME" };
    for (int i = 0; i < 4; ++i)
        say (rightNames[i], right[i], 246);
    for (int c = 0; c < 3; ++c)
        for (const float y : rows)
            art::glow (g, p.map.at (columns[c], y), 24.0f, light.withAlpha (0.20f));
    art::glow (g, p.map.at (columns[3], rows[1]), 24.0f, light.withAlpha (0.20f));
    for (int i = 0; i < 3; ++i)
        art::glow (g, p.map.at (right[i], rightY), 24.0f, light.withAlpha (0.20f));

    // The buttons
    const auto triangle = [&] (float x, float y, float way)
    {
        const auto c = p.map.at (x, y);
        juce::Path t;
        t.addTriangle (c.translated (-6.5f * way, -6.5f), c.translated (7.5f * way, 0.0f), c.translated (-6.5f * way, 6.5f));
        g.setColour (ink);
        g.fillPath (t);
    };
    triangle (columns[0], 395, -1.0f);
    say ("OCTAVE", 466, 395);
    triangle (columns[1], 395, 1.0f);
    say ("SAVE", columns[2], 395);
    boxed ("EDIT", columns[3], 395, 52);
    triangle (right[0], 395, 1.0f);
    p.dot (p.map.at (right[1], 395), 6.0f, ink);
    say ("MEMORY", right[2], 395);
    p.frame (right[3] - 52, 384, right[3] + 52, 406, 0.0f, ink, 1.4f);
    say ("FUNC", right[3], 395);
    for (const float x : { columns[0], columns[1], columns[2], columns[3], right[0], right[1], right[2], right[3] })
        p.frame (x - 42, buttonY - 31, x + 42, buttonY + 31, 4.0f, juce::Colour (0xffffa9b2), 2.0f);

    boxed ("-    OPERATOR    +", 466, 501, 124);
    p.line ({ { 590, 501 }, { 632, 501 } }, ink, 3.0f);
    boxed ("EXPORT", columns[2], 501, 52);
    p.line ({ { 736, 501 }, { 829, 501 }, { 829, 483 } }, ink, 3.0f);
    static constexpr const char* second[3] = { "ACTIVE STEP", "ERASE", "WRITE" };
    static constexpr float half[3] = { 52, 28, 28 };
    for (int i = 0; i < 3; ++i)
    {
        say (second[i], right[i], 501, 15.0f);
        p.line ({ { right[i] + half[i], 501 }, { i < 2 ? right[i + 1] - half[i + 1] : right[3], 501 } }, ink, 1.4f);
    }
    p.line ({ { right[3], 501 }, { right[3], 483 } }, ink, 1.4f);

    // On the keys, and the brackets under them
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    static constexpr const char* jobs[16] = { "MONO", "UNISON", "CHORUS", "REVERB", "ON/OFF", "RANDOM", "1/1", "1/2", "1/4", "ACT.STEP", "NOTE", "ON/OFF", "SMOOTH", "CLEAR", "ACT.STEP", "ALL" };
    static constexpr const char* above[16] = { "", "", "", "", "ARP", "PROGRAM", "", "", "", "WARP", "TRNSPS", "", "", "", "", "" };
    for (int i = 0; i < 16; ++i)
    {
        const bool dark = i < 6; // on a black foot
        if (dark)
        {
            const auto a = p.map.at (x (i) - 33, 776), b = p.map.at (x (i) + 33, 815);
            g.setColour (juce::Colour (0xff0b0a0a));
            g.fillRect (juce::Rectangle<float> (a, b));
        }
        const bool two = above[i][0] != 0;
        say (jobs[i], x (i), two ? 805.0f : dark ? 796.0f : 797.0f, small, dark ? ink : keyInk);
        say (above[i], x (i), 787, small, dark ? ink : keyInk);
        say (juce::String (i + 1).toRawUTF8(), x (i), 723, 16.0f, keyInk);
    }
    const auto under = [&] (const char* text, int from, int to) { p.heading (text, 0.5f * (x (from) + x (to)), 832, x (from) - 35, x (to) + 35, small, Face::narrowBold, 1.3f); };
    under ("VOICE MODE", 0, 1);
    under ("TEMPO", 6, 8);
    under ("MOTION SEQUENCE", 11, 13);
    under ("CLEAR", 14, 15);
    TouchKeyEditor::printPages (p, pages);
}
} // namespace omega::volcafm
