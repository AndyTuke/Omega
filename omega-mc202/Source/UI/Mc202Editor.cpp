#include "UI/Mc202Editor.h"
#include "UI/Mc202Print.h"

#include <UI/DigitDisplay.h>
#include <UI/PrintedWord.h>

#include <omega_mc202_art.h>

namespace omega::mc202
{
using namespace omega::ui;
using print::picture;
namespace
{
const juce::Colour orange { 0xfff39a33 }, green { 0xff66c95f }, red { 0xffff2a34 }, blackPlastic { 0xff232326 }, whitePlastic { 0xffefeee8 }, shiftLit { 0xffffe38a };
constexpr int saveKey = 25, verifyKey = 27, loadKey = 29; // among the little keyboard's, from its lowest F
} // namespace

Mc202Editor::Mc202Editor (Mc202Processor& p) : PanelEditor (p), processor (p)
{
    setInk (print::ink, print::grey, print::ink);
    setFace ({ omega_mc202_art::facemc202_jpg, omega_mc202_art::facemc202_jpgSize }, true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), line = juce::String (product.panelLine1)] (juce::Graphics& g) { print::paint (g, title, line); });
    addSockets();
    addSynthesizer();
    addDisplay();
    addKeys();
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

void Mc202Editor::addSockets()
{
    static const PatchBay bay = Mc202Engine::makePatchBay();
    std::vector<JackPlace> places;
    static constexpr struct { const char* id; bool output; float x; } sockets[] = {
        { "syncIn", false, 198 }, { "syncOut1", true, 335 }, { "syncOut2", true, 471 }, { "kybdCv", false, 948 }, { "kybdGate", false, 1003 }, { "synthCv", true, 1070 }, { "synthGate", true, 1125 },
        { "extCv", true, 1193 }, { "extGate", true, 1247 }, { "phones", true, 1334 }, { "audio", true, 1425 } };
    for (const auto& s : sockets)
        places.push_back ({ s.id, s.output, (double) picture.x (s.x), (double) print::socketRow, true });
    patchBay (bay, places, false);
    setJacksInFace();

    // SYNC IN's name chooses what it follows while nothing is in the socket.
    addCustom (std::make_unique<PrintedWord> (status,
                   [this] { return "SYNC IN: a cable in it is the clock, 24 pulses to a beat. Without one it follows " + juce::String (choiceOf (hostSyncId) == 1 ? "the song; click for the TEMPO knob" : "the TEMPO knob; click for the song"); },
                   [this] { setChoice (hostSyncId, 1 - choiceOf (hostSyncId)); }),
               picture.box (180, 4, 216, 24).toNearestInt());
}

void Mc202Editor::addSynthesizer()
{
    static constexpr struct { Knob knob; float x; } sliders[] = {
        { lfoRate, 62 }, { lfoDelay, 126 }, { vcoMod, 219 }, { pulseWidth, 351 }, { pulseLevel, 514 }, { sawLevel, 578 }, { subLevel, 640 }, { cutoff, 804 }, { resonance, 867 }, { envDepth, 931 },
        { modDepth, 994 }, { keyFollow, 1057 }, { attack, 1230 }, { decay, 1293 }, { sustain, 1357 }, { release, 1420 } };
    for (const auto& s : sliders)
    {
        const auto at = picture.spot (s.x, print::sliderRow);
        const bool mixer = s.knob == pulseLevel || s.knob == sawLevel || s.knob == subLevel;
        blockFader (knobSpecs[s.knob].id, at.x, at.y, 90).setLight (mixer ? green : orange, true);
    }
    static constexpr struct { Choice choice; float x; const char* hint; } slides[] = {
        { range, 278, "RANGE: how low or high the oscillator plays" },
        { widthSource, 409, "PULSE WIDTH is moved by the LFO, set by hand, or moved by the envelope" },
        { subWave, 697, "SUB OSC: a square one octave down, a square two down, or a narrow pulse two down" },
        { ampSource, 1143, "VCA: the envelope, or simply on while the key is down" } };
    for (const auto& s : slides)
        slide (choiceSpecs[s.choice].id, picture.spot (s.x, print::sliderRow), choiceSpecs[s.choice].count, false, s.choice == ampSource ? 15.0f : 12.0f, s.hint);

    static constexpr struct { Knob knob; float x; int size; } turned[] = { { tune, 186, 42 }, { portamento, 333, 42 }, { tempo, 500, 70 }, { accent, 1174, 70 }, { volume, 1359, 70 } };
    for (const auto& k : turned)
    {
        const auto at = picture.spot (k.x, print::knobRow);
        auto& made = knob (knobSpecs[k.knob].id, {}, at.x, at.y, k.size);
        made.setCap (juce::Colour (0xff0d0d0e), orange);
        made.setTravel (210.0f * juce::MathConstants<float>::pi / 180.0f, 510.0f * juce::MathConstants<float>::pi / 180.0f);
    }
    const auto lfo = picture.spot (64, 96), start = picture.spot (63, 766);
    lamp (lfo.x, lfo.y, red, [this] { return processor.lfoLampIsLit(); }, 11);
    lamp (start.x, start.y, red, [this] { return processor.startLampIsLit(); }, 11);
}

