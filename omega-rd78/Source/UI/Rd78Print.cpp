#include "UI/Rd78Print.h"

namespace omega::rd78::print
{
namespace
{
using omega::ui::Face;
constexpr float pi = juce::MathConstants<float>::pi;

struct Printer : omega::ui::PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, print::ink) {}

    static juce::Point<float> outwards (float degrees) { return { std::sin (degrees * pi / 180.0f), -std::cos (degrees * pi / 180.0f) }; }
    // Marks round a knob, one each `step` degrees; the distances are in the panel's own pixels, as knobs keep their shape.
    void marks (float px, float py, float from, float to, float step, float inner, float outer) const
    {
        const auto c = map.at (px, py);
        g.setColour (ink);
        for (float a = from; a <= to + 0.5f; a += step)
            g.drawLine ({ c + outwards (a) * inner, c + outwards (a) * outer }, 1.1f);
    }
    void places (float px, float py, float from, int count, float radius) const // a red dot at each place of a chooser
    {
        const auto c = map.at (px, py);
        for (int i = 0; i < count; ++i)
            dot (c + outwards (from + 30.0f * (float) i) * radius, 1.6f, red);
    }
    void around (const juce::String& text, float px, float py, float degrees, float radius, float capitals) const
    {
        const auto at = map.at (px, py) + outwards (degrees) * radius;
        say (text, (at.x - (float) omega::ui::size::cheek) / map.scaleX + map.left, at.y / map.scaleY + map.top, capitals, Face::wideThin);
    }
    void boxed (const juce::String& text, float px, float py, float w, float h, float capitals, Face face = Face::wide) const
    {
        solid (px - w * 0.5f, py - h * 0.5f, px + w * 0.5f, py + h * 0.5f, 3.0f);
        say (text, px, py, capitals, face, paper);
    }
};

void paintTop (const Printer& p, const juce::String& title, const juce::String& line, const juce::String& side)
{
    p.say (title, 48, 101, 42, Face::narrow, red, 1);
    const float after = 48.0f + p.lineOf (title, 42, Face::narrow).getBoundingBox (0, -1, true).getWidth() / picture.scaleX;
    p.say (line, std::max (241.0f, after + 40.0f), 110, 25, Face::narrowThin, ink, 1);
    p.say (side, 1635, 110, 25, Face::narrow, red, -1);

    struct Name { const char *over, *name; bool isRed = false; };
    static constexpr Name names[12] = { { "", "Bass Drum" }, { "", "Snare Drum" }, { "Clap", "Rim Shot" }, { "Cymbal", "Hi Hat", true }, { "", "Metallic Beat", true }, { "", "Maracas" },
                                        { "", "Tambourine" }, { "", "Guiro" }, { "Clave", "Cow Bell" }, { "L. Conga", "L.H. Bongo" }, { "", "Accent" }, { "", "Balance" } };
    for (int i = 0; i < 12; ++i)
    {
        p.say (names[i].over, knobs[i], 160, 15.5f, Face::narrowThin, names[i].isRed ? red : ink);
        p.say (names[i].name, knobs[i], 189, 17, Face::narrowThin, names[i].isRed ? red : ink);
        p.marks (knobs[i], knobRow, -150, 150, 30, 30.0f, 34.5f);
    }
    p.say ("ADD VOICE", 1159, 139, 14);
    p.line ({ { 1080, 176 }, { 1080, 163 }, { 1239, 163 }, { 1239, 176 } });
    p.line ({ { 1159, 150 }, { 1159, 163 } });

    // The sockets, an arrow in or out over each.
    const char* over[] = { "IN", "OUT", "PHONES" };
    for (int i = 0; i < 3; ++i)
    {
        const float x = 1762.0f + 83.7f * (float) i;
        p.say (over[i], x, 78, 13);
        const auto c = p.map.at (x, 95);
        const float up = i == 0 ? -1.0f : 1.0f;
        juce::Path arrow;
        arrow.addTriangle (c.x, c.y - 2.4f * up, c.x - 2.8f, c.y + 2.2f * up, c.x + 2.8f, c.y + 2.2f * up);
        p.g.setColour (ink);
        p.g.fillPath (arrow);
    }
    p.say ("SYNC", 1804, 169, 13);
    p.line ({ { 34, 326 }, { 1966, 326 } }, red, 1.4f);
}

