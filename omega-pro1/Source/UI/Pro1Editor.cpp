#include "UI/Pro1Editor.h"
#include "Audio/Pro1Engine.h"
#include "Plugin/Pro1Processor.h"

#include <UI/PanelArt.h>
#include <UI/PanelPrinter.h>

namespace omega::pro1
{
using namespace omega::ui;

namespace
{
// Every place is in the pixels of the owner's picture, 2000 wide. The panel here is narrower for its height, so a knob and
// what is printed round it are a little smaller than the picture's and stay round.
constexpr PictureMap picture { 40.0f, -4.0f, 0.757f, 1.007f };
constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
constexpr int knobSize = 44;
constexpr float tickFrom = 24.5f, tickTo = 32.0f, numbersAt = 39.0f; // from a knob's middle
constexpr float rowA = 187, rowB = 349, rowC = 511, legend = 7.4f, small = 6.7f, numbers = 6.3f, twoStops = 19.0f, threeStops = 10.0f;
const juce::Colour ink (0xfff1f0ea), black (0xff0b0b0c);

enum class Scale { tenths, bipolar, octaves };
struct KnobPlace { const char* id; float x, y; Scale scale; const char *name, *second; };
constexpr KnobPlace knobPlaces[] =
{
    { knobSpecs[filEnvAmount].id, 140, 139, Scale::tenths, "AMOUNT", "" }, { knobSpecs[oscBAmount].id, 140, 313, Scale::tenths, "AMOUNT", "" },
    { knobSpecs[lfoAmount].id, 140, 487, Scale::tenths, "AMOUNT", "" },
    { knobSpecs[oscAFrequency].id, 448, rowA, Scale::bipolar, "FREQUENCY", "" }, { ids::oscAOctave, 568, rowA, Scale::octaves, "OCTAVE", "" },
    { knobSpecs[oscAWidth].id, 796, rowA, Scale::tenths, "PULSE WIDTH", "" },
    { knobSpecs[oscALevel].id, 994, rowA, Scale::tenths, "OSC A", "" }, { knobSpecs[oscBLevel].id, 1114, rowA, Scale::tenths, "OSC B", "" },
    { knobSpecs[noiseLevel].id, 1234, rowA, Scale::tenths, "NOISE/EXT", "" },
    { knobSpecs[cutoff].id, 1384, rowA, Scale::tenths, "CUTOFF", "" }, { knobSpecs[resonance].id, 1503, rowA, Scale::tenths, "RESONANCE", "" },
    { knobSpecs[envAmount].id, 1623, rowA, Scale::tenths, "ENVELOPE", "AMOUNT" }, { knobSpecs[keyboardAmount].id, 1743, rowA, Scale::tenths, "KEYBOARD", "AMOUNT" },
    { knobSpecs[oscBFrequency].id, 448, rowB, Scale::bipolar, "FREQUENCY", "" }, { ids::oscBOctave, 568, rowB, Scale::octaves, "OCTAVE", "" },
    { knobSpecs[oscBWidth].id, 856, rowB, Scale::tenths, "PULSE WIDTH", "" }, { knobSpecs[glide].id, 1150, rowB, Scale::tenths, "RATE", "" },
    { knobSpecs[filterAttack].id, 1384, rowB, Scale::tenths, "ATTACK", "" }, { knobSpecs[filterDecay].id, 1503, rowB, Scale::tenths, "DECAY", "" },
    { knobSpecs[filterSustain].id, 1623, rowB, Scale::tenths, "SUSTAIN", "" }, { knobSpecs[filterRelease].id, 1743, rowB, Scale::tenths, "RELEASE", "" },
    { knobSpecs[lfoRate].id, 448, rowC, Scale::tenths, "FREQUENCY", "" },
    { knobSpecs[ampAttack].id, 1384, rowC, Scale::tenths, "ATTACK", "" }, { knobSpecs[ampDecay].id, 1503, rowC, Scale::tenths, "DECAY", "" },
    { knobSpecs[ampSustain].id, 1623, rowC, Scale::tenths, "SUSTAIN", "" }, { knobSpecs[ampRelease].id, 1743, rowC, Scale::tenths, "RELEASE", "" },
    { knobSpecs[masterTune].id, 1881, rowB, Scale::bipolar, "MASTER TUNE", "" }, { knobSpecs[volume].id, 1881, rowC, Scale::tenths, "VOLUME", "" },
};

// A slide switch: what is printed over it, under it and beside its middle. Its first position is the lowest.
enum class Wave { none, saw, triangle, pulse };
struct SwitchPlace { const char* id; float x, y; int positions; const char *top, *bottom, *middle; Wave wave; const char* hint; };
constexpr SwitchPlace switchPlaces[] =
{
    { switchSpecs[envByWheel].id, 238, 139, 2, "WHEEL", "DIRECT", "", Wave::none, "the filter's envelope modulates by the wheel, or directly" },
    { switchSpecs[oscBByWheel].id, 238, 313, 2, "WHEEL", "DIRECT", "", Wave::none, "oscillator B modulates by the wheel, or directly" },
    { switchSpecs[lfoByWheel].id, 238, 487, 2, "WHEEL", "DIRECT", "", Wave::none, "the LFO modulates by the wheel, or directly" },
    { switchSpecs[oscASaw].id, 652, rowA, 2, "", "", "", Wave::saw, "a sawtooth from oscillator A" },
    { switchSpecs[oscAPulse].id, 712, rowA, 2, "", "", "", Wave::pulse, "a pulse from oscillator A" },
    { switchSpecs[oscSync].id, 880, rowA, 2, "SYNC", "OFF", "", Wave::none, "oscillator A starts over each time B does" },
    { switchSpecs[oscBSaw].id, 652, rowB, 2, "", "", "", Wave::saw, "a sawtooth from oscillator B" },
    { switchSpecs[oscBTriangle].id, 712, rowB, 2, "", "", "", Wave::triangle, "a triangle from oscillator B" },
    { switchSpecs[oscBPulse].id, 772, rowB, 2, "", "", "", Wave::pulse, "a pulse from oscillator B" },
    { switchSpecs[oscBLow].id, 940, rowB, 2, "LO FREQ", "NORMAL", "", Wave::none, "oscillator B runs seven octaves lower, as a second LFO" },
    { switchSpecs[oscBKeyboard].id, 1000, rowB, 2, "KYBD", "OFF", "", Wave::none, "oscillator B follows the keyboard, or stays at one pitch" },
    { switchSpecs[glideAuto].id, 1234, rowB, 2, "AUTO", "NORMAL", "", Wave::none, "AUTO glides only between keys played joined up" },
    { switchSpecs[lfoSaw].id, 532, rowC, 2, "", "", "", Wave::saw, "a sawtooth from the LFO" },
    { switchSpecs[lfoTriangle].id, 592, rowC, 2, "", "", "", Wave::triangle, "a triangle from the LFO" },
    { switchSpecs[lfoPulse].id, 652, rowC, 2, "", "", "", Wave::pulse, "a square from the LFO" },
    { ids::bank, 772, rowC, 3, "SEQ 1", "SEQ 2", "OFF", Wave::none, "plays one of the sequencer's two banks" },
    { switchSpecs[record].id, 832, rowC, 2, "RECORD", "PLAY", "", Wave::none, "RECORD writes each key into the bank SEQUENCER is at; to PLAY and back writes a rest" },
    { ids::arpeggio, 940, rowC, 3, "UP", "UP/DOWN", "OFF", Wave::none, "plays the held keys one by one" },
    { switchSpecs[poly].id, 1054, rowC, 2, "POLY", "MONO", "", Wave::none, "POLY gives oscillator A the lowest key and B the highest" },
    { switchSpecs[retrigger].id, 1114, rowC, 2, "RETRIG", "NORMAL", "", Wave::none, "RETRIG starts the envelopes at every key and plays the last; NORMAL plays the lowest" },
    { switchSpecs[repeatExternal].id, 1174, rowC, 2, "", "NORMAL", "", Wave::none, "the LFO, or the GATE/CLK socket, starts the envelopes over and over" },
    { switchSpecs[drone].id, 1234, rowC, 2, "DRONE", "OFF", "", Wave::none, "sounds without a key" },
};
constexpr float destinationRows[numDestinations] = { 109, 211, 313, 415, 516 };
constexpr const char* destinationNames[numDestinations] = { "OSC A FREQ", "OSC A PW", "OSC B FREQ", "OSC B PW", "FILTER" };
constexpr float destinationX = 322, jackRow = 84, extraRow = 604, syncX = 838, stepsX = 1088, stepsPitch = 14.0f;

struct Jack { const char* id; bool output; float x; const char* name; };
constexpr Jack jacks[] =
{
    { "modWheelCv", false, 600, "MOD WH CV" }, { "oscCv", false, 684, "OSC CV" }, { "gateClock", false, 768, "GATE/CLK" }, { "lfoCv", false, 852, "LFO CV" },
    { "lfoOut", true, 936, "LFO OUT" }, { "keyboardCv", true, 1020, "KYBD CV" }, { "gate", true, 1104, "GATE" }, { "ext", false, 1188, "EXT" },
    { "mixer", true, 1272, "MIXER" }, { "cutoffCv", false, 1356, "CUTOFF CV" }, { "resoCv", false, 1440, "RESO CV" }, { "filterEnv", true, 1524, "FILTER ENV" },
    { "ampEnv", true, 1608, "AMP ENV" }, { "phones", true, 1692, "PHONES" }, { "audio", true, 1776, "AUDIO OUT" },
};

float angleOf (Scale scale, int mark) { return scale == Scale::octaves ? 315.0f + 30.0f * (float) mark : 210.0f + 30.0f * (float) mark; }

void printScale (const PanelPrinter& p, const KnobPlace& k)
{
    const auto c = picture.at (k.x, k.y);
    p.g.setFont (p.fontOf (Face::square, numbers));
    for (int i = 0; i < (k.scale == Scale::octaves ? 4 : 11); ++i)
    {
        const float a = angleOf (k.scale, i) * degree;
        const juce::Point<float> way { std::sin (a), -std::cos (a) };
        p.g.setColour (ink);
        p.g.drawLine ({ c + way * tickFrom, c + way * tickTo }, 1.4f);
        const int number = k.scale == Scale::bipolar ? std::abs (i - 5) : i;
        p.g.drawText (juce::String (number), juce::Rectangle<float> (20.0f, 12.0f).withCentre (c + way * numbersAt), juce::Justification::centred, false);
    }
    const bool amount = k.x < 200.0f; // MODULATION's are nearer
    p.say (k.name, k.x, k.y + (amount ? 60.0f : 61.0f), legend, Face::square);
    p.say (k.second, k.x, k.y + 76.0f, legend, Face::square);
}

void printWave (const PanelPrinter& p, Wave wave, float px, float py)
{
    const auto c = picture.at (px, py);
    juce::Path line;
    const auto draw = [&line, c] (std::initializer_list<juce::Point<float>> points)
    {
        line.startNewSubPath (c + *points.begin());
        for (const auto& q : points)
            line.lineTo (c + q);
    };
    if (wave == Wave::saw)
        draw ({ { -9, 6 }, { 5, -6 }, { 5, 6 }, { 9, 6 } });
    else if (wave == Wave::triangle)
        draw ({ { -8, 6 }, { 0, -6 }, { 8, 6 } });
    else if (wave == Wave::pulse)
        draw ({ { -9, 6 }, { -4, 6 }, { -4, -6 }, { 4, -6 }, { 4, 6 }, { 9, 6 } });
    p.g.setColour (ink);
    p.g.strokePath (line, juce::PathStrokeType (1.8f));
}

// The slot a switch's cap runs in, cut into the panel.
void printSlot (juce::Graphics& g, juce::Point<float> c, float travel, bool across = false)
{
    const float along = travel + 25.0f, wide = 17.0f;
    const auto slot = juce::Rectangle<float> (across ? along : wide, across ? wide : along).withCentre (c);
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.fillRoundedRectangle (slot.expanded (0.8f).translated (0.0f, 0.8f), 2.0f);
    g.setGradientFill ({ juce::Colour (0xff020202), slot.getX(), slot.getY(), juce::Colour (0xff131313), slot.getX(), slot.getBottom(), false });
    g.fillRoundedRectangle (slot, 1.6f);
}

// A frame whose top line stops either side of its heading.
void printFrame (const PanelPrinter& p, float l, float t, float r, float b, const char* name)
{
    constexpr float capitals = 9.0f;
    const auto area = picture.box (l, t, r, b);
    const float half = p.lineOf (name, capitals, Face::square).getBoundingBox (0, -1, true).getWidth() * 0.5f + 6.0f;
    {
        const juce::Graphics::ScopedSaveState keep (p.g);
        p.g.excludeClipRegion (juce::Rectangle<float> (half * 2.0f, 12.0f).withCentre ({ area.getCentreX(), area.getY() }).toNearestInt());
        p.g.setColour (ink);
        p.g.drawRoundedRectangle (area, 11.0f, 2.4f);
    }
    p.say (name, (l + r) * 0.5f, t, capitals, Face::square);
}

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    const auto say = [&p] (const char* text, float x, float y, float capitals = small, int align = 0) { p.say (text, x, y, capitals, capitals == legend ? Face::square : Face::narrowBold, ink, align); };

