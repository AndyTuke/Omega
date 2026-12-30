#include "UI/VolcaDrumPrint.h"

#include <UI/PanelArt.h>

namespace omega::volcadrum
{
using namespace omega::ui;

namespace
{
const juce::Colour cream (0xffcdbf9f), dark (0xff131211), glowRed (0xffff3a30);
constexpr float name = 16.0f, small = 13.5f;
} // namespace

// The left half is printed in cream on black, the right half in black on gold.
void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, cream), q (g, picture, dark);
    using namespace place;
    const auto say = [&p] (const char* text, float x, float y, juce::Colour c = cream, float size = name, int align = 0) { p.say (text, x, y, size, Face::narrowBold, c, align); };
    const auto boxed = [&] (const char* text, float x, float y, float halfWidth) // what EDIT/STEP turns something into
    {
        p.solid (x - halfWidth, y - 12, x + halfWidth, y + 12, 2.0f, cream);
        say (text, x, y, dark, 15.0f);
    };

    // The top strip
    {
        juce::Path on;
        const auto c = p.map.at (128, 47);
        on.addCentredArc (c.x, c.y, 6.5f, 6.5f, 0.0f, 0.6f, juce::MathConstants<float>::twoPi - 0.6f, true);
        on.startNewSubPath (c.translated (0.0f, -8.5f));
        on.lineTo (c.translated (0.0f, -1.0f));
        g.setColour (cream);
        g.strokePath (on, juce::PathStrokeType (1.6f));
    }
    say ("DC 9V", 249, 48);
    say ("MIDI IN", 1071, 49, dark);
    say ("IN", 1238, 49, dark);
    say ("SYNC", 1290, 49, dark);
    say ("OUT", 1340, 49, dark);
    q.line ({ { 1250, 49 }, { 1264, 49 } }, dark, 1.8f);
    q.line ({ { 1315, 49 }, { 1322, 49 } }, dark, 1.8f);
    say ("PHONES", 1437, 49, dark);

    // The knobs in their rings, joined where they belong together
    const auto ring = [&] (float x, float y, juce::Colour c, bool isLit)
    {
        const auto at = p.map.at (x, y);
        g.setColour (c);
        g.drawEllipse (juce::Rectangle<float> (48.0f, 48.0f).withCentre (at), 2.6f);
        if (isLit)
            art::glow (g, at, 27.0f, glowRed.withAlpha (0.35f));
    };
    p.line ({ { columns[1] + 27, upperRow }, { columns[2] - 27, upperRow } }, cream, 2.0f);
    p.line ({ { columns[1] + 27, lowerRow }, { columns[2] - 27, lowerRow } }, cream, 2.0f);
    p.line ({ { columns[3] + 27, lowerRow }, { 776, lowerRow } }, cream, 2.0f);
    for (int i = 0; i < 4; ++i)
    {
        ring (columns[i], upperRow, cream, i == 1 || i == 2);
        ring (columns[i], lowerRow, cream, true);
    }
    say ("LEVEL", 176, 237);
    boxed ("VALUE", 234, 237, 30);
    say ("AMOUNT", columns[1], 237);
    say ("RATE", columns[2], 237);
    say ("SELECT", 604, 237);
    boxed ("PARAM", 675, 237, 33);
    say ("MOD", 425, 275);
    say ("PITCH", columns[0], 362);
    say ("ATTACK", columns[1], 362);
    say ("RELEASE", columns[2], 362);
    say ("SEND", columns[3], 362);
    say ("EG", 425, 400);

    // The wave guide: three knobs on a fork
    q.line ({ { decayX + 23, 313 }, { tuneX, 336 }, { bodyX - 23, 313 } }, dark, 2.4f);
    q.line ({ { tuneX, 336 }, { tuneX, 349 } }, dark, 2.4f);
    ring (decayX, upperRow, dark, true);
    ring (bodyX, upperRow, dark, true);
    ring (tuneX, lowerRow, dark, true);
    say ("DECAY", decayX, 237, dark);
    say ("BODY", bodyX, 237, dark);
    say ("WAVE", tuneX, 283, dark);
    say ("GUIDE", tuneX, 306, dark);
    say ("TUNE", tuneX, 362, dark);
    static constexpr const char* globals[3] = { "SWING", "TEMPO", "VOLUME" };
    for (int i = 0; i < 3; ++i)
        say (globals[i], globalX[i], 187, dark);
    art::glow (g, p.map.at (globalX[1], globalY), 27.0f, glowRed.withAlpha (0.35f));

    q.say (title, 1528, 362, 31.0f, Face::wide, dark, -1);
    say ("DIGITAL PERCUSSION SYNTHESIZER", 1530, 400, dark, small, -1);
    p.mark (146, 542);

    // The buttons in their frames, and what they do with FUNC on the line that runs to it
    for (const float x : leftButtons)
        p.frame (x - 40, buttonY - 29, x + 40, buttonY + 29, 4.0f, juce::Colour (0xffe9e6e0), 3.0f);
    for (int i = 0; i < 5; ++i)
        p.frame (rightButtons[i] - 40, buttonY - 29, rightButtons[i] + 40, buttonY + 29, 4.0f, i < 4 ? juce::Colour (0xfffbe6e2) : juce::Colour (0xfff2f0ec), 3.0f);
    boxed ("EDIT/STEP", leftButtons[0], 493, 47);
    say ("ACT. STEP", leftButtons[1], 498);
    say ("LAYER 1/2", leftButtons[2], 498);
    p.line ({ { leftButtons[0], 580 }, { leftButtons[0], 590 }, { leftButtons[1] - 50, 590 } }, cream, 1.6f);
    p.line ({ { leftButtons[1] + 50, 590 }, { leftButtons[2] - 50, 590 } }, cream, 1.6f);
    boxed ("SLICE", leftButtons[1], 590, 50);
    boxed ("ACCENT", leftButtons[2], 590, 50);
    say ("STEP JUMP", rightButtons[0], 498, dark);
    say ("MUTE", rightButtons[1], 498, dark);
    {
        const auto c = p.map.at (rightButtons[2], 498);
        juce::Path triangle;
        triangle.addTriangle (c.translated (-6.5f, -6.5f), c.translated (7.5f, 0.0f), c.translated (-6.5f, 6.5f));
        g.setColour (dark);
        g.fillPath (triangle);
        q.dot (p.map.at (rightButtons[3], 498), 6.0f, dark);
    }
    q.frame (rightButtons[4] - 36, 481, rightButtons[4] + 36, 505, 1.0f, dark, 1.8f);
    say ("FUNC", rightButtons[4], 493, dark);
    static constexpr const char* withFunc[4] = { "LOAD KIT", "SAVE KIT", "LOAD PRG.", "SAVE PRG." };
    for (int i = 0; i < 4; ++i)
    {
        say (withFunc[i], rightButtons[i], 590, dark, 15.0f);
        q.line ({ { rightButtons[i] + 48, 590 }, { i < 3 ? rightButtons[i + 1] - 48 : rightButtons[4], 590 } }, dark, 1.6f);
    }
    q.line ({ { rightButtons[4], 590 }, { rightButtons[4], 580 } }, dark, 1.6f);

    // What the keys do with FUNC
    const auto x = [] (int key) { return keyX + keyStep * (float) key; };
    static constexpr const char* jobs[16] = { "", "", "", "", "", "", "", "", "LAYER", "PATTERN", "STRING", "ON/OFF", "CLR PART", "CLR ALL", "PART", "ALL" };
    for (int i = 0; i < 16; ++i)
        say (jobs[i], x (i), 793, isBlackKey (i) ? cream : juce::Colour (0xffe6e0d2), small);
    say ("TUBE", x (10), 774, juce::Colour (0xffe6e0d2), small);
    const auto under = [&] (const char* text, int from, int to) { q.heading (text, 0.5f * (x (from) + x (to)), 831, x (from) - 41, x (to) + 41, small, Face::narrowBold, 1.6f); };
    under ("PARTS", 0, 5);
    say ("COPY", x (6), 831, dark, small);
    say ("CHOKE", x (7), 831, dark, small);
    under ("RANDOMIZE", 8, 9);
    say ("MODEL", x (10), 831, dark, small);
    under ("MOTION", 11, 13);
    under ("CLEAR", 14, 15);
    TouchKeyEditor::printPages (p, pages);
}
} // namespace omega::volcadrum
