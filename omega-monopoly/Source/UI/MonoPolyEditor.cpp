#include "UI/MonoPolyEditor.h"
#include "Plugin/MonoPolyProcessor.h"

#include <UI/PanelArt.h>
#include <UI/PanelPrinter.h>

#include <omega_monopoly_art.h>

namespace omega::monopoly
{
using namespace omega::ui;

namespace
{
// Every place is in the pixels of the owner's picture, 2000 wide, and the same map is in tools/panel-art/render.py. The
// panel here is narrower for its height, so its knobs are a little smaller than the picture's and stay round.
constexpr PictureMap picture { 62.0f, 20.0f, 1456.0f / 1876.0f, 1.16f };
constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
constexpr int knobSize = 47;
constexpr float tickFrom = 26.0f, tickTo = 30.5f, numbersAt = 36.0f; // from a knob's middle
constexpr float rows[4] = { 92, 214, 337, 461 };
constexpr float nameUnder = 47.0f, headingUnder = 62.0f;             // from a row's middle
constexpr float legend = 6.9f, heading = 8.6f, small = 6.1f, tight = 5.3f, numbers = 6.0f; // tight: where three switches share a plate
constexpr float pitchOfThree = 14.0f, pitchOfTwo = 14.0f, extraRow = 553.0f;
const juce::Colour ink (0xfff1f1ee), white (0xffd9d9d4), yellow (0xfff6efa4), line (0xff17181a), red (0xffff4a2a);

// The sockets, at the back of the original: along the bottom edge here, each name before its socket.
struct SocketPlace { const char* id; bool output; float x; const char* name; };
constexpr SocketPlace socketPlaces[] = { { "cvIn", false, 146, "CV IN" }, { "trigIn", false, 252, "TRIG IN" }, { "vco", false, 336, "VCO" }, { "vcf", false, 418, "VCF" }, { "arpeggio", false, 500, "ARP" },
                                         { "cvOut", true, 1500, "CV OUT" }, { "trigOut", true, 1640, "TRIG OUT" }, { "output", true, 1770, "OUTPUT" } };
enum class Scale { tenths, bipolar, tune, waves, mgWaves, octaves };
struct KnobPlace { const char* id; float x; int row; Scale scale; const char* name; };
constexpr float vcoX[4] = { 1057, 1173, 1289, 1405 };
constexpr KnobPlace knobPlaces[] =
{
    { knobSpecs[portamento].id, 942, 0, Scale::tenths, "TIME" }, { knobSpecs[masterTune].id, 1057, 0, Scale::tune, "" },
    { choiceSpecs[wave1].id, vcoX[1], 0, Scale::waves, "WAVEFORM" }, { choiceSpecs[octave1].id, vcoX[2], 0, Scale::octaves, "OCTAVE" }, { knobSpecs[level1].id, vcoX[3], 0, Scale::tenths, "LEVEL" },
    { knobSpecs[cutoff].id, 1520, 0, Scale::tenths, "CUTOFF" }, { knobSpecs[resonance].id, 1636, 0, Scale::tenths, "RESONANCE" },
    { knobSpecs[envAmount].id, 1752, 0, Scale::bipolar, "EG INTENSITY" }, { knobSpecs[keyTrack].id, 1864, 0, Scale::tenths, "KBD TRACK" },

    { knobSpecs[volume].id, 135, 1, Scale::tenths, "VOLUME" }, { knobSpecs[mg1Rate].id, 364, 1, Scale::tenths, "FREQUENCY" }, { knobSpecs[mg2Rate].id, 479, 1, Scale::tenths, "FREQUENCY" },
    { knobSpecs[pwmAmount].id, 711, 1, Scale::tenths, "INTENSITY" }, { knobSpecs[pulseWidth].id, 826, 1, Scale::tenths, "WIDTH" }, { knobSpecs[detune].id, 942, 1, Scale::tenths, "" },
    { knobSpecs[tune2].id, vcoX[0], 1, Scale::tune, "TUNE" }, { choiceSpecs[wave2].id, vcoX[1], 1, Scale::waves, "WAVEFORM" }, { choiceSpecs[octave2].id, vcoX[2], 1, Scale::octaves, "OCTAVE" }, { knobSpecs[level2].id, vcoX[3], 1, Scale::tenths, "LEVEL" },
    { knobSpecs[filterAttack].id, 1520, 1, Scale::tenths, "ATTACK" }, { knobSpecs[filterDecay].id, 1636, 1, Scale::tenths, "DECAY" },
    { knobSpecs[filterSustain].id, 1752, 1, Scale::tenths, "SUSTAIN" }, { knobSpecs[filterRelease].id, 1864, 1, Scale::tenths, "RELEASE" },

    { knobSpecs[bendAmount].id, 135, 2, Scale::tenths, "INTENSITY" }, { knobSpecs[mg1Amount].id, 248, 2, Scale::tenths, "INTENSITY" },
    { choiceSpecs[mg1Wave].id, 364, 2, Scale::mgWaves, "WAVEFORM" }, { knobSpecs[crossMod].id, 479, 2, Scale::tenths, "X-MOD" }, { knobSpecs[freqMod].id, 595, 2, Scale::tenths, "FREQ MOD" },
    { knobSpecs[tune3].id, vcoX[0], 2, Scale::tune, "TUNE" }, { choiceSpecs[wave3].id, vcoX[1], 2, Scale::waves, "WAVEFORM" }, { choiceSpecs[octave3].id, vcoX[2], 2, Scale::octaves, "OCTAVE" }, { knobSpecs[level3].id, vcoX[3], 2, Scale::tenths, "LEVEL" },
    { knobSpecs[ampAttack].id, 1520, 2, Scale::tenths, "ATTACK" }, { knobSpecs[ampDecay].id, 1636, 2, Scale::tenths, "DECAY" },
    { knobSpecs[ampSustain].id, 1752, 2, Scale::tenths, "SUSTAIN" }, { knobSpecs[ampRelease].id, 1864, 2, Scale::tenths, "RELEASE" },

    { knobSpecs[tune4].id, vcoX[0], 3, Scale::tune, "TUNE" }, { choiceSpecs[wave4].id, vcoX[1], 3, Scale::waves, "WAVEFORM" }, { choiceSpecs[octave4].id, vcoX[2], 3, Scale::octaves, "OCTAVE" }, { knobSpecs[level4].id, vcoX[3], 3, Scale::tenths, "LEVEL" },
    { knobSpecs[noiseLevel].id, 1520, 3, Scale::tenths, "LEVEL" },
};

constexpr float wheelSwitchX[2] = { 126, 242 }; // left of their knobs, to leave room for SLAVES

// A slide switch and what is printed beside its positions, the highest first; the first choice is the lowest position.
struct SwitchPlace { Choice choice; float x, y; const char *names[3]; const char* hint; float capitals = small; };
constexpr SwitchPlace switchPlaces[] =
{
    { outputRange, 241, 214, { "HIGH", "LOW", "OFF" }, "how loud the output is" },
    { pwmSource, 586, 214, { "VCF EG", "MG 1", "MG 2" }, "what moves the pulse's width on oscillators set to PWM" },
    { freqModSource, 666, 337, { "VCF EG", "MG 1", "" }, "what FREQ MOD bends the slave oscillators with, while EFFECTS is on", tight },
    { modMode, 741, 337, { "SYNC", "S & X", "X-MOD" }, "with EFFECTS on: slaves start over with their master, are bent by its wave, or both", tight },
    { modPairs, 814, 337, { "SINGLE", "DOUBLE", "" }, "with EFFECTS on: VCO 1 leads the other three, or 1 leads 2 and 3 leads 4", tight },
    { transpose, 917, 337, { "UP", "NORMAL", "DOWN" }, "moves the keyboard an octave" },
    { bendTo, wheelSwitchX[0], 461, { "", "PITCH", "VCF" }, "what the bend wheel moves: VCO 1 (its slaves with EFFECTS on), every oscillator, or the filter", tight },
    { mg1To, wheelSwitchX[1], 461, { "", "PITCH", "VCF" }, "what the MG 1 wheel shakes: VCO 1 (its slaves with EFFECTS on), every oscillator, or the filter", tight },
    { arpRange, 331, 461, { "FULL", "2 OCT", "1 OCT" }, "how far up the arpeggio goes: three octaves, two or one", tight },
    { arpOrder, 401, 461, { "UP", "DOWN", "UP/DN" }, "which way the arpeggio goes", tight },
    { arpMode, 473, 461, { "LATCH", "ON", "OFF" }, "plays the held keys one by one; LATCH goes on when they are let go", tight },
    { trigger, 1605, 461, { "SINGLE", "MULTIPLE", "" }, "whether every new key starts the envelopes, or only the first" },
    { autoDamp, 1735, 461, { "ON", "OFF", "" }, "in POLY, a released note stops at once, or goes on until all are released" },
};
constexpr float syncX = 700, stepsX = 1190, stepsPitch = 14.0f;

struct KeyPlace { Choice choice; int value; float x; const char* hint; };
constexpr KeyPlace keyPlaces[] =
{
    { effects, 1, 595, "EFFECTS: slaves some oscillators to others, as the switches over it say" },
    { hold, 1, 711, "HOLD: keeps every note played, until it is pressed again" },
    { keyAssign, assignChord, 769, "CHORD MEMORY: hold a chord and press this; every key then plays it" },
    { keyAssign, assignUnison, 827, "UNISON: all four oscillators play the last key" },
    { keyAssign, assignShare, 885, "UNISON/SHARE: the oscillators are shared out among the keys held, four, two or one each" },
    { keyAssign, assignPoly, 943, "POLY: each key takes the next oscillator" },
};

float angleOf (Scale scale, int mark)
{
    const bool four = scale == Scale::waves || scale == Scale::mgWaves || scale == Scale::octaves;
    return (four ? 315.0f + 30.0f * (float) mark : 210.0f + 30.0f * (float) mark) * degree;
}
int marksOn (Scale scale) { return scale == Scale::waves || scale == Scale::mgWaves || scale == Scale::octaves ? 4 : 11; }

void printShape (juce::Graphics& g, juce::Point<float> c, int shape) // 0 triangle, 1 falling, 2 rising, 3 square
{
    const std::vector<juce::Point<float>> shapes[] = { { { -6, 5 }, { 0, -5 }, { 6, 5 } }, { { -4, 5 }, { -4, -5 }, { 5, 5 } }, { { -5, 5 }, { 4, -5 }, { 4, 5 } },
                                                       { { -6, 5 }, { -3, 5 }, { -3, -5 }, { 3, -5 }, { 3, 5 }, { 6, 5 } } };
    juce::Path path;
    const auto& points = shapes[shape];
    path.startNewSubPath (c + points.front());
    for (const auto& q : points)
        path.lineTo (c + q);
    g.setColour (ink);
    g.strokePath (path, juce::PathStrokeType (1.5f));
}

void printScale (const PanelPrinter& p, const KnobPlace& k)
{
    const auto c = picture.at (k.x, rows[k.row]);
    static constexpr const char *octaveNames[] = { "16'", "8'", "4'", "2'" };
    p.g.setFont (p.fontOf (Face::narrowBold, numbers));
    for (int i = 0; i < marksOn (k.scale); ++i)
    {
        const float a = angleOf (k.scale, i);
        const juce::Point<float> way { std::sin (a), -std::cos (a) };
        p.g.setColour (ink);
        p.g.drawLine ({ c + way * tickFrom, c + way * tickTo }, 1.3f);
        const auto at = c + way * (marksOn (k.scale) == 4 ? 41.0f : numbersAt);
        const auto put = [&] (const juce::String& s) { p.g.drawText (s, juce::Rectangle<float> (30.0f, 12.0f).withCentre (at), juce::Justification::centred, false); };
        switch (k.scale)
        {
            case Scale::tenths:  put (juce::String (i)); break;
            case Scale::bipolar: put ((i > 5 ? "+" : "") + juce::String (i - 5)); break;
            case Scale::octaves: put (octaveNames[i]); break;
            case Scale::mgWaves: printShape (p.g, at, i); break;
            case Scale::waves:   i < 2 ? printShape (p.g, at, i) : put (i == 2 ? "PWM" : "PW"); break;
            case Scale::tune:
                if (i == 0 || i == 10)
                {
                    p.g.setFont (juce::Font (juce::FontOptions ("Segoe UI Symbol", 14.0f, juce::Font::plain)));
                    put (juce::String::charToString (i == 0 ? (juce::juce_wchar) 0x266d : (juce::juce_wchar) 0x266f));
                }
                break;
        }
    }
    p.say (k.name, k.x, rows[k.row] + nameUnder, legend, Face::narrowBold);
}

void printPanel (juce::Graphics& g, const juce::String& title)
{
    const PanelPrinter p (g, picture, ink);
    const auto say = [&p] (const char* text, float x, float y, float capitals = small, int align = 0) { p.say (text, x, y, capitals, Face::narrowBold, ink, align); };

    // The name leans forward, in thin round strokes; the maker's place is the mark's.
    {
        const juce::Graphics::ScopedSaveState keep (g);
        const auto c = picture.at (560, 103);
        g.addTransform (juce::AffineTransform::translation (-c.x, -c.y).sheared (-0.22f, 0.0f).translated (c.x, c.y));
        g.setColour (ink);
        g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 74.0f, juce::Font::plain)));
        g.drawText (title, juce::Rectangle<float> (460.0f, 90.0f).withCentre (c), juce::Justification::centred, false);
    }
    p.mark (190, 103);

    for (const auto& k : knobPlaces)
        printScale (p, k);

    struct Heading { const char* text; float x; int row; };
    for (const auto& h : { Heading { "PORTAMENTO", 942, 0 }, { "MASTER TUNE", 1057, 0 }, { "VCO 1", 1231, 0 }, { "VCF", 1693, 0 }, { "OUTPUT", 190, 1 }, { "MG 2", 479, 1 }, { "PWM", 653, 1 },
                           { "PW", 826, 1 }, { "DETUNE", 942, 1 }, { "VCO 2", 1231, 1 }, { "VCF EG", 1693, 1 }, { "MG 1", 364, 2 }, { "TRANSPOSE", 942, 2 }, { "VCO 3", 1231, 2 }, { "VCA EG", 1693, 2 },
                           { "WHEEL", 190, 3 }, { "ARPEGGIATOR", 422, 3 }, { "EFFECTS", 595, 3 }, { "KEY ASSIGN MODE", 827, 3 }, { "VCO 4", 1231, 3 }, { "NOISE", 1520, 3 }, { "TRIGGER", 1636, 3 },
                           { "AUTO DAMP", 1752, 3 }, { "POWER", 1867, 3 } })
        say (h.text, h.x, rows[h.row] + headingUnder, h.x == 942 || h.x == 1057 ? 6.7f : h.x == 1752 ? 8.0f : heading); // these plates are narrow

    // Which sign of EG INTENSITY opens the filter and which closes it.
    for (const float side : { -1.0f, 1.0f })
    {
        const auto c = picture.at (1752 + side * 50, 129);
        juce::Path curve;
        curve.startNewSubPath (c + juce::Point<float> (-9.0f, side * 3.0f));
        curve.quadraticTo (c + juce::Point<float> (-5.0f, side * -6.0f), c + juce::Point<float> (0.0f, side * -1.0f));
        curve.quadraticTo (c + juce::Point<float> (4.0f, side * 3.0f), c + juce::Point<float> (9.0f, side * 3.0f));
        g.setColour (ink);
        g.strokePath (curve, juce::PathStrokeType (1.3f));
    }

    for (const auto& s : switchPlaces)
    {
        const int count = choiceSpecs[s.choice].count;
        const float pitch = (count == 3 ? pitchOfThree : pitchOfTwo) / picture.scaleY;
        PanelPrinter::slot (g, picture.at (s.x, s.y), (float) (count - 1) * pitchOfThree + 25.0f, 17.0f, false);
        for (int i = 0; i < count; ++i)
            say (s.names[i], s.x + 17, s.y + ((float) i - 0.5f * (float) (count - 1)) * pitch, s.capitals, 1);
    }
    for (const float x : wheelSwitchX)
    {
        say ("VCO 1/", x + 17, 461 - 19.5f / picture.scaleY, tight, 1);
        say ("SLAVES", x + 17, 461 - 10.5f / picture.scaleY, tight, 1);
    }
    say ("BEND", 135, rows[3] + nameUnder, legend);
    say ("MG 1", 248, rows[3] + nameUnder, legend);
    say ("ON/OFF", 595, rows[3] + nameUnder, legend);
    say ("HOLD", 711, rows[3] + nameUnder, legend);

    // What belongs together: brackets under the switches and the keys.
    const auto bracket = [&] (const char* text, float l, float r, float y)
    {
        const float half = p.lineOf (text, legend, Face::narrowBold).getBoundingBox (0, -1, true).getWidth() * 0.5f / picture.scaleX + 5.0f, middle = (l + r) * 0.5f;
        say (text, middle, y, legend);
        p.line ({ { l, y - 5 }, { l, y }, { middle - half, y } }, ink, 1.4f);
        p.line ({ { r, y - 5 }, { r, y }, { middle + half, y } }, ink, 1.4f);
    };
    bracket ("MODE", 741, 814, rows[2] + nameUnder);
    bracket ("MONO", 769, 827, rows[3] + nameUnder);
    bracket ("POLY", 885, 943, rows[3] + nameUnder);
    p.line ({ { 632, rows[2] + nameUnder }, { 666, rows[2] + nameUnder }, { 666, rows[2] + nameUnder - 5 } }, ink, 1.4f);
    for (const auto& [name, x] : { std::pair { "CHORD", 769.0f }, { "UNISON", 827.0f }, { "UNISON/", 885.0f }, { "POLY", 943.0f } })
        say (name, x, 419.5f, 5.6f);
    say ("MEMORY", 769, 427, 5.6f);
    say ("SHARE", 885, 427, 5.6f);

    // The power switch: a black rocker, always on.
    const auto rocker = picture.box (1853, 442, 1882, 497);
    g.setColour (juce::Colour (0xff050506));
    g.fillRoundedRectangle (rocker.expanded (2.0f), 3.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0d0d0e), rocker.getX(), rocker.getY(), juce::Colour (0xff3a3a3d), rocker.getX(), rocker.getBottom(), false));
    g.fillRoundedRectangle (rocker, 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.fillRect (rocker.withTrimmedTop (rocker.getHeight() * 0.36f).withHeight (1.0f));

    for (const auto& s : socketPlaces)
        say (s.name, s.x - 26, extraRow, small, -1);

    // Ours: the song's steps.
    say ("SONG SYNC", syncX - 60, extraRow, legend, -1);
    say ("OFF", syncX - 32, extraRow, small, -1);
    say ("ON", syncX + 32, extraRow, small, 1);
    say ("ARPEGGIO STEPS PER BEAT", stepsX - 78, extraRow, legend, -1);
    say ("1", stepsX - 50, extraRow, small, -1);
    say ("8", stepsX + 50, extraRow, small, 1);
    PanelPrinter::slot (g, picture.at (syncX, extraRow), pitchOfTwo + 25.0f, 17.0f, true);
    PanelPrinter::slot (g, picture.at (stepsX, extraRow), 3.0f * stepsPitch + 25.0f, 17.0f, true);
}
} // namespace