void paintMiddle (const Printer& p)
{
    p.say ("TEMPO", 124, 346, 17);
    p.say ("VOLUME", 1875, 346, 17);
    for (const float x : { tempoX, volumeX })
    {
        p.marks (x, middleRow, -150, 150, 15, 47.0f, 50.0f);
        p.marks (x, middleRow, -150, 150, 30, 47.0f, 53.0f);
        for (int i = 0; i <= 10; ++i)
            p.around (juce::String (i), x, middleRow, -150.0f + 30.0f * (float) i, 58.5f, 12);
    }

    p.say ("VARIATION", 363, 353, 17);
    p.say ("MEASURE", 363, 376, 14);
    p.marks (measureX, middleRow, -60, 60, 30, 28.0f, 32.0f);
    const char* bars[] = { "2", "4", "8", "12", "16" };
    for (int i = 0; i < 5; ++i)
        p.around (bars[i], measureX, middleRow, -60.0f + 30.0f * (float) i, 40.0f, 13);

    // INSTRUMENT: twelve numbers round the knob, and what each is.
    p.boxed ("TRACK", 528, 353, 90, 25, 17);
    p.say ("INSTRUMENT", 650, 353, 17);
    p.places (instrumentX, middleRow, 195, 12, 32.0f);
    struct Spot { const char* name; float x, y, nameX; };
    static constexpr Spot spots[12] = { { "BD", 580, 548, 556 }, { "SD", 543, 527, 519 }, { "RS", 522, 490, 499 }, { "CP", 522, 447, 498 }, { "HH", 543, 410, 519 }, { "CY", 580, 389, 556 },
                                        { "M", 622, 389, 642 }, { "", 660, 410, 0 }, { "", 681, 447, 0 }, { "", 681, 490, 0 }, { "", 660, 527, 0 }, { "AC", 622, 548, 648 } };
    for (int i = 0; i < 12; ++i)
    {
        p.boxed (juce::String (i + 1), spots[i].x, spots[i].y, 19, 20, i < 9 ? 13.0f : 12.0f, Face::narrow);
        if (spots[i].name[0] != 0)
            p.say (spots[i].name, spots[i].nameX, spots[i].y, 13, Face::wide, red);
    }
    static constexpr const char* switched[4][2] = { { "C", "TB" }, { "HB", "G" }, { "LB", "MB" }, { "LC", "CB" } };
    for (int i = 0; i < 4; ++i)
    {
        p.say (switched[i][0], 771, instrumentSwitchRows[i], 13, Face::wide, red, -1);
        p.say (switched[i][1], 861, instrumentSwitchRows[i], 13, Face::wide, red, 1);
    }
    p.line ({ { 677, 410 }, { 708, 410 }, { 708, 368 }, { 740, 368 } }, ink, 1.1f);
    p.line ({ { 697, 447 }, { 710, 447 }, { 716, 435 }, { 742, 435 } }, ink, 1.1f);
    p.line ({ { 697, 490 }, { 716, 490 }, { 722, 502 }, { 742, 502 } }, ink, 1.1f);
    p.line ({ { 677, 527 }, { 708, 527 }, { 708, 569 }, { 742, 569 } }, ink, 1.1f);

    // MODE: whole songs in boxes, one pattern without.
    p.boxed ("TRACK", 966, 353, 90, 25, 17);
    p.say ("PATTERN", 1067, 353, 17);
    p.places (modeX, middleRow, 30, 5, 34.0f);
    p.say ("RHYTHM", 1001, 401, 13, Face::wideThin, ink, 1);
    p.boxed ("WRITE", 1062, 425, 72, 21, 13);
    p.boxed ("PLAY", 1066, 468, 60, 21, 13);
    p.say ("PLAY", 1027, 510, 13, Face::wideThin, ink, 1);
    p.say ("WRITE", 1002, 537, 13, Face::wideThin, ink, 1);

    // VARIATION: the seven fills under one arc.
    p.say ("VARIATION", 1239, 353, 17);
    p.say ("FILL IN", 1239, 379, 13, Face::wideThin);
    const auto c = p.map.at (variationX, middleRow);
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, 45.0f, 45.0f, 0.0f, -0.5f * pi, 0.5f * pi, true);
    p.g.setColour (ink);
    p.g.strokePath (arc, juce::PathStrokeType (1.1f));
    for (int i = 1; i < 7; ++i)
    {
        juce::Path piece;
        const float middle = (-90.0f + 30.0f * (float) i - 15.0f) * pi / 180.0f;
        piece.addCentredArc (c.x, c.y, 38.0f, 38.0f, 0.0f, middle - 0.11f, middle + 0.11f, true);
        p.g.strokePath (piece, juce::PathStrokeType (5.0f));
    }
    for (int i = 0; i < 7; ++i)
        p.around (juce::String (i + 1), variationX, middleRow, -90.0f + 30.0f * (float) i, 38.0f, 12);
    p.say ("BREAK", 1187, 502, 13, Face::wideThin, ink, -1);
    p.say ("RHYTHM", 1212, 526, 13, Face::wideThin, ink, -1);
    p.say ("OFF", 1238, 556, 13, Face::wideThin);
    p.say ("HB", 1290, 502, 13, Face::wideThin, ink, 1);
    p.say ("SD", 1263, 526, 13, Face::wideThin, ink, 1);
    p.say ("ROLLING", 1320, 549, 13, Face::wideThin);
    p.line ({ { 1318, 502 }, { 1351, 502 }, { 1351, 526 }, { 1289, 526 } }, ink, 1.1f);

    p.say ("FADE", 1446, 353, 17);
    p.say ("IN", 1398, 417, 13, Face::wideThin);
    p.say ("OUT", 1494, 417, 13, Face::wideThin);
    p.say ("LONG", 1446, 436, 13, Face::wideThin);
    p.say ("SHORT", 1446, 469, 13, Face::wideThin);
    p.say ("OFF", 1446, 502, 13, Face::wideThin);

    p.mark (1636, 480);
    // The groove across the case.
    p.line ({ { 10, 602 }, { 1990, 602 } }, juce::Colours::black.withAlpha (0.55f), 1.2f);
    p.line ({ { 10, 605 }, { 1990, 605 } }, juce::Colours::white.withAlpha (0.10f), 1.0f);
}

