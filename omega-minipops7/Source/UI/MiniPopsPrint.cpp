#include "UI/MiniPopsPrint.h"

#include "Sequencer/PatternEditing.h"

namespace omega::minipops7::print
{
namespace
{
enum class Face { wide, wideThin, narrow, narrowThin, name, serif };

// A face at the size that makes its capitals so many picture pixels high.
juce::Font fontOf (Face face, float capitals)
{
    const float cap = capitals * partScale;
    const auto make = [cap] (const char* family, float capShare, float stretch, int style)
    {
        return juce::Font (juce::FontOptions (family, cap / capShare, style).withHorizontalScale (stretch));
    };
    switch (face)
    {
        case Face::wide:       return make ("Arial", 0.640f, 1.02f, juce::Font::bold);
        case Face::wideThin:   return make ("Arial", 0.640f, 1.04f, juce::Font::plain);
        case Face::narrow:     return make ("Bahnschrift", 0.65f, 1.07f, juce::Font::plain);
        case Face::narrowThin: return make ("Bahnschrift Light", 0.585f, 0.98f, juce::Font::plain);
        case Face::name:       return make ("Segoe UI Semibold", 0.526f, 1.12f, juce::Font::plain);
        case Face::serif:      break;
    }
    return make ("Times New Roman", 0.575f, 1.0f, juce::Font::italic);
}

struct Printer
{
    juce::Graphics& g;