void Mc202Editor::addDisplay()
{
    auto d = std::make_unique<DigitDisplay> (status, [this]
    {
        const auto shown = processor.display();
        static constexpr const char* modes[] = { "PLAY: the channel, and the measure", "PITCH: the channel, and the note just entered. Every key enters the next",
                                                 "STEP: the channel, the gate key, and the note's length, 48 to a beat", "GATE: the channel, and how long the note sounds, 48 to a beat" };
        return juce::String (modes[(int) shown.mode]);
    }, [] (int) {}, 5);
    digits = d.get();
    digits->setLiquid (print::glass, print::bar);
    digits->drawOver = [this] (juce::Graphics& g, juce::Rectangle<float> glass)
    {
        const auto shown = processor.display();
        const bool marks[2][4] = { { shown.mode == Mode::play, shown.mode == Mode::pitch, shown.mode == Mode::step, shown.mode == Mode::gate }, { shown.cycle, false, shown.slides, shown.accented } };
        g.setColour (print::bar);
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < 4; ++i)
                if (marks[side][i])
                    g.fillRect (juce::Rectangle<float> (10.0f, 4.0f).withCentre ({ side == 0 ? glass.getX() + 9.0f : glass.getRight() - 9.0f, glass.getCentreY() + picture.scaleY * 16.0f * ((float) i - 1.5f) }));
    };
    addCustom (std::move (d), picture.box (750, 590, 968, 660).toNearestInt());
}

LedButton& Mc202Editor::key (Key k, float px, float py, LedButton::Look look, int height, juce::Colour plastic, const juce::String& name, const juce::String& hint)
{
    const auto at = picture.spot (px, py);
    auto& b = led ({}, at.x, at.y, look, plastic.brighter (0.25f), height);
    b.setLook (look, height).setBare().setRestColour (plastic);
    b.setHint (hint, &status);
    b.onDown = [this, k] (bool secondary) { moved (k, true, secondary); };
    b.onUp = [this, k] { moved (k, false, false); };
    if (name.isNotEmpty())
        b.drawSign = [name, dark = plastic.getPerceivedBrightness() > 0.7f] (juce::Graphics& g, juce::Point<float> c)
        {
            g.setColour (dark ? juce::Colour (0xff3a3b3e) : print::ink);
            const auto lines = juce::StringArray::fromTokens (name, "/", "");
            const float capitals = lines.size() > 1 ? 6.6f : name.length() > 5 ? 6.2f : 7.0f;
            for (int i = 0; i < lines.size(); ++i)
                PanelPrinter::heavy (g, lines[i], c.translated (0.0f, lines.size() == 1 ? -1.0f : i == 0 ? -7.0f : 5.5f), capitals);
            if (lines.size() > 1)
                g.fillRect (juce::Rectangle<float> (44.0f, 1.1f).withCentre (c.translated (0.0f, -0.8f)));
        };
    return b;
}

void Mc202Editor::moved (Key k, bool down, bool secondary)
{
    // SAVE and LOAD are for the cassette of the original: here, the presets.
    if (down && (secondary || processor.display().shifted))
    {
        if (k == saveKey)
            savePreset();
        else if (k == keyUp)
            setChoice (hostSyncId, 1 - choiceOf (hostSyncId));
    }
    processor.keyMoved (k, down, secondary);
}

