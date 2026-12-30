#include "UI/Sq64Print.h"

#include <UI/PanelArt.h>

namespace omega::sq64
{
using namespace omega::ui;

place::KeySpot place::of (Key k)
{
    const auto small = [] (int c) { return KeySpot { column (c), keyRow, 65, 23 }; };
    if (k >= keyA && k <= keyD)
        return { tracksX, row (k - keyA), 65, 42.5f };
    if (k >= keyBar1 && k <= keyBar4)
        return small (6 + k - keyBar1);
    switch (k)
    {
        case keyTap:     return { 91.0f, glassRow, 65, 43.5f };
        case keyRec:     return { 343.4f, glassRow, 48.5f, 43.5f };
        case keyStop:    return { 393.5f, glassRow, 48.5f, 43.5f };
        case keyPlay:    return { 451.0f, glassRow, 64.5f, 43.5f };
        case keyControl: return { tracksX, keyRow, 65, 23 };
        case keyGate:    return small (0);
        case keyPitch:   return small (1);
        case keyMod:     return small (2);
        case keyLoop:    return small (3);
        case keyGlobal:  return small (11);
        case keyProjects: return small (12);
        case keyPatterns: return small (13);
        default:         return small (15);
    }
}

namespace
{
const juce::Colour ink (0xffd3dadd);

// A field of fine dots, as the original prints between what belongs together.
void dots (const PanelPrinter& p, float x, float y, int across, int down, float stepX = 2.97f, float stepY = 2.65f)
{
    for (int r = 0; r < down; ++r)
        for (int c = 0; c < across; ++c)
            p.dot (p.map.at (x + ((float) c - (float) (across - 1) * 0.5f) * stepX, y + ((float) r - (float) (down - 1) * 0.5f) * stepY), 0.95f);
}
} // namespace

void drawKey (juce::Graphics& g, juce::Rectangle<float> face, Key k, juce::Colour light)
{
    const auto c = face.getCentre();
    const float strength = light.getBrightness();
    if (strength > 0.8f)
        art::glow (g, c, face.getHeight() * 0.5f, light.withAlpha (0.16f));
    g.setColour (light);
    switch (k)
    {
        case keyRec:  g.fillEllipse (juce::Rectangle<float> (14, 14).withCentre (c)); return;
        case keyStop: g.fillRect (juce::Rectangle<float> (12.5f, 12.5f).withCentre (c)); return;
        case keyPlay:
        {
            juce::Path p;
            p.addTriangle (c.x - 6.5f, c.y - 7.5f, c.x - 6.5f, c.y + 7.5f, c.x + 8.0f, c.y);
            g.fillPath (p);
            return;
        }
        default: break;
    }
    static constexpr const char* names[numKeys] = { "TAP", "", "", "", "CONTROL", "GATE", "PITCH", "MOD", "LOOP", "1", "2", "3", "4", "GLOBAL", "PROJECTS", "PATTERNS", "SHIFT", "A", "B", "C", "D" };
    const PanelPrinter p (g, { (float) size::cheek, 0.0f, 1.0f, 1.0f }, light);
    const float capitals = k >= keyA ? 12.5f : 7.8f;
    auto word = p.lineOf (names[k], capitals, Face::narrowBold); // a little heavier than the typeface goes
    word.moveRangeOfGlyphs (0, -1, c.x - word.getBoundingBox (0, -1, true).getWidth() * 0.5f, c.y + capitals * 0.5f);
    word.draw (g);
    PanelPrinter::thicken (g, word, 5.0f);
}

void drawPad (juce::Graphics& g, juce::Rectangle<float> face, juce::Colour light)
{
    const float strength = light.getBrightness();
    const auto bar = juce::Rectangle<float> (face.getWidth() - 10.0f, 3.0f).withCentre ({ face.getCentreX(), face.getY() + face.getHeight() * 0.215f });
    g.setColour (juce::Colours::black.withAlpha (0.28f)); // the window, unlit
    g.fillRect (bar.reduced (0.0f, 0.6f));
    if (strength <= 0.0f)
        return;
    // Brightest in the middle, over the lamp, and dying away to the ends; and a little of it on the rubber round it.
    const auto full = light.withBrightness (1.0f);
    const auto along = [&] (juce::Rectangle<float> r, juce::Colour middle, float ends)
    {
        juce::ColourGradient fade (middle.withMultipliedAlpha (ends), r.getX(), 0.0f, middle.withMultipliedAlpha (ends), r.getRight(), 0.0f, false);
        fade.addColour (0.5, middle);
        g.setGradientFill (fade);
        g.fillRect (r);
    };
    for (int i = 3; i > 0; --i)
        along (bar.expanded (0.0f, (float) i * 1.7f), full.withAlpha (0.09f * strength), 0.15f);
    along (bar, full.withAlpha (strength), 0.45f);
    along (bar.reduced (bar.getWidth() * 0.22f, 0.7f), full.interpolatedWith (juce::Colours::white, 0.75f).withAlpha (strength * strength), 0.0f);
}

void printPanel (juce::Graphics& g, const juce::String& title, const juce::String& line)
{
    const PanelPrinter p (g, picture, ink);
    using namespace place;

    // ---- The back edge: the MIDI sockets are the host's, and take no cable
    for (const float x : midiJacks)
    {
        art::roundJackShadow (g, picture.at (x, jackRow));
        art::roundJack (g, picture.at (x, jackRow));
    }

    // ---- What the marks along the front's top edge say of the sockets behind them
    constexpr float names = 218.2f, groups = 243.4f, middle = 229.3f;
    const auto name = [&p] (const char* text, float x, int align = 0) { p.say (text, x, names, 5.0f, Face::narrowBold, ink, align); };
    const auto group = [&p] (const char* text, float x) { p.say (text, x, groups, 6.4f, Face::narrowBold); };
    name ("IN", midiJacks[0]);
    name ("OUT1", midiJacks[1]);
    name ("OUT2", midiJacks[2]);
    dots (p, midiJacks[1], middle, 30, 5);
    group ("MIDI", midiJacks[1]);
    name ("IN", syncJacks[0]);
    name ("OUT", syncJacks[1]);
    dots (p, (syncJacks[0] + syncJacks[1]) * 0.5f, middle, 18, 5);
    group ("SYNC", (syncJacks[0] + syncJacks[1]) * 0.5f);
    constexpr const char* what[] = { "MOD", "PITCH", "GATE" };
    constexpr const char* tracks[] = { "A", "B", "C" };
    for (int i = 0; i < numMelody * 3; ++i)
    {
        name (what[i % 3], socket (i) + 5.8f, 1);
        if (i % 3 < 2)
            dots (p, (socket (i) + socket (i + 1)) * 0.5f, middle, 9, 5);
        if (i % 3 == 1)
            group (tracks[i / 3], socket (i));
    }
    for (int i = 0; i < 8; ++i)
    {
        name (juce::String (i + 1).toRawUTF8(), socket (outTrig + i) + 5.8f, 1);
        if (i < 7)
            dots (p, (socket (outTrig + i) + socket (outTrig + i + 1)) * 0.5f, middle, 9, 5);
    }
    group ("D", (socket (outTrig + 3) + socket (outTrig + 4)) * 0.5f);

    // ---- The name, and ours where the original has its maker's
    p.mark (161.0f, 234.0f);
    p.say (title, 214.0f, 230.0f, 12.6f, Face::square, ink, 1);
    p.say (line, 214.0f, 243.0f, 5.8f, Face::narrow, ink, 1);

    // ---- The two knobs that have names
    p.say ("TEMPO", knobs[knobTempo], 331.5f, 6.8f, Face::narrowBold);
    p.say ("SWING", knobs[knobSwing], 331.5f, 6.8f, Face::narrowBold);

    // ---- The dots between keys
    const auto between = [&p] (int c) { dots (p, (column (c) + column (c + 1)) * 0.5f, keyRow, 2, 6); };
    for (const int c : { 0, 1, 2, 6, 7, 8, 11, 12 })
        between (c);
    dots (p, tracksX, 383.8f, 17, 5);
    for (int r = 0; r < 3; ++r)
    {
        const float y = row (r) + rowStep * 0.5f;
        dots (p, tracksX, y, 17, 2);
        for (const int c : { 4, 12 })
            dots (p, column (c) + columnStep * 1.5f, y, 81, 2);
    }
    for (const int c : { 4, 5, 6, 12, 13, 14 })
        dots (p, (column (c) + column (c + 1)) * 0.5f, (row (0) + row (3)) * 0.5f, 2, 65);

    // ---- What the pads are with SHIFT
    constexpr const char* legends[] = { "REVERSE", "BOUNCE", "STOCH.", "RAND.", "1/32", "1/16", "1/8", "1/4", "TRIPLETS", "RESYNC.", "POLYRHYTHM", "CLEAR" };
    const auto legend = [&p] (const char* text, float x) { p.say (text, x, legendRow, 6.6f, Face::narrowBold); };
    const auto widthOf = [&p] (const char* text) { return p.lineOf (text, 6.6f, Face::narrowBold).getBoundingBox (0, -1, true).getWidth() / picture.scaleX; };
    legend ("MUTE", tracksX);
    legend ("D SUB-TRACKS 1-16", column (0) + columnStep * 1.5f);
    const float half = widthOf ("D SUB-TRACKS 1-16") * 0.5f + 7.0f, centre = column (0) + columnStep * 1.5f;
    p.line ({ { column (0) - 26, legendRow }, { centre - half, legendRow } }, ink, 1.0f);
    p.line ({ { centre + half, legendRow }, { column (3) + 26, legendRow } }, ink, 1.0f);
    for (int i = 0; i < 12; ++i)
    {
        legend (legends[i], column (i + 4));
        if (i == 3 || i == 8 || i >= 10)
            continue;
        p.line ({ { column (i + 4) + widthOf (legends[i]) * 0.5f + 5, legendRow }, { column (i + 5) - widthOf (legends[i + 1]) * 0.5f - 5, legendRow } }, ink, 1.0f);
    }
    p.line ({ { 1137, keyRow }, { 1144, keyRow }, { 1144, legendRow }, { 1137, legendRow } }, ink, 1.0f); // SHIFT, and what it reaches
}
} // namespace omega::sq64