MonoPolyEditor::MonoPolyEditor (MonoPolyProcessor& p) : PanelEditor (p), synth (p)
{
    hideTitle();
    setFace ({ omega_monopoly_art::facemonopoly_jpg, omega_monopoly_art::facemonopoly_jpgSize });
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addSwitches();
    addKeys();
    addLamps();
    addSockets();
    finish();
}

void MonoPolyEditor::addKnobs()
{
    for (const auto& k : knobPlaces)
    {
        const auto at = picture.spot (k.x, rows[k.row]);
        auto& made = knob (k.id, "", at.x, at.y, knobSize);
        const bool ofVco = k.x >= vcoX[0] && k.x <= vcoX[3] && k.id != knobSpecs[masterTune].id;
        made.setCap (ofVco ? yellow : white, line);
        made.setTravel (angleOf (k.scale, 0), angleOf (k.scale, marksOn (k.scale) - 1));
    }
}

void MonoPolyEditor::addSwitches()
{
    for (const auto& s : switchPlaces)
        slide (choiceSpecs[s.choice].id, picture.spot (s.x, s.y), choiceSpecs[s.choice].count, false, choiceSpecs[s.choice].count == 3 ? pitchOfThree : pitchOfTwo, s.hint);
    slide (ids::hostSync, picture.spot (syncX, extraRow), 2, true, pitchOfTwo, "the arpeggiator steps with the song while it plays, instead of with MG 2");
    slide (ids::hostSteps, picture.spot (stepsX, extraRow), 4, true, stepsPitch, "how many arpeggio steps in one of the song's beats: 1, 2, 4 or 8");
}