void Mc202Editor::addKeys()
{
    using Look = LedButton::Look;
    constexpr int small = 28, big = 34;
    static constexpr struct { Key key; float x; const char *name, *hint; } row[] = {
        { keyDown, 181, "DOWN", "DOWN: the little keyboard an octave lower. With SHIFT, TAP: then START, and after two bars tap the rhythm of the notes you entered on this key" },
        { keyNorm, 262, "NORM", "NORM: the little keyboard as it is. With SHIFT, REAL TIME: then START, and after two bars what you play is recorded; a number sets the beats in a bar" },
        { keyUp, 345, "UP", "UP: the little keyboard an octave higher. With SHIFT, TAPE SYNC: follow the song, or the TEMPO knob" },
        { keyChannel, 456, "CHANNEL", "CHANNEL: 1 or 2. The one shown plays this synthesizer and can be edited; the other plays EXT SYNTH, and goes to the DAW as MIDI notes" },
        { keyPlay, 565, "PLAY", "PLAY: ready to play. The little keyboard plays without entering anything" },
        { keyEdit, 646, "EDIT", "EDIT: PITCH, where each key enters a note; then STEP, how long until the next; then GATE, how long it sounds" },
        { keyTempo, 1073, "TEMPO", "TEMPO: shows the tempo. With SHIFT, CYCLE: round and round, or once" },
        { keyStepBack, 1182, "BACK", "STEP BACK: one note back. With SHIFT, DEL: the display then numbers a note, and every ENTER deletes it" },
        { keyStepFwd, 1265, "FWD", "STEP FORWARD: one note on. With SHIFT, INS: enter notes before this one, and ENTER to end" },
        { keyMeasBack, 1347, "BACK", "MEASURE BACK: one measure back. With SHIFT, DEL: then every ENTER deletes this measure" },
        { keyMeasFwd, 1429, "FWD", "MEASURE FORWARD: one measure on. With SHIFT, COPY: then every ENTER adds this measure, and the ones after it, to the end" } };
    for (const auto& k : row)
        key (k.key, k.x, print::keyRow, Look::keyBroad, small, print::blue, k.name, k.hint);

    shift = &key (keyShift, 62, print::keyRow, Look::keyBroad, big, whitePlastic, "SHIFT",
                  "SHIFT: stays down until the next key, which then does what is printed over it. Or right-click a key. With SHIFT, a number and ENTER go to that measure");
    shift->setLitColour (shiftLit);
    key (keyContStop, 62, 716, Look::keyBroad, big, print::blue, "CONT/STOP", "CONT / STOP: stops, and goes on from there. In a DAW it plays while the DAW does, at the song's place");
    key (keyStart, 62, print::whiteRow, Look::keyBroad, big, print::blue, "START", "START: from the beginning. In a DAW it plays while the DAW does, at the song's place");
    key (keyBar, 1340, 716, Look::keyBroad, big, print::blue, "BAR", "BAR: in PITCH, a bar line after the note shown. In STEP, ENTER with a dot: half as long again. With SHIFT, the metronome on or off");
    key (keyEnter, 1432, 716, Look::keyBroad, big, print::blue, "ENTER", "ENTER: takes what the display shows, and goes to the next note");
    key (keyTapPorta, 1342, print::whiteRow, Look::keyBroad, big, print::blue, "TAP", "PORTA: a slide into the note shown, or none. While it plays, into the one you hear");
    key (keyTapAccent, 1435, print::whiteRow, Look::keyBroad, big, print::blue, "TAP", "ACC: an accent on the note shown, or none. While it plays, on the one you hear");

    static constexpr const char* whiteHints[] = { "a semibreve, 192", "a minim, 96", "a crotchet, 48", "a quaver, 24", "a semiquaver, 12", "a demisemiquaver, 6", "a crotchet triplet, 32", "a quaver triplet, 16", "a semiquaver triplet, 8" };
    static constexpr const char* blackHints[] = { "In STEP and GATE: a rest", "In STEP and GATE: staccato, a quarter of the step", "In STEP and GATE: non legato, half the step", "In STEP and GATE: legato, three quarters of the step", "In STEP and GATE: tied to the next note",
                                                  "With SHIFT, POWER SAVE: the display goes dark until the next key", "With SHIFT, STEP CHECK: the length of each measure in turn, 192 for four beats", "With SHIFT, MEMORY CHECK: how many more notes there is room for",
                                                  "With SHIFT, ACCENT: on the loudness only (A), or on the filter too (FA)", "With SHIFT: black notes shown as sharps or as flats", "With SHIFT, SAVE: saves it all as a preset",
                                                  "With SHIFT, VERIFY: the original compared its cassette; a preset needs none", "With SHIFT, LOAD: presets are at the top of the window" };
    int white = 0, black = 0;
    for (int i = 0; i < numNoteKeys; ++i)
    {
        static constexpr bool isBlack[12] = { false, true, false, true, false, true, false, false, true, false, true, false }; // from F
        const bool dark = isBlack[i % 12];
        const float px = dark ? print::blackKeys[(size_t) black] : print::whiteKey (white);
        const auto hint = dark ? juce::String (blackHints[black]) : white < 9 ? "In STEP: " + juce::String (whiteHints[white]) : "In STEP and GATE: the number " + juce::String ((white - 8) % 10) + ". With SHIFT, of a measure to go to";
        (dark ? black : white)++;
        const int note = 53 + i;
        key ((Key) i, px, dark ? print::blackRow : print::whiteRow, Look::keyBlock, 28, dark ? blackPlastic : whitePlastic, {},
             juce::MidiMessage::getMidiNoteName (note, true, true, 3) + " (here middle C is C3). " + hint);
    }
    jassert (black == 13 && white == 19);
}

void Mc202Editor::refresh()
{
    const auto d = processor.display();
    juce::String text;
    for (size_t i = 0; i < d.text.size(); ++i)
        text += juce::String::charToString ((juce::juce_wchar) (d.text[i] == 0 ? ' ' : d.text[i]));
    const bool blank = text.trim().isEmpty();
    digits->show (blank ? text : text + ".");
    digits->repaint();
    shift->setLit (d.shifted);
}
} // namespace omega::mc202
