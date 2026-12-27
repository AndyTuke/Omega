#include "UI/BassLinePrint.h"
#include "UI/StepBoxPanel.h"

namespace omega::bassline::print
{
namespace
{
using namespace omega::ui;

struct Printer : PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, picture, print::ink) {}
    juce::Point<float> at (float px, float py) const { return map.at (px, py); }

    void narrow (const juce::String& s, float px, float py, float capitals = 11.0f) const { say (s, px, py, capitals, Face::narrow, ink); }
    void light (const juce::String& s, float px, float py, float capitals = 11.0f) const { say (s, px, py, capitals, Face::narrow, paper); }
    void upright (float px, float from, float to) const { line ({ { px, from }, { px, to } }); }
    void path (std::initializer_list<juce::Point<float>> places, juce::Colour c = print::ink) const
    {
        juce::Path q;
        bool first = true;
        for (const auto& p : places)
        {
            first ? q.startNewSubPath (at (p.x, p.y)) : q.lineTo (at (p.x, p.y));
            first = false;
        }
        g.setColour (c);
        g.strokePath (q, juce::PathStrokeType (1.3f));
    }
    void tag (const juce::String& s, float px, float py, float w, float h = 16.0f, float capitals = 10.0f) const
    {
        solid (px - w * 0.5f, py - h * 0.5f, px + w * 0.5f, py + h * 0.5f, 2.5f, ink);
        light (s, px, py, capitals);
    }
    void around (float px, float py, bool big) const // a mark every 15 degrees, every second one long
    {
        for (int i = -10; i <= 10; ++i)
        {
            const float a = juce::MathConstants<float>::pi * (float) i / 12.0f;
            const juce::Point<float> out (std::sin (a), -std::cos (a)), middle = at (px, py);
            const bool wide = i % 2 == 0;
            const float from = big ? 52.0f : 35.5f, reach = big ? (wide ? 10.0f : 5.0f) : wide ? 6.5f : 3.5f;
            g.setColour (ink);
            g.drawLine ({ middle + out * from, middle + out * (from + reach) }, wide ? 1.5f : 1.1f);
        }
    }
    void arrow (float px, float py, bool in) const
    {
        const auto tip = at (px, py);
        const float up = in ? -1.0f : 1.0f;
        juce::Path a;
        a.addTriangle (tip.x, tip.y - 2.6f * up, tip.x - 3.0f, tip.y + 2.4f * up, tip.x + 3.0f, tip.y + 2.4f * up);
        g.setColour (ink);
        g.fillPath (a);
    }
    void saw (float px, float py) const { path ({ { px - 12, py + 6 }, { px - 12, py - 6 }, { px, py + 6 }, { px, py - 6 }, { px + 12, py + 6 } }); }
    void square (float px, float py) const
    {
        path ({ { px - 13, py + 6 }, { px - 7, py + 6 }, { px - 7, py - 6 }, { px, py - 6 }, { px, py + 6 }, { px + 6, py + 6 }, { px + 6, py - 6 }, { px + 13, py - 6 } });
    }
    void note (const juce::String& signs, float px, float py, float high) const
    {
        g.setColour (ink);
        g.setFont (juce::Font (juce::FontOptions ("Segoe UI Symbol", high, juce::Font::plain)));
        g.drawText (signs, juce::Rectangle<float> (60.0f, 40.0f).withCentre (at (px, py)), juce::Justification::centred, false);
    }

    void selectors (Model) const;
    void upperPlain (const juce::String& title, const juce::String& line, const juce::String& side) const;
    void upperModded (const juce::String& title, const juce::String& line) const;
    void lower() const;
};

