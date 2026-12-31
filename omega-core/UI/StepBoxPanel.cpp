#include "UI/StepBoxPanel.h"

namespace omega::ui
{
// A mark every 15 degrees with every second one long, or a dot every 30, over the knob's travel.
void StepBoxPrinter::marks (float px, float py, Marks kind) const
{
    const auto middle = at (px, py);
    for (int i = -10; i <= 10; ++i)
    {
        const float a = juce::MathConstants<float>::pi * (float) i / 12.0f;
        const juce::Point<float> out (std::sin (a), -std::cos (a));
        const bool wide = i % 2 == 0;
        if (kind == Marks::dots)
        {
            if (wide)
                dot (middle + out * 56.0f, 2.8f);
            continue;
        }
        g.setColour (c.ink);
        const float from = kind == Marks::big ? 52.0f : wide ? 35.5f : 36.0f, reach = kind == Marks::big ? (wide ? 10.0f : 5.0f) : wide ? 6.5f : 3.5f;
        g.drawLine ({ middle + out * from, middle + out * (from + reach) }, wide ? 1.5f : 1.1f);
    }
}

void StepBoxPrinter::boxed (const juce::String& text, float px, float py, float w, float h, float capitals) const
{
    solid (px - w * 0.5f, py - h * 0.5f, px + w * 0.5f, py + h * 0.5f, 3.0f, c.ink);
    say (text, px, py, capitals, Face::wide, c.paper);
}

void StepBoxPrinter::sockets (std::initializer_list<const char*> names) const
{
    int i = 0;
    for (const auto* name : names)
    {
        const float sx = socketX (i);
        const auto tip = at (sx, 188);
        const float up = i++ == 0 ? -1.0f : 1.0f;
        juce::Path arrow;
        arrow.addTriangle (tip.x, tip.y - 2.6f * up, tip.x - 3.0f, tip.y + 2.4f * up, tip.x + 3.0f, tip.y + 2.4f * up);
        g.setColour (c.ink);
        g.fillPath (arrow);
        say (name, sx, 295, 14);
    }
}

void StepBoxPrinter::headings (const char* second) const
{
    for (const auto& [l, r] : { std::pair { 30.0f, 293.0f }, { 313.0f, 550.0f }, { 560.0f, 944.0f }, { 964.0f, 1448.0f }, { 1961.0f, 2194.0f }, { 2213.0f, 2477.0f } })
        frame (l, 430, r, 472);
    solid (559, 429, 674, 473, 4.0f, c.ink);
    say ("TEMPO", 161, 451, 19);
    say (second, 431, 451, 19);
    say ("TRACK", 617, 451, 19, Face::wide, c.paper);
    say ("INSTRUMENT", 808, 451, 19);
    say ("MODE", 1206, 451, 19);
    say ("DISTORTION", 2077, 451, 19);
    say ("VOLUME", 2345, 451, 19);
    for (const float lx : { 303.0f, 954.0f, 1458.0f, 1951.0f, 2203.0f })
        line ({ { lx, 430 }, { lx, 735 } });
    say ("SLOW", 54, 722, 14, Face::wideThin, c.ink);
    say ("FAST", 252, 722, 14, Face::wideThin, c.ink);
    say ("MIN", 2258, 722, 14, Face::wideThin, c.ink);
    say ("MAX", 2446, 722, 14, Face::wideThin, c.ink);
}

void StepBoxPrinter::mode() const
{
    // MODE: four places, two for whole songs and two for one pattern.
    boxed ("WRITE", 1275, 525, 82, 27, 15);
    boxed ("PLAY", 1300, 585, 68, 27, 15);
    boxed ("TRACK", 1399, 555, 88, 27, 15);
    line ({ { 1316, 525 }, { 1345, 525 }, { 1345, 585 }, { 1334, 585 } });
    line ({ { 1345, 555 }, { 1356, 555 } });
    say ("PLAY", 1291, 653, 15);
    say ("WRITE", 1267, 712, 15);
    say ("PATTERN", 1402, 682, 15);
    line ({ { 1326, 653 }, { 1337, 653 }, { 1337, 712 }, { 1308, 712 } });
    line ({ { 1337, 682 }, { 1348, 682 } });
}

void StepBoxPrinter::name() const
{
    g.setColour (c.ink);
    g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 44.0f, juce::Font::plain)));
    g.drawText ("omega", juce::Rectangle<float> (220.0f, 60.0f).withCentre (at (1705, 625)), juce::Justification::centred, false);
}

void StepBoxPrinter::groove() const
{
    line ({ { 0, 757 }, { 2507, 757 } }, c.ink.withAlpha (0.45f), 1.0f);
    line ({ { 0, 761 }, { 2507, 761 } }, juce::Colours::white.withAlpha (0.45f), 1.0f);
}