    printFrame (p, 75, 45, 366, 583, "MODULATION");
    printFrame (p, 381, 117, 911, 260, "OSCILLATOR A");
    printFrame (p, 926, 117, 1301, 260, "MIXER");
    printFrame (p, 1316, 117, 1811, 422, "FILTER");
    printFrame (p, 381, 279, 1043, 422, "OSCILLATOR B");
    printFrame (p, 1058, 279, 1301, 422, "GLIDE");
    printFrame (p, 381, 441, 705, 583, "LFO/CLOCK");
    printFrame (p, 720, 441, 879, 583, "SEQUENCER");
    printFrame (p, 893, 441, 990, 583, "ARP");
    printFrame (p, 1005, 441, 1301, 583, "MODE");
    printFrame (p, 1316, 441, 1811, 583, "AMPLIFIER");

    p.solid (381, 38, 553, 101, 6.0f, ink);
    p.say (title, 467, 70, 25.0f, Face::serifBold, juce::Colour (0xff101010));
    p.mark (1881, 84);

    for (const auto& k : knobPlaces)
        printScale (p, k);

    // MODULATION's headings, and the line between where it comes from and where it goes.
    p.heading ("FROM", 180, 64, 84, 262, legend, Face::square, 1.8f);
    p.heading ("TO", 322, 64, 286, 358, legend, Face::square, 1.8f);
    p.line ({ { 274, 72 }, { 274, 573 } }, ink, 2.0f);
    for (const auto& [name, y] : { std::pair { "FIL ENV", 139.0f }, { "OSC B", 313.0f }, { "LFO", 487.0f } })
    {
        say ("ROUTE", 238, y + 60, legend);
        say (name, 194, y + 76, legend);
    }
    for (int d = 0; d < numDestinations; ++d)
    {
        const float y = destinationRows[d];
        say ("WH", 307, y - 23, small, -1);
        say ("OFF", 307, y, small, -1);
        say ("DIR", 307, y + 23, small, -1);
        say (destinationNames[d], 320, y + 41, 7.0f);
        printSlot (g, picture.at (destinationX, y), 2.0f * threeStops);
    }