void paintNotes (const Printer& p)
{
    // The bars that show where the beats fall in each SCALE, 4 at the top to 1.
    const auto bar = [&p] (float l, float r, float row) { p.solid (l, row - 14.0f, r, row + 14.0f, 4.0f); };
    static constexpr float rows[4] = { 632, 668, 704, 740 };
    const float left = 323.0f, right = 1767.0f;
    const auto split = [&] (float row, std::initializer_list<float> keysAfter)
    {
        float from = left;
        for (const float key : keysAfter)
        {
            const float at = keyX (0) + keyPitch * (key - 0.5f);
            bar (from, at - 3.0f, row);
            from = at + 4.0f;
        }
        bar (from, right, row);
    };
    split (rows[0], { 6, 12 });
    split (rows[1], { 3, 6, 9, 12, 15 });
    split (rows[2], { 8 });
    split (rows[3], { 4, 8, 12 });

    const auto font = juce::Font (juce::FontOptions ("Segoe UI Symbol", 19.0f, juce::Font::plain));
    const auto note = [&] (float step, float row, bool quarter)
    {
        p.g.setColour (paper);
        p.g.setFont (font);
        p.g.drawText (juce::String::charToString (quarter ? 0x2669 : 0x266a), juce::Rectangle<float> (24.0f, 24.0f).withCentre (p.map.at (keyX (0) + keyPitch * step + 3.0f, row)),
                      juce::Justification::centred, false);
    };
    for (const auto& [row, stride] : { std::pair { rows[0], 2 }, std::pair { rows[1], 1 } })
        for (int start = 0; start < 16; start += 3 * stride)
        {
            for (int i = 0; i < 3 && start + i * stride < 16; ++i)
                note ((float) (start + i * stride), row, false);
            juce::Graphics::ScopedSaveState saved (p.g);
            p.g.reduceClipRegion (p.map.box (0.0f, row - 16.0f, right - 4.0f, row + 16.0f).toNearestInt());
            juce::Path q;
            const float from = keyX (start) + 14.0f, to = keyX (0) + keyPitch * (float) (start + 2 * stride) - 8.0f;
            q.startNewSubPath (p.map.at (from, row - 6.0f));
            q.quadraticTo (p.map.at ((from + to) * 0.5f, row - 14.0f), p.map.at (to, row - 6.0f));
            p.g.setColour (paper);
            p.g.strokePath (q, juce::PathStrokeType (1.1f));
        }
    for (int step = 0; step < 16; step += 8)
        note ((float) step, rows[2], true);
    for (int step = 0; step < 16; step += 4)
        note ((float) step, rows[3], true);

    // SCALE: from each place of its switch to a row of bars.
    static constexpr float places[4] = { 707, 688, 668, 648 };
    for (int i = 0; i < 4; ++i)
    {
        p.say (juce::String (i + 1), 238, places[i], 14, Face::narrow);
        p.dot (p.map.at (252, places[i]), 1.4f);
        p.line ({ { 300, places[i] }, { 306, places[i] }, { 312, rows[3 - i] }, { 319, rows[3 - i] } }, ink, 1.0f);
    }
    p.say ("SCALE", 277, 749, 12, Face::narrow);
    p.say ("FUNCTION", 276, 767, 11.5f, Face::narrow);
}