void StepBoxPrinter::notes() const
{
    const auto font = juce::Font (juce::FontOptions ("Segoe UI Symbol", 21.0f, juce::Font::plain));
    const auto note = [&] (float step, float row, bool quarter, float size)
    {
        const auto middle = at (firstKey + keyPitch * step + 5.0f, row);
        g.setColour (c.paper);
        g.setFont (font.withHeight (21.0f * size));
        g.drawText (juce::String::charToString (quarter ? 0x2669 : 0x266a), juce::Rectangle<float> (24.0f, 24.0f).withCentre (middle), juce::Justification::centred, false);
    };
    const auto arc = [&] (float from, float to, float end, float row)
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.reduceClipRegion (box (0.0f, row - 24.0f, end, row + 24.0f).toNearestInt());
        juce::Path q;
        q.startNewSubPath (at (keyX (0) + keyPitch * from + 24.0f, row - 5.0f));
        q.quadraticTo (at (keyX (0) + keyPitch * (from + to) * 0.5f, row - 20.0f), at (keyX (0) + keyPitch * to - 12.0f, row - 5.0f));
        g.setColour (c.paper);
        g.strokePath (q, juce::PathStrokeType (1.6f));
    };
    // Threes: one to every second step, then one to a step.
    for (const auto& [row, stride] : { std::pair { 802.0f, 2 }, std::pair { 852.0f, 1 } })
        for (int start = 0; start < 16; start += 3 * stride)
        {
            for (int i = 0; i < 3 && start + i * stride < 16; ++i)
                note ((float) (start + i * stride), row, false, i == 1 ? 0.85f : 1.0f);
            arc ((float) start, (float) (start + 2 * stride), 2207.0f, row);
        }
    for (int step = 0; step < 16; step += 8)
        note ((float) step, 902.0f, true, 1.0f);
    for (int step = 0; step < 16; step += 4)
        note ((float) step, 952.0f, true, 1.0f);
}