    for (const auto& s : switchPlaces)
    {
        const bool low = s.y == rowA; // SYNC's names are nearer than the others'
        say (s.top, s.x, s.y - 37);
        say (s.bottom, s.x, s.y + 37);
        say (s.middle, s.x + 17, s.y, small, 1);
        printWave (p, s.wave, s.x, s.y - (low ? 43.0f : 42.0f));
        printSlot (g, picture.at (s.x, s.y), s.positions == 3 ? 2.0f * threeStops : twoStops);
    }
    say ("REPEAT", 1174, rowC - 49);
    say ("/EXT", 1174, rowC - 37);
    say ("GATE", 1278, rowC - 19);
    p.heading ("SHAPE", 682, rowA + 41, 636, 728, legend, Face::square, 1.8f);
    p.heading ("SHAPE", 712, rowB + 41, 650, 774, legend, Face::square, 1.8f);
    p.heading ("SHAPE", 592, rowC + 41, 530, 654, legend, Face::square, 1.8f);
    say ("POWER", 1881, 445);
    say ("MIDI IN", 1881, 247, legend);
    art::midiSocket (g, picture.at (1881, rowA));

    // The sockets' names, with a mark for in (down) or out (up), and the lines between those joined inside.
    for (const auto& [from, to] : { std::pair { 684.0f, 768.0f }, { 1020.0f, 1104.0f } })
        p.line ({ { from + 20, jackRow }, { to - 20, jackRow } }, ink, 2.2f);
    for (const auto& j : jacks)
    {
        say (j.name, j.x, 45);
        const auto c = picture.at (j.x, j.output ? 35.5f : 55.5f);
        juce::Path mark;
        const float up = j.output ? -1.0f : 1.0f;
        mark.addTriangle (c.x - 2.8f, c.y - 1.9f * up, c.x + 2.8f, c.y - 1.9f * up, c.x, c.y + 1.9f * up);
        g.setColour (ink);
        g.fillPath (mark);
    }