void paintKeys (const Printer& p)
{
    static constexpr const char* rhythm[16][2] = { { "SHUFFLE" }, { "SLOW ROCK" }, { "SWING" }, { "A - FOXTROT", "B - TANGO" }, { "BOOGIE" }, { "ENKA" }, { "BOSSA", "NOVA" }, { "SAMBA" },
                                                   { "A - MAMBO", "B - CHACHA" }, { "A - BEGUINE", "B - RHUMBA" }, { "ROCK - 1" }, { "ROCK - 2" }, { "ROCK - 3" }, { "ROCK - 4" },
                                                   { "DISCO - 1" }, { "DISCO - 2" } };
    static constexpr const char* muted[16] = { "BD", "SD", "RS", "HH", "CY", "M", "C", "HB", "LB", "LC", "ACC", "CP", "TB", "GR", "MB", "CB" };
    static constexpr const char* sync[8] = { "INT", "MIDI", "USB", "TRIG", "1PPS", "2PPQ", "24PPQ", "48PPQ" };
    for (int i = 0; i < 16; ++i)
    {
        const float x = keyX (i), l = x - keyPitch * 0.5f, r = l + keyPitch;
        const bool beat = i % 4 == 0;
        if (beat) // a grey field behind every fourth
            p.solid (l + 1.0f, 761, r - 1.0f, 938, 5.0f);
        else
        {
            juce::Path cell; // open at the top
            cell.startNewSubPath (p.map.at (l, 762));
            cell.lineTo (p.map.at (l, 928));
            cell.quadraticTo (p.map.at (l, 938), p.map.at (l + 8, 938));
            cell.lineTo (p.map.at (r - 8, 938));
            cell.quadraticTo (p.map.at (r, 938), p.map.at (r, 928));
            cell.lineTo (p.map.at (r, 762));
            p.g.setColour (ink);
            p.g.strokePath (cell, juce::PathStrokeType (1.1f));
        }
        const auto colour = beat ? paper : ink;
        if (i < 8)
            p.say (sync[i], x, 768, 10, Face::narrow, colour);
        const auto face = Face::narrowBold;
        if (rhythm[i][1] == nullptr)
            p.say (rhythm[i][0], x, 813, 10, face, colour);
        else
        {
            p.say (rhythm[i][0], x, 805.8f, 8.8f, face, colour);
            p.say (rhythm[i][1], x, 817.2f, 8.8f, face, colour);
        }
        p.say (muted[i], x, 927, 13, Face::narrow, beat ? paper : red);
        p.say (juce::String (i + 1), x, 957, 15, Face::narrow);
    }
    p.say ("WALTZ", functionX, 813, 10, Face::narrowBold);
    p.say ("CANCEL", functionX, 927, 13, Face::narrow, red);

    p.frame (246, 946, 337, 967, 3.0f);
    p.say ("LAST STEP", 291, 957, 13, Face::narrow);
    p.line ({ { 337, 953 }, { 345, 953 }, { 345, 948 }, { 357, 957 }, { 345, 966 }, { 345, 961 }, { 337, 961 } }, ink, 1.0f);
    p.boxed ("BAR", 279, 988, 66, 24, 17, Face::narrowBold);
    p.solid (311, 985, 325, 991, 0.0f);
    juce::Path arrow;
    arrow.addTriangle (p.map.at (322, 979), p.map.at (337, 988), p.map.at (322, 997));
    p.g.setColour (ink);
    p.g.fillPath (arrow);
}