void StepBoxPrinter::keyArea() const
{
    // Left: CLEAR and START/STOP, both for a random pattern.
    frame (36, 781, 277, 975, 5.0f);
    frame (44, 791, 110, 825, 0.0f, c.ink, 1.2f);
    say ("D.C.", 77, 808, 17, Face::serif, c.ink);
    frame (119, 791, 268, 825, 0.0f, c.ink, 1.2f);
    say ("BAR RESET", 194, 808, 18, Face::narrow, c.ink);
    say ("CLEAR", 156, 866, 19, Face::narrow, c.ink);
    dot (at (224, 934), 2.8f);
    line ({ { 224, 934 }, { 240, 934 }, { 240, 964 } });
    solid (202, 975, 278, 1009, 0.0f, c.paper);
    frame (203, 976, 277, 1008, 0.0f, c.ink, 1.2f);
    say ("RAND", 240, 992, 19, Face::narrow, c.ink);
    line ({ { 243, 1024 }, { 243, 1097 }, { 228, 1097 } }, c.paper);
    dot (at (228, 1097), 2.8f, c.paper);
    say ("START / STOP", 159, 1191, 19, Face::narrow, c.paper);

    // Right: PATTERN GROUP and TAP, both for SYNC.
    frame (2230, 781, 2472, 975, 5.0f);
    frame (2317, 791, 2384, 825, 0.0f, c.ink, 1.2f);
    say ("S", 2350, 808, 17, Face::serif, c.ink);
    line ({ { 2338, 818 }, { 2363, 798 } }, c.ink, 1.0f);
    dot (at (2341, 803), 1.1f);
    dot (at (2360, 813), 1.1f);
    say ("I", 2269, 850, 18, Face::narrow, c.ink);
    say ("II", 2437, 850, 18, Face::narrow, c.ink);
    say ("PATTERN GROUP", 2350, 884, 18, Face::narrow, c.ink);
    dot (at (2282, 934), 2.8f);
    line ({ { 2282, 934 }, { 2266, 934 }, { 2266, 964 } });
    solid (2229, 975, 2305, 1009, 0.0f, c.paper);
    frame (2230, 976, 2304, 1008, 0.0f, c.ink, 1.2f);
    say ("SYNC", 2267, 992, 19, Face::narrow, c.ink);
    line ({ { 2265, 1024 }, { 2265, 1097 }, { 2280, 1097 } }, c.paper);
    dot (at (2280, 1097), 2.8f, c.paper);
    frame (2315, 997, 2382, 1030, 0.0f, c.paper, 1.2f);
    say ("D.S.", 2349, 1014, 17, Face::serif, c.paper);
    frame (2261, 1176, 2435, 1207, 0.0f, c.paper, 1.2f);
    say ("WRITE / NEXT", 2348, 1192, 19, Face::narrow, c.paper);
    say ("TAP", 2348, 1227, 18, Face::narrow, c.paper);
    say ("STEP RESET", 2348, 1253, 18, Face::narrow, c.paper);

    // SCALE: from each place of its switch to a row of bars.
    const float rows[] = { 951, 901, 851, 801 }, places[] = { 916, 890, 866, 841 };
    for (int i = 0; i < 4; ++i)
    {
        say (juce::String (i + 1), 301, places[i], 16, Face::narrow, c.ink);
        dot (at (318, places[i]), 1.7f);
        const float bend = i == 0 || i == 3 ? 391.0f : 389.0f;
        line ({ { 377, places[i] }, { 384, places[i] }, { bend, rows[i] }, { 399, rows[i] } });
    }
    say ("SCALE", 347, 987, 17, Face::narrow, c.ink);
    say ("FUNCTION", 347, 1012, 17, Face::narrow, c.ink);

    // A frame round the scale switch and FUNCTION, and one round each step key; every fourth line is heavy.
    {
        juce::Path column;
        column.startNewSubPath (at (407, 975));
        column.lineTo (at (407, 795));
        column.quadraticTo (at (407, 781), at (396, 781));
        column.lineTo (at (298, 781));
        column.quadraticTo (at (287, 781), at (287, 795));
        column.lineTo (at (287, 1240));
        g.setColour (c.ink);
        g.strokePath (column, juce::PathStrokeType (1.4f));
    }
    for (int i = 0; i < 16; ++i)
    {
        const float l = keyX (i) - keyPitch * 0.5f, r = l + keyPitch;
        juce::Path cell;
        cell.startNewSubPath (at (l, 973));
        cell.lineTo (at (l, 1150));
        cell.quadraticTo (at (l, 1165), at (l + 12, 1165));
        cell.lineTo (at (r - 12, 1165));
        cell.quadraticTo (at (r, 1165), at (r, 1150));
        cell.lineTo (at (r, 973));
        g.setColour (c.ink);
        g.strokePath (cell, juce::PathStrokeType (1.3f));
        if (i % 4 == 0 && i > 0)
            g.fillRect (juce::Rectangle<float> (3.6f, y (1165) - y (973)).withCentre ({ x (l), (y (973) + y (1165)) * 0.5f }));
        say (juce::String (i + 1), keyX (i), 1191, 17, Face::narrow, c.ink);
    }
    const char* sync[] = { "INT", "MIDI", "USB", "TRIG", "1PPS", "2PPQ", "24PPQ", "48PPQ" };
    for (int i = 0; i < 8; ++i)
        say (sync[i], keyX (i), 986, 14, Face::narrow, c.small);
    notes();

    frame (292, 1177, 424, 1206);
    say ("LAST STEP", 357, 1192, 17, Face::narrow, c.ink);
    line ({ { 424, 1187 }, { 436, 1187 }, { 436, 1180 }, { 450, 1192 }, { 436, 1204 }, { 436, 1197 }, { 424, 1197 } }, c.ink, 1.2f);
    frame (287, 1217, 2219, 1271);
    solid (308, 1228, 392, 1260);
    say ("BAR", 349, 1244, 22, Face::narrow, c.paper);
    solid (390, 1240, 410, 1248, 0.0f);
    juce::Path arrow;
    arrow.addTriangle (at (406, 1231), at (424, 1244), at (406, 1257));
    g.setColour (c.ink);
    g.fillPath (arrow);
}

void StepBoxPrinter::barWord (int key, bool chosen) const
{
    static const char* words[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "100", "200", "CPY", "PST", "DEL", "INS" };
    g.setColour (chosen ? c.chosen : c.ink);
    g.fillRoundedRectangle (barBox (key), 3.0f);
    say (words[key], keyX (key), 1244.0f, key < 10 ? 22.0f : 20.0f, Face::narrow, c.paper);
}

void StepBoxPrinter::lip (const juce::String& words, juce::Colour letter) const
{
    // Letters pressed into the sloping front edge: lit below, dark above.
    const auto letters = juce::StringArray::fromTokens (words, " ", {});
    for (int i = 0; i < letters.size(); ++i)
    {
        const float lx = 1253.0f + 250.0f * ((float) i - (float) (letters.size() - 1) * 0.5f);
        say (letters[i], lx + 1.0f, 1328.5f, 44, Face::name, juce::Colours::white.withAlpha (0.22f));
        say (letters[i], lx - 1.0f, 1325.0f, 44, Face::name, juce::Colours::black.withAlpha (0.30f));
        say (letters[i], lx, 1326.5f, 44, Face::name, letter);
    }
}