    // Ours: the song's steps.
    say ("SONG SYNC", syncX - 66, extraRow, small, -1);
    say ("OFF", syncX - 34, extraRow, small, -1);
    say ("ON", syncX + 34, extraRow, small, 1);
    say ("STEPS PER BEAT", stepsX - 72, extraRow, small, -1);
    say ("1", stepsX - 50, extraRow, small, -1);
    say ("8", stepsX + 50, extraRow, small, 1);
    printSlot (g, picture.at (syncX, extraRow), twoStops, true);
    printSlot (g, picture.at (stepsX, extraRow), 3.0f * stepsPitch, true);

    for (const float x : { 677.0f, 1323.0f })
        for (const float y : { size::screwEdge, (float) size::panelHeight - size::screwEdge })
            art::screw (g, { picture.x (x), y }, size::screwRadius);
}
} // namespace

Pro1Editor::Pro1Editor (Pro1Processor& p) : PanelEditor (p)
{
    hideTitle();
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addSwitches();
    const auto gate = picture.spot (1278, rowC), power = picture.spot (1881, 429);
    lamp (gate.x, gate.y, colour::bitOn, [&p] { return p.gateIsOn(); }, 13);
    lamp (power.x, power.y, juce::Colour (0xffffa21a), [] { return true; }, 12);
    addJacks();
    finish();
}