void paintSides (const Printer& p)
{
    // The frame round the whole lower half, and one round each side's keys.
    juce::Path left, right;
    left.startNewSubPath (p.map.at (323, 938));
    left.lineTo (p.map.at (236, 938));
    left.quadraticTo (p.map.at (221, 938), p.map.at (221, 926));
    left.lineTo (p.map.at (221, 631));
    left.quadraticTo (p.map.at (221, 619), p.map.at (207, 619));
    left.lineTo (p.map.at (42, 619));
    left.quadraticTo (p.map.at (28, 619), p.map.at (28, 631));
    left.lineTo (p.map.at (28, 997));
    left.quadraticTo (p.map.at (28, 1009), p.map.at (42, 1009));
    left.lineTo (p.map.at (1958, 1009));
    left.quadraticTo (p.map.at (1972, 1009), p.map.at (1972, 997));
    left.lineTo (p.map.at (1972, 631));
    left.quadraticTo (p.map.at (1972, 619), p.map.at (1958, 619));
    left.lineTo (p.map.at (1794, 619));
    left.quadraticTo (p.map.at (1779, 619), p.map.at (1779, 631));
    left.lineTo (p.map.at (1779, 926));
    left.quadraticTo (p.map.at (1779, 938), p.map.at (1766, 938));
    p.g.setColour (ink);
    p.g.strokePath (left, juce::PathStrokeType (1.2f));

    // Left: CLEAR and START / STOP, both for a random pattern.
    p.frame (35, 625, 88, 651, 0.0f, ink, 1.0f);
    p.say ("D.C.", 62, 638, 15, Face::serif);
    p.frame (96, 625, 212, 651, 0.0f, ink, 1.0f);
    p.say ("BAR RESET", 154, 638, 14, Face::narrow);
    p.say ("CLEAR", 124, 660, 11, Face::narrow);
    p.say ("MANUAL", 124, 730, 13, Face::narrow, red);
    p.say ("MAN", 86, 750, 13, Face::narrow);
    p.say ("AUTO", 162, 750, 13, Face::narrow);
    p.say ("VARIATION", 111, 801, 11, Face::narrow);
    p.line ({ { 178, 694 }, { 191, 694 }, { 191, 795 } }, ink, 1.0f);
    p.line ({ { 178, 870 }, { 191, 870 }, { 191, 822 } }, ink, 1.0f);
    p.dot (p.map.at (178, 694), 2.2f);
    p.dot (p.map.at (178, 870), 2.2f);
    p.frame (165, 795, 220, 822, 0.0f, ink, 1.0f);
    p.say ("RAND", 193, 808, 13.5f, Face::narrow);
    p.say ("START / STOP", 124, 946, 16, Face::narrow);

    // Right: the group and TAP, both for SYNC.
    p.say ("I", 1799, 641, 16, Face::narrow);
    p.say ("A", 1846, 641, 16, Face::narrow, red);
    p.say ("II", 1902, 641, 16, Face::narrow);
    p.say ("B", 1953, 641, 16, Face::narrow, red);
    p.say ("PATTERN", 1875, 737, 16, Face::narrow);
    p.say ("RHYTHM GRP", 1879, 769, 13, Face::narrow, red);
    p.line ({ { 1822, 694 }, { 1809, 694 }, { 1809, 795 } }, ink, 1.0f);
    p.line ({ { 1822, 870 }, { 1809, 870 }, { 1809, 822 } }, ink, 1.0f);
    p.dot (p.map.at (1822, 694), 2.2f);
    p.dot (p.map.at (1822, 870), 2.2f);
    p.frame (1779, 795, 1834, 822, 0.0f, ink, 1.0f);
    p.say ("SYNC", 1807, 808, 13.5f, Face::narrow);
    p.frame (1806, 933, 1945, 959, 0.0f, ink, 1.0f);
    p.say ("WRITE / NEXT", 1875, 946, 15, Face::narrow);
    p.say ("TAP", 1875, 974, 14, Face::narrow);
    p.say ("STEP RESET", 1875, 996, 14, Face::narrow);
}
} // namespace

juce::Rectangle<float> barBox (int key) { return picture.box (keyX (key) - 26.0f, 976.0f, keyX (key) + 26.0f, 1000.0f); }

void paintBarWord (juce::Graphics& g, int key, bool chosen)
{
    static const char* words[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "100", "200", "CPY", "PST", "DEL", "INS" };
    const Printer p (g);
    g.setColour (chosen ? red : ink);
    g.fillRoundedRectangle (barBox (key), 3.0f);
    p.say (words[key], keyX (key), 988.0f, 17, Face::narrowBold, paper);
}

void paint (juce::Graphics& g, const juce::String& title, const juce::String& line, const juce::String& side)
{
    const Printer p (g);
    paintTop (p, title, line, side);
    paintMiddle (p);
    paintNotes (p);
    paintKeys (p);
    paintSides (p);

    // Letters pressed into the sloping front edge: lit below, dark above.
    const auto letters = title.removeCharacters (" ");
    for (int i = 0; i < letters.length(); ++i)
    {
        const float x = 1000.0f + 92.0f * ((float) i - (float) (letters.length() - 1) * 0.5f);
        const auto letter = letters.substring (i, i + 1);
        p.say (letter, x + 1.0f, 1057.5f, 34, Face::narrow, juce::Colours::white.withAlpha (0.16f));
        p.say (letter, x - 1.0f, 1054.0f, 34, Face::narrow, juce::Colours::black.withAlpha (0.55f));
        p.say (letter, x, 1055.5f, 34, Face::narrow, juce::Colour (0xff17181a));
    }
}
} // namespace omega::rd78::print