// The two bar knobs, and TEMPO, WAVEFORM and VOLUME, which both have.
void Printer::selectors (Model m) const
{
    const auto k = placesOf (m);
    const bool wide = m == plain;
    const auto heading = [&] (const char* s, float l, float r) { frame (l, 252, r, 277, 4.0f); say (s, (l + r) * 0.5f, headingRow, 11.4f); };
    if (wide)
    {
        heading ("TEMPO", 18, 175);
        heading ("WAVEFORM", 188, 326);
        heading ("MODE", 577, 867);
        heading ("DISTORTION", 1174, 1313);
        heading ("VOLUME", 1325, 1483);
        for (const float x : { 181.0f, 332.0f, 571.0f, 873.0f, 1168.0f, 1319.0f })
            upright (x, 252, 434);
    }
    else
    {
        heading ("TEMPO", 99, 263);
        heading ("WAVE", 276, 364);
        heading ("MODE", 623, 860);
        heading ("VOLUME", 1237, 1401);
        for (const float x : { 93.0f, 269.0f, 370.0f, 618.0f, 866.0f, 1230.0f, 1407.0f })
            upright (x, 250, 434);
    }
    const float left = wide ? 338.0f : 376.0f, right = wide ? 565.0f : 612.0f, word = left + 71.0f;
    frame (left, 252, right, 277, 4.0f);
    solid (left, 251, word, 278, 4.0f);
    say ("TRACK", (left + word) * 0.5f, headingRow, 11.4f, Face::wide, paper);
    say ("PATTERN GROUP", (word + right) * 0.5f, headingRow, 11.4f);

    around (k.tempo, bigRow, true);
    around (k.volume, bigRow, true);
    const auto ends = [&] (float x, const char* from, const char* to)
    {
        say (from, x - 60, 426, 8.2f, Face::wideThin, ink);
        say (to, x + 58, 426, 8.2f, Face::wideThin, ink);
    };
    ends (k.tempo, "SLOW", "FAST");
    ends (k.volume, "MIN", "MAX");

    for (const auto& p : groupPlaces)
        tag (p.name, k.group + p.dx, p.y, 16);
    const float g0 = k.group;
    const auto roman = [&] (const char* s, float px, float py) { say (s, px, py, 10.0f, Face::serifUpright, ink); };
    roman ("I", g0 - 104, 344);
    path ({ { g0 - 78, 325 }, { g0 - 93, 325 }, { g0 - 93, 363 }, { g0 - 87, 363 } });
    path ({ { g0 - 93, 344 }, { g0 - 99, 344 } });
    roman ("II", g0 - 108, 292);
    path ({ { g0 - 49, 297 }, { g0 - 93, 297 }, { g0 - 93, 287 }, { g0 - 10, 287 } });
    path ({ { g0 - 93, 292 }, { g0 - 100, 292 } });
    roman ("III", g0 + 104, 311);
    path ({ { g0 + 48, 297 }, { g0 + 85, 297 }, { g0 + 85, 325 }, { g0 + 76, 325 } });
    path ({ { g0 + 85, 311 }, { g0 + 92, 311 } });
    roman ("IV", g0 + 101, 363);
    path ({ { g0 + 87, 363 }, { g0 + 91, 363 } });

    tag ("WRITE", 763, 309, 50);
    tag ("PLAY", 778, 344, 42);
    tag (wide ? "TRACK" : "TRK", wide ? 841.0f : 831.0f, 327, wide ? 54.0f : 36.0f);
    path ({ { 790, 309 }, { 807, 309 }, { 807, 344 }, { 801, 344 } });
    path ({ { 807, 327 }, { 813, 327 } });
    narrow ("PLAY", 774, 384, 10);
    narrow ("WRITE", 761, 418, 10);
    narrow (wide ? "PATTERN" : "PATT", wide ? 842.0f : 831.0f, 401, 10);
    path ({ { 795, 384 }, { 803, 384 }, { 803, 418 }, { 787, 418 } });
    path ({ { 803, 401 }, { 811, 401 } });
}

void Printer::upperPlain (const juce::String& title, const juce::String& words, const juce::String& side) const
{
    squared (title, 60, 60, 60 + 30.0f * (float) title.length(), 86, ink);
    say (words, 80 + 30.0f * (float) title.length() + 12, 77, 16.0f, Face::medium, ink, 1);
    say (side, 1440, 77, 16.0f, Face::medium, ink, -1);
    static constexpr struct { float x; const char* name; } knobs[] = { { 93, "TUNE" }, { 212, "CUTOFF" }, { 332, "RESONANCE" }, { 451, "ENVELOPE" }, { 571, "DECAY" }, { 690, "ACCENT" },
                                                                         { 1168, "DISTORTION" }, { 1287, "TONE" }, { 1406, "LEVEL" } };
    for (const auto& k : knobs)
    {
        narrow (k.name, k.x, 123, 11.5f);
        around (k.x, knobRow, false);
    }
    static constexpr const char* sockets[][2] = { { "FILTER", "IN" }, { "SYNC", "IN" }, { "CV", "OUT" }, { "GATE", "OUT" }, { "PHONES", "" } };
    for (int i = 0; i < 5; ++i)
    {
        arrow (plainSocket (i), 107, i < 2);
        narrow (sockets[i][0], plainSocket (i), 171, 8.4f);
        narrow (sockets[i][1], plainSocket (i), 184, 8.4f);
    }
    saw (204, bigRow);
    square (307, bigRow);
    narrow ("OFF", 1192, bigRow, 10);
    narrow ("ON", 1290, bigRow, 10);
}

