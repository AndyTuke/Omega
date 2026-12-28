#include "UI/Rs9Editor.h"
#include "Plugin/Rs9Processor.h"

#include <UI/PanelArt.h>
#include <UI/PanelPrinter.h>

#include <omega_rs9_art.h>

namespace omega::rs9
{
using namespace omega::ui;

namespace
{
// Every place in the picture's pixels, 2000 wide. tools/panel-art/render.py (rs9_face) makes the plate and its dark blocks
// by the same measure.
constexpr PictureMap places { 0.0f, -45.0f, 1456.0f / 2000.0f, 640.0f / 1030.0f };
const juce::Colour ink (0xff454b52), block (0xff51585f), cream (0xffe6e7ea), orange (0xfff0751f), dark (0xff1b1c1e);
using Place = juce::Point<float>;

constexpr float trackX (int track) { return 115.0f + 105.8f * (float) track; }
constexpr float triggerRow = 112, accentRow = 194, trackKeys = 292, syncX = 1173;
constexpr float stepX (int key) { return 1356.0f + 154.0f * (float) (key % 4); }
constexpr float stepY (int key) { return 290.0f + 172.8f * (float) (key / 4); }

template <size_t count>
auto row (float x, float pitch, float y)
{
    std::array<Place, count> all;
    for (size_t i = 0; i < count; ++i)
        all[i] = { x + pitch * (float) i, y };
    return all;
}
template <size_t count>
auto column (float x, float y, float pitch)
{
    std::array<Place, count> all;
    for (size_t i = 0; i < count; ++i)
        all[i] = { x, y + pitch * (float) i };
    return all;
}
auto stepPlaces()
{
    std::array<Place, 16> all;
    for (int i = 0; i < 16; ++i)
        all[(size_t) i] = { stepX (i), stepY (i) };
    return all;
}
auto stepColours()
{
    std::array<juce::Colour, 16> all;
    all.fill (juce::Colour (0xffd9c8b6));
    return all;
}

struct Printer : PanelPrinter
{
    explicit Printer (juce::Graphics& graphics) : PanelPrinter (graphics, places, omega::rs9::ink) {}
    static constexpr float capitals = 14.0f;
    void label (const juce::String& text, float x, float y, float high = capitals) const { say (text, x, y, high, Face::medium); }
    void onBlock (const juce::String& text, float x, float y, float high = capitals) const { say (text, x, y, high, Face::medium, cream); }
    void number (const juce::String& text, float x, float y) const
    {
        solid (x - 15, y - 12, x + 15, y + 12, 0.0f, block);
        say (text, x, y, 14.0f, Face::medium, orange);
    }
    void tab (const juce::String& text, float x, float y, float half) const
    {
        solid (x - half, y - 12, x + half, y + 12, 3.0f, block);
        onBlock (text, x, y);
    }
    void arrows (float x, float y, float way) const
    {
        const auto c = map.at (x, y);
        juce::Path p;
        for (const float dx : { -5.0f, 4.5f })
            p.addTriangle (c.translated (way * (dx + 5.0f), 0.0f), c.translated (way * (dx - 4.0f), -5.0f), c.translated (way * (dx - 4.0f), 5.0f));
        g.setColour (cream);
        g.fillPath (p);
    }
};

void printSockets (const Printer& p)
{
    p.label ("TRIG", 58, triggerRow, 11.0f);
    p.label ("ACC", 60, accentRow, 11.0f);
    for (int t = 0; t < numTracks; ++t)
    {
        const auto name = juce::String (t + 1);
        p.number (name, trackX (t), 59);
        p.number (name, trackX (t), 246);
        if (t > 0)
            p.line ({ { trackX (t) - 53, 46 }, { trackX (t) - 53, 315 } }, ink, 1.6f);
    }
    p.frame (1121, 45, 1225, 617, 6.0f, ink, 1.6f);
    p.label ("IN", syncX, 63);
    p.label ("OUT", syncX, 242);
    p.label ("CV", 1279, 160);
    p.label ("RESET", 1385, 160);
    p.label ("MIDI IN", 1650, 209, 13.0f);
    p.label ("MIDI OUT", 1817, 209, 13.0f);
    for (const float x : { 1650.0f, 1817.0f })
        art::midiSocket (p.g, places.at (x, 134));

    // The way round: two arrows.
    const auto c = places.at (syncX, 293);
    for (const float way : { -1.0f, 1.0f })
    {
        juce::Path line, head;
        line.startNewSubPath (c.translated (way * -10.0f, way * 9.0f));
        line.lineTo (c.translated (way * 16.0f, way * 9.0f));
        line.lineTo (c.translated (way * 16.0f, way * -3.0f));
        head.addTriangle (c.translated (way * 16.0f, way * -11.0f), c.translated (way * 21.0f, way * -2.0f), c.translated (way * 11.0f, way * -2.0f));
        p.g.setColour (ink);
        p.g.strokePath (line, juce::PathStrokeType (1.8f, juce::PathStrokeType::mitered));
        p.g.fillPath (head);
    }

    // The USB socket: a slot in the plate with its tongue, and the sign under it.
    const auto usb = juce::Rectangle<float> (17.0f, 46.0f).withCentre (places.at (1510, 130));
    p.g.setGradientFill ({ juce::Colour (0xff6f7276), usb.getX(), usb.getY(), juce::Colour (0xfff2f3f4), usb.getRight(), usb.getBottom(), false });
    p.g.fillRoundedRectangle (usb.expanded (1.5f), 9.5f);
    p.g.setColour (juce::Colour (0xff0b0b0c));
    p.g.fillRoundedRectangle (usb, 8.0f);
    p.g.setColour (juce::Colour (0xff34363a));
    p.g.fillRoundedRectangle (usb.withSizeKeepingCentre (4.5f, 31.0f), 1.6f);
    p.label ("USB", 1510, 209, 13.0f);
}

void printBlocks (const Printer& p)
{
    p.onBlock ("LEVEL", 115, 358);
    p.onBlock ("ACCENT", 115, 545);
    p.line ({ { 115, 508 }, { 115, 528 } }, cream, 1.6f);
    p.tab ("EDIT", 937, 338, 27);
    p.tab ("TRACK", 711, 812, 37);

    // The wheel's pale ring, with its dots.
    const auto wheel = places.at (723, 443);
    p.dot (wheel, 44.0f, juce::Colour (0xffe0e1e3));
    for (int i = 0; i < 24; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / 24.0f;
        p.dot (wheel + juce::Point<float> (std::sin (a), -std::cos (a)) * 38.0f, 1.7f, juce::Colour (0xff3a3e44));
    }

    p.label ("MODE", 1067, 343);
    p.label ("SYNC", syncX, 343);
    int i = 0;
    for (const char* name : { "TEMPO", "SWING", "PROB", "FLAM" })
        p.label (name, 1067, 433.0f + 48.0f * (float) i++, 10.5f);
    i = 0;
    for (const char* name : { "INT", "MIDI", "USB", "TRIG" })
        p.label (name, syncX, 433.0f + 48.0f * (float) i++, 10.5f);

    i = 0;
    for (const char* name : { "16", "32", "48", "64" })
        p.onBlock (name, 115.0f + 110.6f * (float) i++, 652, 11.0f);
    p.onBlock ("AUTOSCROLL", 115, 710, 11.5f);
    p.arrows (226, 710, -1.0f);
    p.onBlock ("LENGTH", 336, 710, 13.0f);
    p.arrows (447, 710, 1.0f);
    for (int n = 0; n < 4; ++n)
        p.onBlock (juce::String (1 << n), 603.0f + 110.7f * (float) n, 710);
    p.onBlock ("STEP RPT", 1045, 710, 12.0f);
    p.onBlock ("NOTE RPT", 1156, 710, 12.0f);

    // From SETTINGS towards the step keys.
    juce::Path way;
    way.startNewSubPath (places.at (1131, 875));
    way.lineTo (places.at (1131, 889));
    way.lineTo (places.at (1180, 889));
    p.g.setColour (cream);
    p.g.strokePath (way, juce::PathStrokeType (1.8f));
    const auto tip = places.at (1194, 889);
    juce::Path head;
    head.addTriangle (tip, tip.translated (-9.0f, -4.5f), tip.translated (-9.0f, 4.5f));
    p.g.fillPath (head);
}

void printSteps (const Printer& p)
{
    static constexpr const char* names[] = { "MIDI", "USB", "CLOCK", "MAP", "PREFS", "CV", "POLY", "RAND", "PROB", "FLAM", "RPT", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
    for (int i = 0; i < 16; ++i)
    {
        const float x = stepX (i), y = stepY (i) + 82.0f;
        p.label (names[i], x, y, 13.5f);
        p.solid (x + 41, y - 10, x + 65, y + 10, 0.0f, block);
        p.say (juce::String (i + 1), x + 53, y, 11.0f, Face::medium, cream);
    }
}

void printPanel (juce::Graphics& g, const omega::ProductInfo& product)
{
    const Printer p (g);
    p.squared (product.panelTitle, 1291, 22, 1476, 59, ink);
    const auto words = juce::StringArray::fromTokens (juce::String (product.panelLine1).toUpperCase(), " ", {});
    p.squared (words[0], 1511, 42, 1659, 59, ink);
    p.squared (words[1], 1691, 42, 1891, 59, ink);
    p.mark (1000, 948);
    printSockets (p);
    printBlocks (p);
    printSteps (p);
}
} // namespace

Rs9Editor::Rs9Editor (Rs9Processor& p)
    : DesignerPanel (p, {
        .picture = places, .channelKeysName = "tracks' keys", .sendName = "",
        .edit = column<4> (937, 384, 67), .modes = row<3> (139, 141.5f, 850),
        .sync = { syncX, 384 }, .syncLamps = column<4> (syncX, 455, 48),
        .tap = { 293, 586 }, .display = { 416, 443 }, .data = { 723, 443 }, .dataMode = { 1067, 384 }, .dataLamps = column<4> (1067, 455, 48),
        .scroll = { 115, 751 }, .back = { 226, 751 }, .length = { 336, 751 }, .forward = { 447, 751 },
        .pageLamps = row<4> (115, 110.6f, 674), .countLamps = row<4> (603, 110.7f, 674), .counts = row<4> (603, 110.7f, 751),
        .stepRepeat = { 1045, 751 }, .noteRepeat = { 1156, 751 }, .trigger = { 1100, 667 },
        .mute = { 627, 850 }, .solo = { 795, 850 }, .settings = { 1131, 850 }, .fill = { 963, 850 },
        .record = { 454, 586 }, .stop = { 615, 586 }, .play = { 776, 586 },
        .steps = stepPlaces(), .stepColours = stepColours(), .stepLook = Look::keyLamped, .stepHeight = 80, .stepAccents = true,
        .cap = dark, .capLine = orange, .namesOverKeys = true, .displayScale = 1.72f, .dataSize = 56, .accent = Place { 115, 586 } })
{
    setInk (ink, cream, ink);
    setFace ({ omega_rs9_art::facers9_jpg, omega_rs9_art::facers9_jpgSize });
    hideTitle();
    paintExtras ([product = p.getProductInfo()] (juce::Graphics& g) { printPanel (g, product); });
    build();
    const auto level = spot ({ 115, 443 });
    knob (knobSpecs[rs9::level].id, {}, level.x, level.y, 62).setCap (dark, orange);
    for (int t = 0; t < numTracks; ++t)
        addChannelKey ({ trackX (t), trackKeys }, Look::framedMini, {});
    addSockets();
    start();
}

void Rs9Editor::addSockets()
{
    const auto bay = Rs9Engine::makePatchBay();
    const auto socket = [&] (const std::string& id, bool output, float x, float y)
    {
        const auto at = places.at (x, y);
        patchBay (bay, { { id.c_str(), output, at.x, at.y, true } }, false);
    };
    for (int t = 0; t < numTracks; ++t)
    {
        socket ("trig" + std::to_string (t + 1), true, trackX (t), triggerRow);
        socket ("acc" + std::to_string (t + 1), true, trackX (t), accentRow);
    }
    socket ("sync", false, syncX, triggerRow);
    socket ("syncOut", true, syncX, accentRow);
    socket ("cv", true, 1279, triggerRow);
    socket ("reset", false, 1385, triggerRow);
    setRoundJacks();
}

// ---- The keys after SETTINGS that only this machine has

namespace { enum OwnKey { midiKey, clockKey = 2, mapKey, prefsKey, cvKey }; }

int Rs9Editor::numberIn (const juce::String& id) const
{
    auto* p = parameter (id);
    return juce::roundToInt (p->convertFrom0to1 (p->getValue()));
}
juce::String Rs9Editor::textIn (const juce::String& id) const { return parameter (id)->getCurrentValueAsText(); }

void Rs9Editor::turn (const juce::String& id, int steps)
{
    auto* p = parameter (id);
    const auto& range = p->getNormalisableRange();
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (range.start, range.end, (float) (numberIn (id) + steps))));
    p->endChangeGesture();
}