    // Middle of the text at px, py; align -1 ends there, +1 starts there.
    void say (const juce::String& text, float px, float py, float capitals, Face face = Face::wide, juce::Colour colour = ink, int align = 0) const
    {
        const auto font = fontOf (face, capitals);
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (font, text, 0.0f, 0.0f);
        const float width = glyphs.getBoundingBox (0, -1, true).getWidth();
        const auto c = at (px, py);
        const float left = align < 0 ? c.x - width : align > 0 ? c.x : c.x - width * 0.5f;
        glyphs.moveRangeOfGlyphs (0, -1, left, c.y + capitals * partScale * 0.5f);
        g.setColour (colour);
        glyphs.draw (g);
    }
    void frame (float l, float t, float r, float b, float corner = 4.0f, juce::Colour colour = ink, float thick = 1.4f) const
    {
        g.setColour (colour);
        g.drawRoundedRectangle (box (l, t, r, b), corner, thick);
    }
    void solid (float l, float t, float r, float b, float corner = 3.0f, juce::Colour colour = ink) const
    {
        g.setColour (colour);
        g.fillRoundedRectangle (box (l, t, r, b), corner);
    }
    void line (std::initializer_list<juce::Point<float>> points, juce::Colour colour = ink, float thick = 1.3f) const
    {
        juce::Path p;
        p.startNewSubPath (at (points.begin()->x, points.begin()->y));
        for (const auto& q : points)
            p.lineTo (at (q.x, q.y));
        g.setColour (colour);
        g.strokePath (p, juce::PathStrokeType (thick, juce::PathStrokeType::mitered));
    }
    void dot (juce::Point<float> middle, float radius, juce::Colour colour = ink) const
    {
        g.setColour (colour);
        g.fillEllipse (juce::Rectangle<float> (2.0f * radius, 2.0f * radius).withCentre (middle));
    }
    void boxed (const juce::String& text, float px, float py, float w, float h, float capitals) const
    {
        solid (px - w * 0.5f, py - h * 0.5f, px + w * 0.5f, py + h * 0.5f);
        say (text, px, py, capitals, Face::wide, paper);
    }
    // Round a knob: a mark every 15 degrees with every second one long, or a dot every 30, over the knob's travel.
    void marks (float px, float py, bool dots) const
    {
        const auto c = at (px, py);
        for (int i = -10; i <= 10; ++i)
        {
            const float a = juce::MathConstants<float>::pi * (float) i / 12.0f;
            const juce::Point<float> out (std::sin (a), -std::cos (a));
            if (dots)
            {
                if (i % 2 == 0)
                    dot (c + out * 56.0f, 2.8f);
                continue;
            }
            g.setColour (ink);
            g.drawLine ({ c + out * (i % 2 == 0 ? 35.5f : 36.0f), c + out * (i % 2 == 0 ? 42.0f : 39.5f) }, i % 2 == 0 ? 1.5f : 1.1f);
        }
    }
};

void paintNotes (const Printer& p)
{
    const auto font = juce::Font (juce::FontOptions ("Segoe UI Symbol", 21.0f, juce::Font::plain));
    const auto note = [&] (float step, float row, bool quarter, float size)
    {
        const auto c = at (firstKey + keyPitch * step + 5.0f, row);
        p.g.setColour (paper);
        p.g.setFont (font.withHeight (21.0f * size));
        p.g.drawText (juce::String::charToString (quarter ? 0x2669 : 0x266a), juce::Rectangle<float> (24.0f, 24.0f).withCentre (c), juce::Justification::centred, false);
    };
    const auto arc = [&] (float from, float to, float end, float row)
    {
        juce::Graphics::ScopedSaveState saved (p.g);
        p.g.reduceClipRegion (box (0.0f, row - 24.0f, end, row + 24.0f).toNearestInt());
        juce::Path q;
        q.startNewSubPath (at (keyX (0) + keyPitch * from + 24.0f, row - 5.0f));
        q.quadraticTo (at (keyX (0) + keyPitch * (from + to) * 0.5f, row - 20.0f), at (keyX (0) + keyPitch * to - 12.0f, row - 5.0f));
        p.g.setColour (paper);
        p.g.strokePath (q, juce::PathStrokeType (1.6f));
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

void paintTop (const Printer& p, const juce::String& title)
{
    p.frame (68, 84, 444, 165, 7.0f, ink, 1.7f);
    p.say (title, 256, 125, 38, Face::name);
    p.say ("ANALOG DRUM MACHINE", 2151, 129, 30, Face::narrow, orange);
    p.say ("QUIJADA", 255, 197, 19);
    p.say ("GUIRO", 655, 197, 19);
    p.say ("PITCH", 156, 225, 15);
    p.say ("LEVEL", 355, 225, 15);
    p.say ("PITCH", 555, 225, 15);
    p.say ("LEVEL", 754, 225, 15);
    p.say ("TAMBOURINE", 954, 224, 19);
    p.say ("BALANCE", 1153, 224, 19);
    p.say ("DISTORTION", 1951, 224, 19);
    p.say ("TONE", 2152, 224, 19);
    p.say ("LEVEL", 2350, 224, 19);
    for (const float kx : { 156.0f, 355.0f, 555.0f, 754.0f, 954.0f, 1153.0f, 1951.0f, 2152.0f, 2350.0f })
        p.marks (kx, 334, false);
    p.marks (155, 618, true);
    p.marks (2350, 618, true);

    // The sockets: an arrow in or out over each, its name under it.
    const char* names[] = { "SYNC IN", "QUIJADA", "GUIRO", "TAMB", "PHONES" };
    for (int i = 0; i < 5; ++i)
    {
        const float sx = 1311.0f + 120.8f * (float) i;
        const auto c = at (sx, 188);
        const float up = i == 0 ? -1.0f : 1.0f;
        juce::Path arrow;
        arrow.addTriangle (c.x, c.y - 2.6f * up, c.x - 3.0f, c.y + 2.4f * up, c.x + 3.0f, c.y + 2.4f * up);
        p.g.setColour (ink);
        p.g.fillPath (arrow);
        p.say (names[i], sx, 295, 14);
    }
    p.say ("VOICE OUT", 1553, 324, 19);
}

void paintMiddle (const Printer& p)
{
    for (const auto& [l, r] : { std::pair { 30.0f, 293.0f }, { 313.0f, 550.0f }, { 560.0f, 944.0f }, { 964.0f, 1448.0f }, { 1961.0f, 2194.0f }, { 2213.0f, 2477.0f } })
        p.frame (l, 430, r, 472);
    p.solid (559, 429, 674, 473, 4.0f);
    p.say ("TEMPO", 161, 451, 19);
    p.say ("DRUM VARIANT", 431, 451, 19);
    p.say ("TRACK", 617, 451, 19, Face::wide, paper);
    p.say ("INSTRUMENT", 808, 451, 19);
    p.say ("MODE", 1206, 451, 19);
    p.say ("DISTORTION", 2077, 451, 19);
    p.say ("VOLUME", 2345, 451, 19);
    for (const float lx : { 303.0f, 954.0f, 1458.0f, 1951.0f, 2203.0f })
        p.line ({ { lx, 430 }, { lx, 735 } });
    p.say ("SLOW", 54, 722, 14, Face::wideThin);
    p.say ("FAST", 252, 722, 14, Face::wideThin);
    p.say ("MIN", 2258, 722, 14, Face::wideThin);
    p.say ("MAX", 2446, 722, 14, Face::wideThin);
    p.say ("2", 429, 516, 14);
    p.say ("1", 429, 722, 14);
    p.say ("ON", 2078, 516, 14);
    p.say ("OFF", 2078, 722, 14);

    // MODE: four places, two for whole songs and two for one pattern.
    p.boxed ("WRITE", 1275, 525, 82, 27, 15);
    p.boxed ("PLAY", 1300, 585, 68, 27, 15);
    p.boxed ("TRACK", 1399, 555, 88, 27, 15);
    p.line ({ { 1316, 525 }, { 1345, 525 }, { 1345, 585 }, { 1334, 585 } });
    p.line ({ { 1345, 555 }, { 1356, 555 } });
    p.say ("PLAY", 1291, 653, 15);
    p.say ("WRITE", 1267, 712, 15);
    p.say ("PATTERN", 1402, 682, 15);
    p.line ({ { 1326, 653 }, { 1337, 653 }, { 1337, 712 }, { 1308, 712 } });
    p.line ({ { 1337, 682 }, { 1348, 682 } });

    p.g.setColour (ink);
    p.g.setFont (juce::Font (juce::FontOptions ("Segoe UI", 44.0f, juce::Font::plain)));
    p.g.drawText ("omega", juce::Rectangle<float> (220.0f, 60.0f).withCentre (at (1705, 625)), juce::Justification::centred, false);

    // The groove across the case.
    p.line ({ { 0, 757 }, { 2507, 757 } }, ink.withAlpha (0.45f), 1.0f);
    p.line ({ { 0, 761 }, { 2507, 761 } }, juce::Colours::white.withAlpha (0.45f), 1.0f);
}

void paintKeysArea (const Printer& p)
{
    // Left: CLEAR and START/STOP, both for a random pattern.
    p.frame (36, 781, 277, 975, 5.0f);
    p.frame (44, 791, 110, 825, 0.0f, ink, 1.2f);
    p.say ("D.C.", 77, 808, 17, Face::serif);
    p.frame (119, 791, 268, 825, 0.0f, ink, 1.2f);
    p.say ("BAR RESET", 194, 808, 18, Face::narrow);
    p.say ("CLEAR", 156, 866, 19, Face::narrow);
    p.dot (at (224, 934), 2.8f);
    p.line ({ { 224, 934 }, { 240, 934 }, { 240, 964 } });
    p.solid (202, 975, 278, 1009, 0.0f, paper);
    p.frame (203, 976, 277, 1008, 0.0f, ink, 1.2f);
    p.say ("RAND", 240, 992, 19, Face::narrow);
    p.line ({ { 243, 1024 }, { 243, 1097 }, { 228, 1097 } }, paper);
    p.dot (at (228, 1097), 2.8f, paper);
    p.say ("START / STOP", 159, 1191, 19, Face::narrow, paper);

    // Right: PATTERN GROUP and TAP, both for SYNC.
    p.frame (2230, 781, 2472, 975, 5.0f);
    p.frame (2317, 791, 2384, 825, 0.0f, ink, 1.2f);
    p.say ("S", 2350, 808, 17, Face::serif);
    p.line ({ { 2338, 818 }, { 2363, 798 } }, ink, 1.0f);
    p.dot (at (2341, 803), 1.1f);
    p.dot (at (2360, 813), 1.1f);
    p.say ("I", 2269, 850, 18, Face::narrow);
    p.say ("II", 2437, 850, 18, Face::narrow);
    p.say ("PATTERN GROUP", 2350, 884, 18, Face::narrow);
    p.dot (at (2282, 934), 2.8f);
    p.line ({ { 2282, 934 }, { 2266, 934 }, { 2266, 964 } });
    p.solid (2229, 975, 2305, 1009, 0.0f, paper);
    p.frame (2230, 976, 2304, 1008, 0.0f, ink, 1.2f);
    p.say ("SYNC", 2267, 992, 19, Face::narrow);
    p.line ({ { 2265, 1024 }, { 2265, 1097 }, { 2280, 1097 } }, paper);
    p.dot (at (2280, 1097), 2.8f, paper);
    p.frame (2315, 997, 2382, 1030, 0.0f, paper, 1.2f);
    p.say ("D.S.", 2349, 1014, 17, Face::serif, paper);
    p.frame (2261, 1176, 2435, 1207, 0.0f, paper, 1.2f);
    p.say ("WRITE / NEXT", 2348, 1192, 19, Face::narrow, paper);
    p.say ("TAP", 2348, 1227, 18, Face::narrow, paper);
    p.say ("STEP RESET", 2348, 1253, 18, Face::narrow, paper);

    // SCALE: from each place of its switch to a row of bars.
    const float rows[] = { 951, 901, 851, 801 }, places[] = { 916, 890, 866, 841 };
    for (int i = 0; i < 4; ++i)
    {
        p.say (juce::String (i + 1), 301, places[i], 16, Face::narrow);
        p.dot (at (318, places[i]), 1.7f);
        const float bend = i == 0 || i == 3 ? 391.0f : 389.0f;
        p.line ({ { 377, places[i] }, { 384, places[i] }, { bend, rows[i] }, { 399, rows[i] } });
    }
    p.say ("SCALE", 347, 987, 17, Face::narrow);
    p.say ("FUNCTION", 347, 1012, 17, Face::narrow);

    // A frame round the scale switch and FUNCTION, and one round each step key; every fourth line is heavy.
    {
        juce::Path column;
        column.startNewSubPath (at (407, 975));
        column.lineTo (at (407, 795));
        column.quadraticTo (at (407, 781), at (396, 781));
        column.lineTo (at (298, 781));
        column.quadraticTo (at (287, 781), at (287, 795));
        column.lineTo (at (287, 1240));
        p.g.setColour (ink);
        p.g.strokePath (column, juce::PathStrokeType (1.4f));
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
        p.g.setColour (ink);
        p.g.strokePath (cell, juce::PathStrokeType (1.3f));
        if (i % 4 == 0 && i > 0)
            p.g.fillRect (juce::Rectangle<float> (3.6f, y (1165) - y (973)).withCentre ({ x (l), (y (973) + y (1165)) * 0.5f }));
        p.say (juce::String (i + 1), keyX (i), 1191, 17, Face::narrow);
    }
    const char* sync[] = { "INT", "MIDI", "USB", "TRIG", "1PPS", "2PPQ", "24PPQ", "48PPQ" };
    for (int i = 0; i < 8; ++i)
        p.say (sync[i], keyX (i), 986, 14, Face::narrow, orange);
    paintNotes (p);

    p.frame (292, 1177, 424, 1206);
    p.say ("LAST STEP", 357, 1192, 17, Face::narrow);
    p.line ({ { 424, 1187 }, { 436, 1187 }, { 436, 1180 }, { 450, 1192 }, { 436, 1204 }, { 436, 1197 }, { 424, 1197 } }, ink, 1.2f);
    p.frame (287, 1217, 2219, 1271);
    p.solid (308, 1228, 392, 1260);
    p.say ("BAR", 349, 1244, 22, Face::narrow, paper);
    p.solid (390, 1240, 410, 1248, 0.0f);
    juce::Path arrow;
    arrow.addTriangle (at (406, 1231), at (424, 1244), at (406, 1257));
    p.g.setColour (ink);
    p.g.fillPath (arrow);
}
} // namespace

juce::Rectangle<float> barBox (int key) { return box (keyX (key) - 32.0f, 1228.0f, keyX (key) + 32.0f, 1260.0f); }

void paintBarWord (juce::Graphics& g, int key, bool chosen)
{
    static const char* words[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "100", "200", "CPY", "PST", "DEL", "INS" };
    const Printer p { g };
    g.setColour (chosen ? orange : ink);
    g.fillRoundedRectangle (barBox (key), 3.0f);
    p.say (words[key], keyX (key), 1244.0f, key < 10 ? 22.0f : 20.0f, Face::narrow, paper);
}

void paint (juce::Graphics& g, const juce::String& title, const juce::String& lip)
{
    const Printer p { g };
    paintTop (p, title);
    paintMiddle (p);

    // INSTRUMENT: the thirteen numbers round the knob, and what each is.
    struct Place { float nx, ny, px, py; };
    static constexpr Place places[numInstruments] = {
        { 627, 618, 591, 618 }, { 630, 585, 594, 585 }, { 641, 554, 606, 554 }, { 662, 527, 628, 527 }, { 688, 506, 628, 504 }, { 721, 494, 584, 527 },
        { 755, 491, 571, 487 }, { 788, 494, 918, 489 }, { 820, 506, 881, 505 }, { 847, 527, 882, 527 }, { 867, 554, 907, 554 }, { 878, 585, 922, 585 }, { 881, 618, 921, 618 } };
    for (int i = 0; i < numInstruments; ++i)
    {
        const auto& q = places[i];
        p.solid (q.nx - 11.5f, q.ny - 12.5f, q.nx + 11.5f, q.ny + 12.5f, 2.5f);
        p.say (juce::String (i + 1), q.nx, q.ny, i < 9 ? 16.0f : 14.0f, Face::narrow, paper);
        p.say (instruments[(size_t) i].shortName, q.px, q.py, 15, Face::wide, orange);
    }
    p.line ({ { 597, 481 }, { 700, 481 } }, ink, 1.0f);
    p.line ({ { 592, 513 }, { 614, 489 }, { 709, 489 } }, ink, 1.0f);
    p.line ({ { 652, 504 }, { 676, 504 } }, ink, 1.0f);
    p.line ({ { 800, 489 }, { 894, 489 } }, ink, 1.0f);
    p.line ({ { 832, 505 }, { 857, 505 } }, ink, 1.0f);

    paintKeysArea (p);

    // Letters pressed into the sloping front edge: lit below, dark above.
    const auto letters = juce::StringArray::fromTokens (lip, " ", {});
    for (int i = 0; i < letters.size(); ++i)
    {
        const float lx = 1253.0f + 250.0f * ((float) i - (float) (letters.size() - 1) * 0.5f);
        p.say (letters[i], lx + 1.0f, 1328.5f, 44, Face::name, juce::Colours::white.withAlpha (0.22f));
        p.say (letters[i], lx - 1.0f, 1325.0f, 44, Face::name, juce::Colours::black.withAlpha (0.30f));
        p.say (letters[i], lx, 1326.5f, 44, Face::name, juce::Colour (0xff847f66));
    }
}
} // namespace omega::minipops7::print
