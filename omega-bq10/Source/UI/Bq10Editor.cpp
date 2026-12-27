#include "UI/Bq10Editor.h"
#include "Audio/Bq10Engine.h"
#include "Plugin/Bq10Processor.h"

#include <UI/PanelArt.h>
#include <UI/PanelPrinter.h>

namespace omega::bq10
{
using namespace omega::ui;

namespace
{
// Every place is in the pixels of the owner's picture, 2000 wide; the strip above it is the preset bar's.
constexpr PictureMap picture { 40.0f, -20.0f, 0.757f, 1.0f };
const juce::Colour ink (0xfff1f0ea), black (0xff0b0b0c), red (0xffff4a22), key (0xffeceae6);
constexpr float heading = 8.2f, label = 7.4f, tiny = 6.0f, rule = 2.4f, thin = 1.4f;
constexpr float socketRow = 547.0f, topRow = 78.0f, twoStops = 19.0f, fourStops = 12.0f, slotEnds = 25.0f, slotWide = 17.0f;
constexpr float columnX (int i) { return 630.0f + 110.9f * (float) i; }
constexpr float rowY[numRows] = { 232, 338, 444 };
constexpr float modeFrom = 257.0f, modeStep = 29.0f, from = 210.0f, to = 510.0f;

struct KnobPlace { int knob; float x, y; int size; const char* name; float nameY; const char *low, *high; };
constexpr KnobPlace knobPlaces[] =
{
    { clockRate, 317, 115, 59, "", 0, "SLOW", "FAST" }, { portamentoA, 107, 444, 44, "PORTAMENTO A", 388, "0", "10" }, { portamentoB, 248, 444, 44, "PORTAMENTO B", 388, "0", "10" },
    { duty, 388, 444, 44, "DUTY", 385, "", "" }, { logFrequency, 1528, 338, 44, "FREQUENCY", 292, "0", "+5" }, { logWidth, 1528, 444, 44, "WIDTH", 398, "0", "+5" },
    { antilogFrequency, 1664, 338, 44, "FREQUENCY", 292, "0", "+5" }, { antilogWidth, 1664, 444, 44, "WIDTH", 398, "0", "+5" },
    { addLevel1, 1836, 338, 44, "CH 1 LEVEL", 292, "0", "+5" }, { addLevel2, 1836, 444, 44, "CH 2 LEVEL", 395, "0", "+5" },
};

struct Jack { const char* id; bool output; float x, y; const char *top, *second; float topY; };
constexpr Jack jacks[] =
{
    { "chA", true, 107, socketRow, "CH A", "VOLT OUT", 502 }, { "chB", true, 190, socketRow, "CH B", "VOLT OUT", 502 }, { "chC", true, 274, socketRow, "CH C", "VOLT OUT", 502 },
    { "multipleTrig", true, 358, socketRow, "MULTIPLE", "TRIG OUT", 502 }, { "reset", false, 442, socketRow, "RESET", "TRIG IN", 502 },
    { "step", false, 522, topRow, "STEP", "", 50 }, { "startStop", false, 606, topRow, "START/STOP", "", 50 }, { "speed", false, 690, topRow, "", "", 0 },
    { "speedUp", false, 773, topRow, "", "", 0 }, { "speedDown", false, 857, topRow, "", "", 0 }, { "syncIn", false, 941, topRow, "IN", "", 50 }, { "syncOut", true, 1025, topRow, "OUT", "", 50 },
    { "trig1", true, columnX (0), socketRow, "1", "", 517 }, { "trig2", true, columnX (1), socketRow, "2", "", 517 }, { "trig3", true, columnX (2), socketRow, "3", "", 517 },
    { "trig4", true, columnX (3), socketRow, "4", "", 517 }, { "trig5", true, columnX (4), socketRow, "5", "", 517 }, { "trig6", true, columnX (5), socketRow, "6", "", 517 },
    { "trig7", true, columnX (6), socketRow, "7", "", 517 }, { "trig8", true, columnX (7), socketRow, "8", "", 517 },
    { "processor1In", false, 1560, 208, "", "", 0 }, { "processor1Out", true, 1629, 208, "", "", 0 }, { "processor2In", false, 1767, 208, "", "", 0 }, { "processor2Out", true, 1836, 208, "", "", 0 },
    { "logIn", false, 1492, socketRow, "Hz/V", "", 517 }, { "logOut", true, 1560, socketRow, "OCT/V", "", 517 }, { "antilogIn", false, 1629, socketRow, "OCT/V", "", 517 },
    { "antilogOut", true, 1698, socketRow, "Hz/V", "", 517 }, { "add1", false, 1767, socketRow, "CH 1", "", 517 }, { "add2", false, 1836, socketRow, "CH 2", "", 517 }, { "sumOut", true, 1905, socketRow, "", "", 0 },
};

struct SlidePlace { const char* id; float x, y; int positions; bool across; float pitch; const char* hint; };
constexpr SlidePlace slides[] =
{
    { ids::source, 1130, topRow, 4, true, fourStops, "what steps it: its own clock, the song, MIDI clock, or pulses at SYNC IN" },
    { ids::divider, 1296, topRow, 4, true, fourStops, "how SYNC IN is counted and SYNC OUT sent: a pulse for each step, or 2, 24 or 48 to a beat" },
    { ids::ranges[0], 522, rowY[0], 4, true, fourStops, "how many volts the row's knobs reach. At 2 V a knob covers two octaves" },
    { ids::ranges[1], 522, rowY[1], 4, true, fourStops, "how many volts the row's knobs reach. At 2 V a knob covers two octaves" },
    { ids::ranges[2], 522, rowY[2], 4, true, fourStops, "how many volts the row's knobs reach" },
    { ids::triggerLevel, 522, socketRow, 2, true, twoStops, "how high the triggers go" },
    { ids::processors[0], 1492, 208, 2, false, twoStops, "whether a trigger comes out as it went in, or turned over" },
    { ids::processors[1], 1905, 208, 2, false, twoStops, "whether a trigger comes out as it went in, or turned over" },
};

// The signs round SEQUENCE MODE, drawn as on the original: in the panel's pixels from their middle.
void printPath (juce::Graphics& g, juce::Point<float> c, std::initializer_list<juce::Point<float>> points, bool dashed, float thick = 1.5f)
{
    juce::Path line;
    line.startNewSubPath (c + *points.begin());
    for (const auto& q : points)
        line.lineTo (c + q);
    const juce::PathStrokeType stroke (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    if (dashed)
    {
        const float dashes[] = { 1.6f, 2.6f };
        juce::Path broken;
        stroke.createDashedStroke (broken, line, dashes, 2);
        g.fillPath (broken);
    }
    else
        g.strokePath (line, stroke);
}

void printHead (juce::Graphics& g, juce::Point<float> tip, juce::Point<float> way)
{
    const juce::Point<float> side { -way.y, way.x };
    juce::Path head;
    head.addTriangle (tip, tip - way * 5.0f + side * 2.8f, tip - way * 5.0f - side * 2.8f);
    g.fillPath (head);
}

void printMode (juce::Graphics& g, int mode, juce::Point<float> c)
{
    g.setColour (ink);
    const bool dashed = mode == loopReverseStepped || mode == stepped;
    switch (mode)
    {
        case loopReverseStepped:
        case continuousReverse: // there above and back below
            printPath (g, c, { { 2, -4 }, { -6, -4 }, { -8, -2 }, { -8, 2 }, { -6, 4 }, { 6, 4 }, { 8, 2 }, { 8, -2 }, { 6, -4 } }, dashed);
            printHead (g, c + juce::Point<float> (6.0f, -4.0f), { 1, 0 });
            break;
        case threeChannel:
            printPath (g, c, { { -8, 0 }, { 5, 0 } }, false);
            printHead (g, c + juce::Point<float> (9.0f, 0.0f), { 1, 0 });
            break;
        case stepped:
        case continuous:
        case single: // one line, and the next below it
            printPath (g, c, { { -8, -4 }, { 7, -4 }, { -7, 4 }, { 5, 4 } }, dashed);
            printHead (g, c + juce::Point<float> (9.0f, 4.0f), { 1, 0 });
            if (mode == single)
                printPath (g, c, { { 10.5f, 0.5f }, { 10.5f, 7.5f } }, false);
            break;
        case alternate:
            printPath (g, c, { { -9, 5 }, { -7, -5 }, { -5, 5 }, { -3, -5 }, { -1, 5 }, { 1, -5 }, { 3, 5 }, { 7, 5 } }, false);
            printHead (g, c + juce::Point<float> (10.0f, 5.0f), { 1, 0 });
            break;
        default: break;
    }
}

void printPulse (juce::Graphics& g, juce::Point<float> c, float width)
{
    g.setColour (ink);
    printPath (g, c, { { -5, 3.5f }, { -width, 3.5f }, { -width, -3.5f }, { width, -3.5f }, { width, 3.5f }, { 5, 3.5f } }, false, 1.3f);
}

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    const auto say = [&p] (const juce::String& text, float x, float y, float capitals = label, int align = 0)
    {
        p.say (text, x, y, capitals, capitals <= tiny ? Face::narrow : Face::narrowBold, ink, align);
    };

    p.line ({ { 462, 15 }, { 462, 490 } }, ink, rule);
    p.line ({ { 47, 364 }, { 455, 364 } }, ink, rule);
    p.line ({ { 470, 132 }, { 1768, 132 } }, ink, rule);
    p.line ({ { 1848, 132 }, { 1952, 132 } }, ink, rule);
    p.line ({ { 1458, 143 }, { 1458, 563 } }, ink, rule);
    p.line ({ { 1595, 265 }, { 1595, 563 } }, ink, rule);
    p.line ({ { 1731, 265 }, { 1731, 563 } }, ink, rule);

    // ---- The clock and the ways through
    say ("START/STOP", 149, 50);
    printPath (g, picture.at (149, 62), { { -7, 0 }, { 4, 0 } }, false);
    printHead (g, picture.at (149, 62) + juce::Point<float> (8.0f, 0.0f), { 1, 0 });
    say ("STEP", 149, 239);
    printPath (g, picture.at (149, 251), { { -7, 0 }, { 4, 0 } }, true);
    printHead (g, picture.at (149, 251) + juce::Point<float> (8.0f, 0.0f), { 1, 0 });
    say ("VOLTAGE CONTROLLED", 317, 34, heading);
    say ("CLOCK GENERATOR", 317, 48, heading);
    say ("SEQUENCE MODE", 317, 223);
    for (int m = 0; m < numModes - 1; ++m)
    {
        const float a = juce::degreesToRadians (modeFrom + modeStep * (float) m);
        printMode (g, m, picture.at (317, 305) + juce::Point<float> (std::sin (a) * 47.0f, -std::cos (a) * 52.0f));
    }
    say ("RANDOM", 366, 318, tiny, 1);

    for (const auto& k : knobPlaces)
    {
        const auto c = picture.at (k.x, k.y);
        const float r = (float) k.size * 0.5f;
        p.marks (c, from, to, 11, r + 3.5f, r + 9.0f, thin);
        say (k.name, k.x, k.nameY);
        say (k.low, k.x - (k.size > 50 ? 30.0f : 24.0f), k.y + (k.size > 50 ? 48.0f : 39.0f), tiny);
        say (k.high, k.x + (k.size > 50 ? 30.0f : 24.0f), k.y + (k.size > 50 ? 48.0f : 39.0f), tiny);
    }
    printPulse (g, picture.at (388, 399), 2.6f);
    printPulse (g, picture.at (362, 484), 1.1f);
    printPulse (g, picture.at (414, 484), 4.0f);

    // ---- The strip along the top
    say ("EXTERNAL CONTROL", 677, 34, heading);
    p.heading ("CLOCK SPEED", 773, 50, 690, 857, label, Face::narrowBold, 1.4f, 7.0f);
    for (const float x : { 522.0f, 606.0f })
    {
        printPath (g, picture.at (x - 18, 103), { { -4, -4 }, { 0, -4 }, { 0, 1 } }, false, 1.3f);
        printHead (g, picture.at (x - 18, 103) + juce::Point<float> (0.0f, 6.0f), { 0, 1 });
        say ("GND", x + 4, 106, tiny);
    }
    int which = 0;
    for (const auto* name : { "LINEAR IN", "x2-VOLT", "/2-VOLT" })
    {
        const float x = 690.0f + 83.5f * (float) which++;
        say (name, x, 106, tiny);
        say ("0V~+5V", x, 118, tiny);
    }
    say ("SYNC", 983, 34, heading);
    say ("SYNC SOURCE", 1130, 50);
    say ("SYNC DIVIDER", 1296, 50);
    const auto names = [&] (float middle, float top, float textY, std::initializer_list<const char*> of, std::initializer_list<float> places)
    {
        int i = 0;
        for (auto place = places.begin(); const auto* name : of)
        {
            const float stop = middle + ((float) i++ - 1.5f) * fourStops / picture.scaleX;
            p.line ({ { stop, top }, { stop, top + 5 }, { *place, top + 9 }, { *place, textY - 6 } }, ink, 1.2f);
            say (name, *place, textY, tiny);
            ++place;
        }
    };
    names (1130, 92, 118, { "INT", "USB", "MIDI", "TRIG" }, { 1077, 1111, 1147, 1184 });
    names (1296, 92, 118, { "1PPS", "2PPQ", "24PPQ", "48PPQ" }, { 1238, 1274, 1315, 1360 });
    p.mark (1492, 78);
    p.say (title, 1672, 76, 28.0f, Face::narrowBold);
    say ("MIDI OUT", 1808, 34);
    art::midiSocket (g, picture.at (1808, 92));

    // ---- The rows
    for (int i = 0; i < numColumns; ++i)
    {
        say (juce::String (i + 1), columnX (i), 148, heading);
        for (const float y : rowY)
        {
            p.marks (picture.at (columnX (i), y), from, to, 11, 25.5f, 31.0f, thin);
            say ("0", columnX (i) - 23, y + 39, tiny);
            say ("+5", columnX (i) + 23, y + 39, tiny);
        }
    }
    for (int row = 0; row < numRows; ++row)
    {
        say ("CH " + juce::String::charToString ((juce::juce_wchar) ('A' + row)), 522, rowY[row] - 22, heading);
        names (522, rowY[row] + 14, rowY[row] + 39, { "1V", "2V", "5V", "8V(Hz/V)" }, { 481, 503, 525, 558 });
    }
    say ("TRIG LEVEL", 522, 502);
    say ("5V", 510, 516, label);
    say ("10V", 536, 516, label);

    // ---- The amplifiers
    say ("TRIGGER PROCESSOR", 1698, 165, heading);
    for (const float x : { 1492.0f, 1905.0f })
    {
        say ("NORMAL", x, 167, tiny);
        say ("REVERSE", x, 249, tiny);
    }
    p.line ({ { 1508, 208 }, { 1536, 208 } }, ink, 1.6f);
    p.line ({ { 1861, 208 }, { 1889, 208 } }, ink, 1.6f);
    for (const float x : { 1560.0f, 1767.0f })
    {
        say ("INPUT", x, 238, tiny);
        say ("Vth=2.5V", x, 250, tiny);
        say ("OUTPUT", x + 69, 238, tiny);
        say ("0-15V", x + 69, 250, tiny);
    }
    say ("LOG AMP", 1528, 270);
    say ("ANTILOG AMP", 1664, 270);
    say ("ADDING AMP", 1836, 270);
    for (const float x : { 1492.0f, 1629.0f, 1767.0f, 1836.0f })
        say ("INPUT", x, 576, tiny);
    for (const float x : { 1560.0f, 1698.0f, 1905.0f })
        say ("OUTPUT", x, 576, tiny);
    for (const auto& [x, volts] : { std::pair { 1767.0f, "+5V" }, { 1836.0f, "-5V" } })
    {
        printPath (g, picture.at (x + 2, 588), { { 6, 4 }, { 0, 4 }, { 0, 0 } }, false, 1.3f);
        printHead (g, picture.at (x + 2, 588) + juce::Point<float> (0.0f, -4.5f), { 0, -1 });
        say (volts, x + 24, 592, tiny);
    }
    say ("-10V-+10V", 1905, 517);

    for (const auto& j : jacks)
    {
        say (j.top, j.x, j.topY);
        say (j.second, j.x, j.topY + 14);
    }
    for (const auto& s : slides)
        PanelPrinter::slot (g, picture.at (s.x, s.y), (float) (s.positions - 1) * s.pitch + slotEnds, slotWide, s.across);

    for (const float x : { 796.0f, 1204.0f }) // the preset bar is over the two above
        art::screw (g, { picture.x (x), (float) size::panelHeight - size::screwEdge }, size::screwRadius);
}
} // namespace

Bq10Editor::Bq10Editor (Bq10Processor& p) : PanelEditor (p)
{
    hideTitle();
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });

    const auto place = [this] (const char* id, float x, float y, int size, float first, float last)
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (id, "", at.x, at.y, size);
        k.setCap (black, ink);
        k.setTravel (juce::degreesToRadians (first), juce::degreesToRadians (last));
    };
    for (int row = 0; row < numRows; ++row)
        for (int i = 0; i < numColumns; ++i)
            place (knobSpecs[row * numColumns + i].id, columnX (i), rowY[row], 44, from, to);
    for (const auto& k : knobPlaces)
        place (knobSpecs[k.knob].id, k.x, k.y, k.size, from, to);
    place (ids::mode, 317, 305, 59, modeFrom, modeFrom + modeStep * (float) (numModes - 1));
    for (const auto& s : slides)
        slide (s.id, picture.spot (s.x, s.y), s.positions, s.across, s.pitch, s.hint);

    const auto button = [this] (const char* id, float x, float y, juce::Colour light, const char* what) -> LedButton&
    {
        const auto at = picture.spot (x, y);
        auto& b = hold (id, "", at.x, at.y, LedButton::Look::keyLamped, light, 60);
        b.setBare().setRestColour (key).setHint (what, &status);
        return b;
    };
    auto& start = button (ids::start, 149, 115, red, "START / STOP. In a song it plays while the song does");
    button (ids::step, 149, 305, juce::Colours::transparentBlack, "STEP: on to the next step, by hand. The two dotted ways wait for it");

    const auto light = [this] (float x, float y, std::function<bool()> lit)
    {
        const auto at = picture.spot (x, y);
        lamp (at.x, at.y, red, std::move (lit), 12);
    };
    light (392, 115, [&p] { return p.clockIsHigh(); });
    for (int i = 0; i < numColumns; ++i)
        light (columnX (i), 167, [&p, i] { return p.column() == i; });
    for (int row = 0; row < numRows; ++row)
        light (522, rowY[row] - 40, [&p, row] { return p.rowIsOn (row); });

    const auto bay = Bq10Engine::makePatchBay();
    for (const auto& j : jacks)
    {
        const auto at = picture.at (j.x, j.y);
        patchBay (bay, { { j.id, j.output, at.x, at.y, true } }, false);
    }
    setRoundJacks();
    onTimer = [&p, &start] { start.setLit (p.isRunning()); };
    finish();
}
} // namespace omega::bq10