void Pro1Editor::addKnobs()
{
    for (const auto& k : knobPlaces)
    {
        const auto at = picture.spot (k.x, k.y);
        auto& made = knob (k.id, "", at.x, at.y, knobSize);
        made.setCap (black, ink);
        made.setTravel (angleOf (k.scale, 0) * degree, angleOf (k.scale, k.scale == Scale::octaves ? 3 : 10) * degree);
    }
}

void Pro1Editor::addSwitches()
{
    for (const auto& s : switchPlaces)
        slide (s.id, picture.spot (s.x, s.y), s.positions, false, s.positions == 3 ? threeStops : twoStops, s.hint);
    for (int d = 0; d < numDestinations; ++d)
        slide (destinationSpecs[d].id, picture.spot (destinationX, destinationRows[d]), 3, false, threeStops, "takes what is routed to the WHEEL, nothing, or what is routed DIRECT");
    slide (ids::hostSync, picture.spot (syncX, extraRow), 2, true, twoStops, "the sequencer and the arpeggiator step with the song instead of the LFO/CLOCK");
    slide (ids::hostSteps, picture.spot (stepsX, extraRow), 4, true, stepsPitch, "how many steps in one of the song's beats: 1, 2, 4 or 8");
}

void Pro1Editor::addJacks()
{
    const auto bay = Pro1Engine::makePatchBay();
    for (const auto& j : jacks)
    {
        const auto at = picture.at (j.x, jackRow);
        patchBay (bay, { { j.id, j.output, at.x, at.y, true } }, false);
    }
    setRoundJacks();
}
} // namespace omega::pro1