void MonoPolyEditor::addKeys()
{
    for (const auto& k : keyPlaces)
    {
        const auto at = picture.spot (k.x, 465);
        auto& made = led ("", at.x, at.y, LedButton::Look::keyStep, red, 58, 42);
        made.setRestColour (k.choice == effects ? juce::Colour (0xfff5b13a) : k.choice == Choice::hold ? yellow : white);
        made.setHint (juce::String (k.hint), &status);
        const char* id = choiceSpecs[k.choice].id;
        if (k.choice == keyAssign)
            made.onDown = [this, id, value = k.value] (bool) { setChoice (id, value); };
        else
            made.onDown = [this, id] (bool) { setChoice (id, 1 - choiceOf (id)); };
        watch (id, [&made, value = k.value] (float v) { made.setLit (juce::roundToInt (v) == value); });
    }
}

void MonoPolyEditor::addSockets()
{
    static const PatchBay sockets = MonoPolyEngine::makePatchBay();
    const auto at = [] (int i) { const auto& s = socketPlaces[i]; return JackPlace { s.id, s.output, (double) picture.x (s.x), (double) picture.y (extraRow), true }; };
    patchBay (sockets, { at (0), at (1), at (2), at (3), at (4), at (5), at (6), at (7) }, false);
    setRoundJacks();
}

void MonoPolyEditor::addLamps()
{
    const auto light = [this] (float x, float y, std::uint32_t bit)
    {
        const auto at = picture.spot (x, y);
        lamp (at.x, at.y, red, [this, bit] { return (synth.lights() & bit) != 0; }, 11);
    };
    for (int v = 0; v < numVcos; ++v)
        light (1231, rows[v] + 40.0f, 1u << v);
    light (404, 178, MonoPolyProcessor::mg1Light);
    light (520, 178, MonoPolyProcessor::mg2Light);
    const auto power = picture.spot (1867, 424);
    lamp (power.x, power.y, red, [] { return true; }, 11);
}
} // namespace omega::monopoly
