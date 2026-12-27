#include "UI/Seq1601Editor.h"
#include "Audio/Seq1601Engine.h"
#include "Plugin/Seq1601Processor.h"

#include <UI/PanelArt.h>
#include <UI/PanelPrinter.h>

namespace omega::seq1601
{
using namespace omega::ui;

namespace
{
// Every place is in the pixels of the owner's picture, 2000 wide; the strip above it is the preset bar's.
constexpr PictureMap picture { 40.0f, -20.0f, 0.757f, 1.0f };
const juce::Colour orange (0xfff26a21), ink (0xfff3f1ec), blue (0xff1f6bff), white (0xfff4f6ff), red (0xffff3b30), key (0xffeceae6);
constexpr float label = 7.0f, tiny = 5.9f, wire = 1.9f, frameLine = 4.0f;
constexpr float sliderMiddle = 375.5f, sliderTravel = 213.0f, clockMiddle = 377.0f, clockTravel = 142.0f;
constexpr float gateRow = 175.0f, gatePitch = 12.0f, jackRow = 88.0f, twoStops = 19.0f, fourStops = 12.0f;
constexpr float stepX (int i) { return i < rowLength ? 118.0f + 60.0f * (float) i : 628.0f + 60.0f * (float) (i - rowLength); }

struct Jack { const char* id; bool output; float x, y; };
constexpr Jack jacks[] =
{
    { "syncIn", false, 714, jackRow }, { "syncOut", true, 780, jackRow }, { "gateBus1", true, 1305, jackRow }, { "gateBus2", true, 1371, jackRow },
    { "gateBus3", true, 1437, jackRow }, { "position1", true, 1503, jackRow }, { "clockedGate", true, 1636, jackRow },
    { "quantA", true, 1739, jackRow }, { "quantB", true, 1895, jackRow }, { "cvIn", false, 1817, 154 },
    { "step", false, 1240, 236 }, { "start", false, 1371, 236 }, { "clockOut", true, 1569, 236 },
    { "inputA", false, 1739, 415 }, { "inputB", false, 1895, 415 }, { "startStop", false, 1437, 481 }, { "seqA", true, 1739, 481 }, { "seqB", true, 1895, 481 },
    { "reset", false, 1240, 547 }, { "stop", false, 1371, 547 }, { "midiSwitch", true, 1437, 547 }, { "clockFm", false, 1569, 547 }, { "pwm", false, 1636, 547 },
    { "multiple", false, 1717, 547 }, { "multiple1", true, 1783, 547 }, { "multiple2", true, 1849, 547 }, { "multiple3", true, 1915, 547 },
};

struct SlidePlace { const char* id; float x, y; int positions; bool across; float pitch; const char* hint; };
constexpr SlidePlace slides[] =
{
    { ids::source, 898, 85, 4, true, fourStops, "what steps it: its own clock, the song, MIDI clock, or pulses at SYNC IN" },
    { ids::divider, 1071, 85, 4, true, fourStops, "how SYNC IN is counted and SYNC OUT sent: a pulse for each step, or 2, 24 or 48 to a beat" },
    { ids::rows, 328, 549, 2, true, twoStops, "one row of sixteen steps, or two of eight that play together" },
    { ids::order, 838, 549, 2, true, twoStops, "one step after another, or any" },
    { ids::busThree, 1150, 392, 3, false, 10.0f, "what a step on GATE BUS 3 does: passed over, nothing, or back to the first" },
    { ids::startMode, 1371, 306, 2, true, twoStops, "TRIG: one press starts and the next stops. GATE: it runs while the button is held" },
};

// Signal lines: straight runs, with an arrow's head at the end if asked for.
void lead (const PanelPrinter& p, std::initializer_list<juce::Point<float>> through, bool arrow = true)
{
    juce::Path path;
    juce::Point<float> before, last;
    bool first = true;
    for (const auto& q : through)
    {
        const auto at = picture.at (q.x, q.y);
        first ? path.startNewSubPath (at) : path.lineTo (at);
        first = false;
        before = last;
        last = at;
    }
    p.g.setColour (orange);
    p.g.strokePath (path, juce::PathStrokeType (wire));
    if (! arrow)
        return;
    const auto way = (last - before) / std::max (1.0f, last.getDistanceFrom (before));
    const juce::Point<float> side { -way.y, way.x };
    juce::Path head;
    head.addTriangle (last + way * 1.5f, last - way * 7.0f + side * 3.6f, last - way * 7.0f - side * 3.6f);
    p.g.fillPath (head);
}

void printSlot (juce::Graphics& g, juce::Point<float> c, float along, float wide, bool across)
{
    const auto slot = juce::Rectangle<float> (across ? along : wide, across ? wide : along).withCentre (c);
    const float round = std::min (3.0f, wide * 0.35f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.fillRoundedRectangle (slot.expanded (0.8f).translated (0.0f, 0.8f), round);
    g.setGradientFill ({ juce::Colour (0xff020202), slot.getX(), slot.getY(), juce::Colour (0xff111111), slot.getX(), slot.getBottom(), false });
    g.fillRoundedRectangle (slot, round);
}

void printBox (const PanelPrinter& p, float l, float t, float r, float b, const char* first, const char* second)
{
    p.solid (l, t, r, b, 2.0f, orange);
    const float x = (l + r) * 0.5f, y = (t + b) * 0.5f;
    p.say (first, x, y - 7.0f, label, Face::wide);
    p.say (second, x, y + 7.0f, label, Face::wide);
}

void printPanel (juce::Graphics& g, const juce::String& title, const juce::String& second)
{
    const PanelPrinter p (g, picture, ink);
    const auto say = [&p] (const char* text, float x, float y, float capitals = label, int align = 0) { p.say (text, x, y, capitals, Face::wide, ink, align); };

    p.frame (48, 18, 1684, 608, 11.0f, orange, frameLine);
    p.frame (1296, 204, 1684, 608, 11.0f, orange, frameLine);
    p.frame (1684, 18, 1952, 608, 11.0f, orange, frameLine);

    p.say (title + "  " + second, 92, 82, 29.0f, Face::serifUpright, orange, 1);
    p.mark (598, 82);

    // ---- The steps
    for (int i = 0; i < numSteps; ++i)
    {
        const float x = stepX (i);
        printSlot (g, picture.at (x, gateRow), 2.0f * gatePitch + 25.0f, 17.0f, false);
        printSlot (g, picture.at (x, sliderMiddle), sliderTravel + 42.0f, 9.0f, false);
        say (juce::String (i + 1).toRawUTF8(), x, 234);
        for (int volt = 0; volt <= 4; ++volt)
        {
            const float y = sliderMiddle + sliderTravel * (0.5f - (float) volt * 0.25f);
            p.line ({ { x - 24, y }, { x - 13, y } }, ink, 2.2f);
            p.line ({ { x + 13, y }, { x + 24, y } }, ink, 2.2f);
        }
        lead (p, { { x, 512 }, { x, 526 } });
        if (i % rowLength != rowLength - 1)
            for (const float y : { gateRow - gatePitch, gateRow, gateRow + gatePitch })
                p.line ({ { x + 18, y }, { x + 42, y } }, orange, wire);
    }
    for (const float y : { gateRow - gatePitch, gateRow, gateRow + gatePitch })
        p.line ({ { stepX (7) + 18, y }, { stepX (8) - 18, y } }, orange, wire);
    p.line ({ { 103, 208 }, { 116, 219 }, { 530, 219 } }, orange, wire);
    p.line ({ { 636, 219 }, { 1050, 219 }, { 1063, 208 } }, orange, wire);
    say ("GATE ASSIGN", 583, 219);
    lead (p, { { 95, 530 }, { 562, 530 } });
    lead (p, { { 605, 530 }, { 1072, 530 } });
    say ("A", 574, 530);
    say ("B", 1084, 530);
    say ("16/1", 290, 549, label, -1);
    say ("8/2", 366, 549, label, 1);
    say ("SEQUENTIAL", 800, 549, label, -1);
    say ("RANDOM", 876, 549, label, 1);

    // ---- The gate busses
    p.line ({ { 1066, 163 }, { 1094, 163 } }, orange, wire);
    p.line ({ { 1066, 175 }, { 1094, 175 } }, orange, wire);
    p.line ({ { 1066, 187 }, { 1094, 187 } }, orange, wire);
    say ("GATE BUS 1", 1136, 163, tiny);
    say ("GATE BUS 2", 1136, 175, tiny);
    say ("GATE BUS 3", 1136, 187, tiny);
    lead (p, { { 1178, 163 }, { 1544, 163 } });
    lead (p, { { 1305, 163 }, { 1305, 116 } });
    lead (p, { { 1178, 175 }, { 1371, 175 }, { 1371, 116 } });
    lead (p, { { 1178, 187 }, { 1437, 187 }, { 1437, 116 } });
    p.dot (picture.at (1305, 163), 3.0f, orange);
    p.dot (picture.at (1086, 187), 3.0f, orange);
    lead (p, { { 1086, 187 }, { 1086, 392 }, { 1130, 392 } });
    lead (p, { { 1503, 216 }, { 1503, 175 }, { 1544, 175 } });
    lead (p, { { 1590, 168 }, { 1636, 168 }, { 1636, 116 } });
    {
        const auto area = picture.box (1546, 148, 1594, 189);
        juce::Path gate;
        gate.addRoundedRectangle (area.getX(), area.getY(), area.getWidth(), area.getHeight(), area.getWidth() * 0.5f, area.getHeight() * 0.5f, false, true, false, true);
        g.setColour (orange);
        g.fillPath (gate);
        say ("AND", 1567, 168, 6.6f);
    }
    const auto over = [&say] (float x, std::initializer_list<const char*> lines, float last)
    {
        float y = last - 13.0f * (float) (lines.size() - 1);
        for (const auto* l : lines)
        {
            say (l, x, y);
            y += 13.0f;
        }
    };
    over (1305, { "GATE", "BUS", "1" }, 59);
    over (1371, { "GATE", "BUS", "2" }, 59);
    over (1437, { "GATE", "BUS", "3" }, 59);
    over (1503, { "POSITION", "1", "OUT" }, 59);
    over (1636, { "CLOCKED", "GATE 1", "OUT" }, 59);

    // ---- Sync
    say ("SYNC", 748, 34);
    say ("IN", 714, 60);
    say ("OUT", 780, 60);
    say ("SYNC SOURCE", 898, 34);
    say ("SYNC DIVIDER", 1071, 34);
    say ("MIDI OUT", 1194, 34);
    const auto names = [&] (float middle, std::initializer_list<const char*> of, std::initializer_list<float> places)
    {
        int i = 0;
        for (auto place = places.begin(); const auto* name : of)
        {
            const float stop = middle + ((float) i++ - 1.5f) * fourStops / picture.scaleX;
            p.say (name, *place, 47, tiny, Face::narrowBold);
            p.line ({ { *place, 54 }, { *place, 59 }, { stop, 64 }, { stop, 71 } }, orange, 1.4f);
            ++place;
        }
    };
    names (898, { "INT", "USB", "MIDI", "TRIG" }, { 843, 879, 917, 955 });
    names (1071, { "1PPS", "2PPQ", "24PPQ", "48PPQ" }, { 1013, 1050, 1092, 1138 });
    art::midiSocket (g, picture.at (1194, 92));

    // ---- Step and reset
    say ("STEP", 1240, 205);
    lead (p, { { 1240, 262 }, { 1240, 275 } });
    say ("SKIP", 1150, 352);
    say ("OFF", 1170, 392, label, 1);
    say ("RESET", 1150, 433);
    lead (p, { { 1150, 342 }, { 1150, 328 }, { 1190, 328 } });
    lead (p, { { 1150, 443 }, { 1150, 455 }, { 1190, 455 } });
    lead (p, { { 1240, 522 }, { 1240, 507 } });
    say ("RESET", 1240, 580);

    // ---- Start and stop
    say ("START", 1371, 267);
    p.line ({ { 1371, 276 }, { 1371, 288 } }, orange, wire);
    say ("TRIG", 1334, 306, label, -1);
    say ("GATE", 1408, 306, label, 1);
    lead (p, { { 1371, 325 }, { 1371, 337 } });
    lead (p, { { 1371, 520 }, { 1371, 441 } });
    lead (p, { { 1437, 427 }, { 1437, 392 }, { 1421, 392 } });
    say ("START/", 1437, 438);
    say ("STOP", 1437, 451);
    lead (p, { { 1437, 522 }, { 1437, 508 } });
    say ("STOP", 1371, 580);
    say ("MIDI", 1437, 580);
    say ("SWITCH OUT", 1437, 593);

    // ---- The clock
    lead (p, { { 1543, 234 }, { 1520, 234 } });
    say ("CLOCK", 1597, 229, label, 1);
    say ("OUT", 1605, 242, label, 1);
    say ("CLOCK", 1503, 258);
    say ("FREQ", 1503, 271);
    say ("FM", 1569, 271);
    say ("PULSE", 1636, 258);
    say ("WIDTH", 1636, 271);
    for (const float x : { 1503.0f, 1569.0f, 1636.0f })
    {
        printSlot (g, picture.at (x, clockMiddle), clockTravel + 42.0f, 9.0f, false);
        for (int i = 0; i <= 3; ++i)
        {
            const float y = clockMiddle + clockTravel * (0.5f - (float) i / 3.0f);
            p.line ({ { x - 25, y }, { x - 14, y } }, ink, 2.2f);
            p.line ({ { x + 14, y }, { x + 25, y } }, ink, 2.2f);
        }
    }
    say ("CLOCK FM", 1562, 517);
    say ("PWM", 1636, 517);
    lead (p, { { 1569, 507 }, { 1569, 480 } });
    printBox (p, 1531, 571, 1609, 602, "GATE BUS", "1");

    // ---- The quantizers
    over (1739, { "QUANTIZED", "OUTPUT A" }, 59);
    over (1895, { "QUANTIZED", "OUTPUT B" }, 59);
    say ("CV INPUT", 1817, 126);
    p.dot (picture.at (1817, 203), 3.0f, orange);
    p.line ({ { 1817, 180 }, { 1817, 203 } }, orange, wire);
    lead (p, { { 1817, 203 }, { 1760, 203 } });
    lead (p, { { 1817, 203 }, { 1874, 203 } });
    for (const float x : { 1739.0f, 1895.0f })
    {
        lead (p, { { x, 192 }, { x, 116 } });
        lead (p, { { x, 270 }, { x, 218 } });
        lead (p, { { x, 374 }, { x, 325 } });
        lead (p, { { x, 454 }, { x, 443 } });
        const auto c = picture.at (x, 203);
        g.setColour (orange);
        g.drawEllipse (juce::Rectangle<float> (19.0f, 19.0f).withCentre (c), 2.0f);
        g.fillRect (juce::Rectangle<float> (11.0f, 2.0f).withCentre (c));
        g.fillRect (juce::Rectangle<float> (2.0f, 11.0f).withCentre (c));
    }
    printBox (p, 1694, 271, 1784, 320, "QUANTIZER", "A");
    printBox (p, 1850, 271, 1940, 320, "QUANTIZER", "B");
    say ("INPUT A", 1739, 385);
    say ("INPUT B", 1895, 385);
    say ("SEQUENCER", 1817, 475);
    say ("OUTPUTS", 1817, 488);
    say ("A", 1739, 512);
    say ("B", 1895, 512);
    for (const float x : { 1717.0f, 1783.0f, 1849.0f })
        p.line ({ { x + 24, 547 }, { x + 42, 547 } }, orange, wire);
    say ("MULTIPLE", 1817, 580);

    for (const auto& s : slides)
        printSlot (g, picture.at (s.x, s.y), (float) (s.positions - 1) * s.pitch + 25.0f, 17.0f, s.across);
}
} // namespace

Seq1601Editor::Seq1601Editor (Seq1601Processor& p) : PanelEditor (p)
{
    hideTitle();
    const auto& info = p.getProductInfo();
    paintExtras ([title = juce::String (info.panelTitle), second = juce::String (info.panelLine1)] (juce::Graphics& g) { printPanel (g, title, second); });

    std::array<PanelKnob*, numSteps> steps {};
    for (int i = 0; i < numSteps; ++i)
    {
        const auto at = picture.spot (stepX (i), sliderMiddle);
        steps[(size_t) i] = &slimFader (sliderSpecs[i].id, at.x, at.y, juce::roundToInt (sliderTravel));
        slide (ids::gates[i], picture.spot (stepX (i), gateRow), 3, false, gatePitch, "the gate bus this step sounds on. A step on bus 1 plays a note");
    }
    const auto clockSlider = [this] (int which, float x)
    {
        const auto at = picture.spot (x, clockMiddle);
        auto& f = slimFader (sliderSpecs[which].id, at.x, at.y, juce::roundToInt (clockTravel));
        f.setLight (red, true);
        return &f;
    };
    clockSlider (clockRate, 1503);
    clockSlider (clockFm, 1569);
    clockSlider (pulseWidth, 1636);
    for (const auto& s : slides)
        slide (s.id, picture.spot (s.x, s.y), s.positions, s.across, s.pitch, s.hint);

    const auto button = [this] (const char* id, const char* name, float x, float y, juce::Colour lamp, const char* what) -> LedButton&
    {
        const auto at = picture.spot (x, y);
        auto& b = hold (id, name, at.x, at.y, LedButton::Look::keyLamped, lamp, 58);
        b.setBare().setRestColour (key).setHint (what, &status);
        return b;
    };
    button (ids::step, "", 1240, 330, juce::Colours::transparentBlack, "STEP: on to the next step, by hand");
    button (ids::reset, "", 1240, 455, juce::Colours::transparentBlack, "RESET: back to the first step");
    auto& start = button (ids::start, "", 1371, 392, red, "START / STOP. In a song it plays while the song does");

    const auto clockLamp = picture.spot (1503, 234);
    lamp (clockLamp.x, clockLamp.y, red, [&p] { return p.clockIsHigh(); }, 12);

    const auto bay = Seq1601Engine::makePatchBay();
    for (const auto& j : jacks)
    {
        const auto at = picture.at (j.x, j.y);
        patchBay (bay, { { j.id, j.output, at.x, at.y, true } }, false);
    }
    setRoundJacks();

    // The sliders' lights are blue and white in pairs, dim until their step plays.
    const auto show = [this, &p, &start, steps]
    {
        const bool two = choiceOf (ids::rows) == twoEights;
        for (int i = 0; i < numSteps; ++i)
        {
            const bool here = two ? p.position (i / rowLength) == i % rowLength : p.position (0) == i;
            steps[(size_t) i]->setLight (i % 4 < 2 ? blue : white, here);
        }
        start.setLit (p.isRunning());
    };
    show();
    onTimer = show;
    finish();
}
} // namespace omega::seq1601