void Printer::upperModded (const juce::String& title, const juce::String& words) const
{
    squared (title, 50, 48, 50 + 32.5f * (float) title.length(), 74, ink);
    say (words, 50, 95, 15.5f, Face::medium, ink, 1);
    mark (490, 88);
    static constexpr struct { float x, y; const char* name; } knobs[] = { { 93, knobRow, "TUNE" }, { 212, knobRow, "CUTOFF" }, { 332, knobRow, "RESONANCE" }, { 451, knobRow, "ENVELOPE" },
        { 571, knobRow, "DECAY" }, { 690, knobRow, "ACCENT" }, { 929, knobRow, "SOFT ATTACK" }, { 1048, knobRow, "" }, { 1168, knobRow, "" }, { 1287, knobRow, "FILTER TRACKING" },
        { 1406, knobRow, "OVERDRIVE" }, { 929, lowKnobRow, "SLIDE TIME" }, { 1168, lowKnobRow, "FILTER FM" } };
    for (const auto& k : knobs)
    {
        narrow (k.name, k.x, k.y == knobRow ? 129.0f : 297.0f, 11.0f);
        around (k.x, k.y, false);
    }
    narrow ("NORMAL", 1032, 129);
    narrow ("DECAY", 1108, 129);
    narrow ("ACCENT", 1180, 129);
    path ({ { 1063, 129 }, { 1081, 129 } });
    path ({ { 1134, 129 }, { 1149, 129 } });

    static constexpr const char* sockets[] = { "FILTER IN", "FILTER FM IN", "FILTER CV IN", "ACCENT IN", "SLIDE IN", "GATE IN", "CV IN", "SYNC IN", "ACCENT OUT", "GATE OUT", "CV OUT", "FILTER OUT", "PHONES" };
    for (int i = 0; i < 13; ++i)
    {
        narrow (sockets[i], moddedSocket (i), i >= 8 ? 53.0f : 54.0f, i < 3 ? 7.2f : 8.2f); // the first three are long
        i >= 8 ? arrow (moddedSocket (i), 41, false) : arrow (moddedSocket (i), 67, true);
    }

    narrow ("GATE", 960, gateLampRow, 10);
    for (const float x : { 1048.0f, 1168.0f })
        upright (x, 240, 252);

    // A round face of our own between the two halves of the knobs.
    const auto c = at (810, 192);
    g.setColour (ink);
    g.drawEllipse (juce::Rectangle<float> (66.0f, 66.0f).withCentre (c), 2.2f);
    for (const float s : { -1.0f, 1.0f })
        g.fillEllipse (juce::Rectangle<float> (6.0f, 13.0f).withCentre (c + juce::Point<float> (10.0f * s, -9.0f)));
    juce::Path smile;
    smile.addCentredArc (c.x, c.y + 1.0f, 20.0f, 20.0f, 0.0f, juce::MathConstants<float>::pi * 0.62f, juce::MathConstants<float>::pi * 1.38f, true);
    g.strokePath (smile, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // The levers and their places.
    const auto stacked = [this] (const char* s, float px, float py) { for (int i = 0; s[i] != 0; ++i) narrow (juce::String::charToString (s[i]), px, py + 12.0f * (float) i, 8.2f); };
    narrow ("LEVEL", 52, 269, 11);
    narrow ("HIGH", 52, 289, 8.2f);
    stacked ("MID", 25, 307);
    narrow ("LOW", 52, 348, 8.2f);
    narrow ("SUB OSC", 52, 376, 11);
    saw (320, 317);
    narrow ("OFF", 349, bigRow, 10);
    square (320, 408);
    narrow ("SWEEP", 1017, 297, 11);
    narrow ("SPEED", 1017, 313, 11);
    narrow ("FAST", 1017, 333, 8.2f);
    stacked ("NORM", 991, 345);
    narrow ("SLOW", 1017, 392, 8.2f);
    narrow ("ACCENT", 1080, 297, 11);
    narrow ("SWEEP", 1080, 313, 11);
    narrow ("2", 1080, 333, 8.2f);
    narrow ("1", 1105, bigRow, 8.2f);
    narrow ("0", 1080, 392, 8.2f);
    upright (1054, 342, 402);
    dot (at (1054, bigRow), 2.6f);
    dot (at (1054, 388), 2.6f);
    dot (at (1054, 337), 3.0f);
    dot (at (1054, 337), 1.8f, paper);
    narrow ("HI RES", 1054, 412, 8.2f);
    narrow ("MUFFLER", 1447, 269, 11);
    narrow ("2", 1447, 289, 8.2f);
    narrow ("1", 1472, 319, 8.2f);
    narrow ("0", 1447, 348, 8.2f);
    narrow ("ACCENT", 1447, 376, 11);
}

void Printer::lower() const
{
    // Left: CLEAR and START/STOP, both for a random pattern.
    frame (21, 461, 166, 577, 5.0f);
    frame (26, 467, 66, 487, 0.0f, ink, 1.2f);
    say ("D.C.", 46, 477, 10, Face::serif, ink);
    frame (72, 467, 160, 487, 0.0f, ink, 1.2f);
    narrow ("BAR RESET", 116, 477);
    narrow ("CLEAR", 93, 512, 11.4f);
    dot (at (134, 552), 2.6f);
    path ({ { 134, 552 }, { 144, 552 }, { 144, 574 } });
    solid (120, 577, 166, 598, 0.0f, paper);
    frame (121, 577, 165, 597, 0.0f, ink, 1.2f);
    narrow ("RAND", 143, 587, 11.4f);
    path ({ { 144, 606 }, { 144, 650 }, { 134, 650 } }, paper);
    dot (at (134, 650), 2.6f, paper);
    light ("START / STOP", 93, 706, 11.4f);

    // Right: BACK and WRITE, both for SYNC.
    frame (1334, 461, 1479, 577, 5.0f);
    frame (1386, 467, 1427, 487, 0.0f, ink, 1.2f);
    say ("S", 1406, 477, 10, Face::serif, ink);
    line ({ { 1399, 483 }, { 1414, 471 } }, ink, 1.0f);
    narrow ("BACK", 1406, 512, 11.4f);
    dot (at (1366, 552), 2.6f);
    path ({ { 1366, 552 }, { 1356, 552 }, { 1356, 574 } });
    solid (1334, 577, 1380, 598, 0.0f, paper);
    frame (1335, 577, 1379, 597, 0.0f, ink, 1.2f);
    narrow ("SYNC", 1357, 587, 11.4f);
    path ({ { 1356, 606 }, { 1356, 650 }, { 1366, 650 } }, paper);
    dot (at (1366, 650), 2.6f, paper);
    frame (1387, 589, 1427, 609, 0.0f, paper, 1.2f);
    say ("D.S.", 1407, 599, 10, Face::serif, paper);
    frame (1354, 697, 1459, 717, 0.0f, paper, 1.2f);
    light ("WRITE / NEXT", 1407, 707, 11.4f);
    light ("TAP", 1407, 741, 10.8f);

    // PITCH MODE and FUNCTION.
    light ("PITCH MODE", 259, 474, 12);
    path ({ { 175, 583 }, { 341, 583 } });
    upright (348, 461, 690);
    narrow ("FUNCTION", 234, 600, 11.4f);
    narrow ("NORMAL", 306, 624);
    narrow ("MODE", 306, 639);
    tag ("BAR", 212, 706, 38, 17, 11.0f);

    // The keyboard: a cell round each white key, open where a black one stands in it.
    static constexpr const char* notes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C" };
    static constexpr const char* sync[] = { "INT", "MIDI", "USB", "TRIG", "1PPS", "2PPQ", "24PPQ", "48PPQ" };
    static constexpr const char* edits[] = { "DEL", "INS", "CH", "COPY", "PASTE" }, *shortEdits[] = { "DEL", "INS", "CH", "CPY", "PST" };
    static constexpr float edges[] = { 348, 429, 511, 593, 675, 756, 838, 920, 1001 };
    int white = 0, black = 0;
    for (int i = 0; i < 13; ++i)
    {
        light (juce::String (notes[i]).replaceCharacter ('#', 0x266f), keyboard[i], 474);
        if (isBlack (i))
        {
            light (edits[black], keyboard[i], 595, 10.5f);
            tag (shortEdits[black++], keyboard[i], 732, 32, 17, 10.5f);
            continue;
        }
        narrow (sync[white], keyboard[i] + (white == 6 ? 13.0f : 0.0f), 502, 9.8f);
        narrow (juce::String (white + 1), keyboard[i], 706);
        const float l = edges[white], r = edges[white + 1];
        const auto top = [] (float x) { return x == 593.0f || x == 920.0f || x == 1001.0f ? 487.0f : 608.0f; };
        juce::Path cell;
        cell.startNewSubPath (at (l, white == 0 ? 640.0f : top (l)));
        cell.lineTo (at (l, 680));
        cell.quadraticTo (at (l, 690), at (l + 8, 690));
        cell.lineTo (at (r - 8, 690));
        cell.quadraticTo (at (r, 690), at (r, 680));
        cell.lineTo (at (r, top (r)));
        g.setColour (ink);
        g.strokePath (cell, juce::PathStrokeType (1.3f));
        ++white;
    }
    frame (259, 690, 1001, 722, 5.0f);
    narrow ("PATTERN", 307, 706);
    narrow ("SELECTOR", 307, 741, 12);

    // TIME MODE, and what its keys do in PITCH MODE.
    light ("TIME MODE", 1165, 474, 12);
    upright (1083, 502, 548);
    upright (1165, 512, 722);
    upright (1247, 502, 722);
    upright (1083, 582, 700);
    frame (1007, 549, 1159, 581, 4.0f);
    path ({ { 1007, 566 }, { 1159, 566 } });
    narrow ("TRANSPOSE", 1083, 558, 9.0f);
    narrow ("DOWN", 1042, 574, 9.0f);
    narrow ("UP", 1124, 574, 9.0f);
    frame (1171, 549, 1325, 581, 4.0f);
    narrow ("ACCENT", 1208, 565);
    narrow ("SLIDE", 1286, 565);
    dot (at (1028, 527), 5.0f);
    g.setColour (ink);
    g.drawEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (at (1110, 526)), 1.4f);
    const juce::String quaver = juce::String::charToString ((juce::juce_wchar) 0x266a);
    note (quaver, 1056, 522, 26);
    note (quaver, 1138, 522, 26);
    juce::Path tie;
    tie.startNewSubPath (at (1114, 540));
    tie.quadraticTo (at (1124, 546), at (1134, 540));
    g.strokePath (tie, juce::PathStrokeType (1.3f));
    path ({ { 1183, 527 }, { 1199, 527 } });
    // An eighth's rest.
    dot (at (1216, 517), 2.4f);
    juce::Path rest;
    rest.startNewSubPath (at (1215, 519));
    rest.quadraticTo (at (1224, 523), at (1230, 513));
    rest.lineTo (at (1220, 541));
    g.setColour (ink);
    g.strokePath (rest, juce::PathStrokeType (1.7f));

    narrow ("STEP", 1042, 706);
    note (quaver + quaver + quaver, 1124, 701, 15);
    path ({ { 1113, 713 }, { 1113, 719 }, { 1119, 719 } });
    narrow ("3", 1124, 719, 8.0f);
    path ({ { 1129, 719 }, { 1135, 719 }, { 1135, 713 } });
    frame (1165, 690, 1325, 722, 5.0f);
    path ({ { 1165, 705 }, { 1325, 705 } });
    narrow ("A", 1206, 698, 8.6f);
    narrow ("B", 1287, 698, 8.6f);
    solid (1185, 706, 1305, 720, 0.0f, paper.withAlpha (0.0f));
    narrow ("PATTERN SECTION", 1246, 714, 8.6f);

    // The selector's numbers stand on a line along the edge.
    path ({ { 175, 753 }, { 1325, 753 } });
    const auto number = [this] (const char* s, float px) { solid (px - 19, 735, px + 19, 754, 3.0f); light (s, px, 745, 12); };
    static constexpr const char* numbers[] = { "1", "2", "3", "4", "5", "6", "7", "8" };
    white = 0;
    for (int i = 0; i < 13; ++i)
        if (! isBlack (i))
            number (numbers[white++], keyboard[i]);
    static constexpr const char* more[] = { "9", "0", "100", "200" };
    for (int i = 0; i < 4; ++i)
        number (more[i], timeKeys[i]);
}
} // namespace

void paint (juce::Graphics& g, Model m, const juce::String& title, const juce::String& line, const juce::String& side)
{
    const Printer p (g);
    const StepBoxPrinter box (g, { ink, paper, ink, ink });
    p.selectors (m);
    if (m == plain)
        p.upperPlain (title, line, side);
    else
        p.upperModded (title, line);
    if (m == plain)
        box.name();
    box.groove();
    p.lower();
    box.lip (title.replace ("-", " - "), juce::Colour (0xff85857f));
}
} // namespace omega::bassline::print