bool Rs9Editor::useOwnFunction (int which)
{
    if (which == midiKey)
        startJob ({ [this] (int by) { turn ("midiChannel", by); }, [this] { return "C " + textIn ("midiChannel").paddedLeft (' ', 2); },
                    [this] { return "MIDI:  channel " + textIn ("midiChannel") + "  |  DATA sets the channel the tracks' notes go out on. SETTINGS when done"; } });
    else if (which == clockKey)
        startJob ({ [this] (int by) { turn ("syncRate", by); }, [this] { static constexpr const char* shown[] = { "1", "2", "24", "48" }; return juce::String (shown[numberIn ("syncRate")]); },
                    [this] { return "CLOCK:  " + textIn ("syncRate") + "  |  DATA sets how fast the pulses at SYNC IN come: one a step, or so many to the beat. SETTINGS when done"; } });
    else if (which == mapKey)
    {
        const auto id = [this] { return "note" + juce::String (voice() + 1); };
        startJob ({ [this, id] (int by) { turn (id(), by); }, [this, id] { return juce::String (numberIn (id())); },
                    [this, id]
                    {
                        const int note = numberIn (id());
                        return "MAP:  " + processor.voiceName (voice()) + " is note " + juce::String (note) + ", " + juce::MidiMessage::getMidiNoteName (note, true, true, 3) + "  |  DATA changes it; the tracks' keys choose another. SETTINGS when done";
                    } });
    }
    else if (which == prefsKey)
        startJob ({ [this] (int by) { turn ("triggerTime", by); }, [this] { return textIn ("triggerTime").upToFirstOccurrenceOf (" ", false, false); },
                    [this] { return "PREFS:  triggers last " + textIn ("triggerTime") + "  |  DATA changes it; the notes last as long. SETTINGS when done"; } });
    else if (which == cvKey)
    {
        auto& patterns = processor.sequencer();
        const auto levelNow = [this, &patterns] { return patterns.levelOn (processor.selectedPattern(), cvStep); };
        const auto shown = [levelNow] { const float l = levelNow(); return l < 0.0f ? juce::String ("--") : juce::String (juce::roundToInt (l * 255.0f)); };
        startJob ({ [this, &patterns, levelNow] (int by)
                    {
                        const float l = levelNow();
                        patterns.setLevel (processor.selectedPattern(), cvStep, l < 0.0f ? (by > 0 ? 0.0f : 1.0f) : juce::jlimit (0.0f, 1.0f, l + (float) by / 127.0f));
                        processor.patternChanged();
                    },
                    shown, [this, shown] { return "CV:  step " + juce::String (cvStep + 1) + ", " + shown() + "  |  the voltage at CV OUT from this step on, 0 to 255. A step key chooses a step, and pressed again clears it. SETTINGS when done"; },
                    [this, &patterns] (int step)
                    {
                        if (step == cvStep)
                        {
                            patterns.setLevel (processor.selectedPattern(), step, -1.0f);
                            processor.patternChanged();
                        }
                        cvStep = step;
                    },
                    [this, &patterns] (int step) { return step == cvStep || patterns.levelOn (processor.selectedPattern(), step) >= 0.0f; },
                    [] (int step) { return "CV: set the voltage from step " + juce::String (step + 1) + " with DATA. Pressed again it is cleared"; } });
    }
    else
        return false;
    return true;
}

juce::String Rs9Editor::ownFunctionHint (int which) const
{
    switch (which)
    {
        case midiKey:  return "MIDI: the channel the tracks' notes go out on";
        case clockKey: return "CLOCK: how fast the pulses at SYNC IN come";
        case mapKey:   return "MAP: the note of each track, which it sends, and which plays it";
        case prefsKey: return "PREFS: how long a trigger lasts";
        case cvKey:    return "CV: the voltage recorded on each step. Turning LEVEL with RECORD on records it too";
        default:    return {};
    }
}
} // namespace omega::rs9