// ---- The controls

StepKeyPanel::Layout StepBoxPanel::keysLayout (juce::Colour stepKeys, juce::Colour otherKeys, void (*paintBarWord) (juce::Graphics&, int, bool))
{
    Layout l;
    l.picture = picture;
    l.clear = { 156, 933 };
    l.start = { 156, keyRow };
    l.startLamp = { 156, lampRow };
    l.group = { 2350, 933 };
    l.groupOne = { 2298, 849 };
    l.groupTwo = { 2402, 849 };
    l.tap = { 2350, keyRow };
    l.scale = { 350, 878 };
    l.function = { 350, keyRow };
    l.randWord = Box::leftTopRightBottom (202, 974, 278, 1010);
    l.syncWord = Box::leftTopRightBottom (2229, 974, 2305, 1010);
    l.lastStepWord = Box::leftTopRightBottom (292, 1177, 440, 1207);
    l.firstKey = firstKey;
    l.keyPitch = keyPitch;
    l.lampRow = lampRow;
    l.keyRow = keyRow;
    l.barBox = barBox;
    l.paintBarWord = paintBarWord;
    std::fill (std::begin (l.keys), std::end (l.keys), stepKeys);
    l.functionKey = stepKeys;
    l.clearKey = l.startKey = l.groupKey = l.tapKey = otherKeys;
    return l;
}

namespace
{
constexpr int smallKnob = 58, bigKnob = 89; // the space for each; the knob fills 93 % of it
constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
} // namespace

PanelKnob& StepBoxPanel::place (const char* id, float px, float py, bool big)
{
    const auto c = spot ({ px, py });
    auto& k = knob (id, {}, c.x, c.y, big ? bigKnob : smallKnob);
    k.setBody (OmegaLookAndFeel::Body::facet);
    k.setTravel (210.0f * degree, 510.0f * degree); // from the first printed mark to the last
    return k;
}

void StepBoxPanel::addKnobs (std::initializer_list<const char*> small)
{
    size_t i = 0;
    for (const auto* id : small)
        place (id, StepBoxPrinter::knobs[i++], StepBoxPrinter::knobRow, false);
    place ("tempo", 155, StepBoxPrinter::bigRow, true);
    place ("volume", 2350, StepBoxPrinter::bigRow, true);
    const auto power = spot ({ 1705, 450 });
    lamp (power.x, power.y, powerLight, [] { return true; }, 14);
}

PanelKnob& StepBoxPanel::addInstrumentKnob (float fromDegrees, float toDegrees)
{
    auto& k = place ("instrument", 755, StepBoxPrinter::bigRow, true);
    k.setBody (OmegaLookAndFeel::Body::bar);
    k.setTravel (fromDegrees * degree, toDegrees * degree);
    return k;
}

// The parameter has the two TRACK places last, but on the panel they are the first two.
void StepBoxPanel::addModeKnob()
{
    word (Box::leftTopRightBottom (1230, 508, 1340, 541), [] { return trackWriteHint(); }, [this] { setChoice ("mode", 3); });
    word (Box::leftTopRightBottom (1262, 570, 1340, 602), [] { return trackPlayHint(); }, [this] { setChoice ("mode", 2); });
    word (Box::leftTopRightBottom (1262, 638, 1450, 668), [] { return juce::String ("PATTERN PLAY: the 16 keys choose which pattern plays"); }, [this] { setChoice ("mode", 0); });
    word (Box::leftTopRightBottom (1230, 696, 1330, 728), [] { return juce::String ("PATTERN WRITE: the 16 keys put steps in for the instrument chosen"); }, [this] { setChoice ("mode", 1); });
    auto& m = place ("mode", 1154, StepBoxPrinter::bigRow, true);
    m.setBody (OmegaLookAndFeel::Body::bar);
    m.setTravel (410.0f * degree, 490.0f * degree);
    m.setStops ({ 0.675, 1.0, 0.325, 0.0 });
}

void StepBoxPanel::addSockets (const PatchBay& bay, const char* in, std::array<const char*, 4> outs)
{
    const auto across = [] (int i) { return (double) picture.x (socketX (i)); };
    const double down = picture.y (240);
    patchBay (bay, { { in, false, across (0), down, true }, { outs[0], true, across (1), down, true }, { outs[1], true, across (2), down, true },
                     { outs[2], true, across (3), down, true }, { outs[3], true, across (4), down, true } }, false);
    setRoundJacks();
}
} // namespace omega::ui
