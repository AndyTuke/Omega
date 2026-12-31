#include "UI/BassLineEditor.h"
#include "UI/BassLinePrint.h"
#include "UI/PrintedWord.h"

namespace omega::bassline
{
using namespace omega::ui;
namespace
{
constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
const juce::Colour red { 0xffff3040 }, orange { 0xffff5a1e }, amber { 0xffffc21a }, whiteKey { 0xffc9cacd }, darkKey { 0xff2b2c2f }, blackKey { 0xff303133 };
} // namespace

BassLineEditor::BassLineEditor (BassLineProcessor& p, const art::Face& face) : BassLinePanel (p, print::picture, p.model() == plain ? red : orange), model (p.model())
{
    setInk (print::ink, print::paper, print::ink);
    setFace (face, true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([m = model, title = juce::String (product.panelTitle), line = juce::String (product.panelLine1), side = juce::String (product.panelLine2)] (juce::Graphics& g)
                 { print::paint (g, m, title, line, side); });

    turning ("tune", 93, print::knobRow, false);
    turning ("cutoff", 212, print::knobRow, false);
    turning ("resonance", 332, print::knobRow, false);
    turning ("envelope", 451, print::knobRow, false);
    turning ("decay", 571, print::knobRow, false);
    turning ("accent", 690, print::knobRow, false);
    addSelectors();
    model == plain ? addPlain() : addModded();
    addSockets();
    addKeys();
    finish();
}

PanelKnob& BassLineEditor::turning (const char* id, float px, float py, bool big)
{
    const auto c = print::picture.spot (px, py);
    auto& k = knob (id, {}, c.x, c.y, big ? 89 : 58);
    k.setBody (model == plain ? OmegaLookAndFeel::Body::silver : OmegaLookAndFeel::Body::facetRed);
    k.setTravel (210.0f * degree, 510.0f * degree); // from the first printed mark to the last
    return k;
}

void BassLineEditor::addSelectors()
{
    const auto at = print::placesOf (model);
    turning ("tempo", at.tempo, print::bigRow, true);
    turning ("volume", at.volume, print::bigRow, true);

    const auto bar = model == plain ? OmegaLookAndFeel::Body::silverBar : OmegaLookAndFeel::Body::barRed;
    auto& group = turning ("group", at.group, print::bigRow, true);
    group.setBody (bar);
    group.setTravel (270.0f * degree, 450.0f * degree);
    for (int i = 0; i < 7; ++i)
    {
        const auto& p = print::groupPlaces[i];
        word (at.group + p.dx - 10, p.y - 10, at.group + p.dx + 10, p.y + 10, [i] { return "TRACK " + juce::String (i + 1) + ", PATTERN GROUP " + juce::StringArray { "I", "II", "III", "IV" }[i / 2]; },
              [this, i] { setChoice ("group", i); });
    }

    auto& m = turning ("mode", at.mode, print::bigRow, true);
    m.setBody (bar);
    m.setTravel (412.0f * degree, 487.0f * degree);
    static constexpr struct { float l, r, y; const char* hint; } modes[] = {
        { 737, 789, 309, "TRACK WRITE: choose a pattern, then WRITE / NEXT puts it in and goes on. With none chosen WRITE steps through the bars and changes nothing. CLEAR, then WRITE, makes this bar the last" },
        { 756, 800, 344, "TRACK PLAY: plays the track the knob is at. While it stands still, FUNCTION and a number choose the bar to start from" },
        { 754, 794, 384, "PATTERN PLAY: the white keys choose the pattern, A and B its half of the group" },
        { 737, 785, 418, "PATTERN WRITE: PITCH MODE writes the notes, then TIME MODE their timing" } };
    for (int i = 0; i < 4; ++i)
        word (modes[i].l, modes[i].y - 10, modes[i].r, modes[i].y + 10, [i] { return juce::String (modes[i].hint); }, [this, i] { setChoice ("mode", i); });
}

void BassLineEditor::addPlain()
{
    turning ("distortion", 1168, print::knobRow, false);
    turning ("tone", 1287, print::knobRow, false);
    turning ("level", 1406, print::knobRow, false);
    slide ("waveform", print::picture.spot (257, print::bigRow), 2, true, 26.0f, "WAVEFORM: saw or square");
    slide ("distortionOn", print::picture.spot (1243, print::bigRow), 2, true, 26.0f, "DISTORTION: the pedal after the synthesizer");
    const auto power = print::picture.spot (1020, 262);
    lamp (power.x, power.y, amber, [] { return true; }, 14);
}

void BassLineEditor::addModded()
{
    turning ("softAttack", 929, print::knobRow, false);
    turning ("decayNormal", 1048, print::knobRow, false);
    turning ("decayAccent", 1168, print::knobRow, false);
    turning ("tracking", 1287, print::knobRow, false);
    turning ("overdrive", 1406, print::knobRow, false);
    turning ("slideTime", 929, print::lowKnobRow, false);
    turning ("filterFm", 1168, print::lowKnobRow, false);

    slide ("waveform", print::picture.spot (320, print::bigRow), 3, false, 13.0f, "WAVE: saw, off (for the sub oscillator or CV alone) or square");
    const auto lever = [this] (const char* id, float px, float py, const char* hint)
    {
        const auto c = print::picture.spot (px, py);
        selector (id, c.x, c.y, { 2, 1, 0 }, { "", "", "" }, Side::right, hint);
    };
    lever ("subLevel", 52, 319, "LEVEL: how loud the sub oscillator is");
    lever ("sweepSpeed", 1017, print::bigRow, "SWEEP SPEED: how fast the filter's lift builds up and falls when accents follow each other");
    lever ("accentSweep", 1080, print::bigRow, "ACCENT SWEEP: 2 as the original has it, 1 with a stronger ring, 0 off");
    lever ("muffler", 1447, 319, "MUFFLER: takes the edge off the sound after the volume: 0 off, 1 soft, 2 softer");
    const auto button = [this] (const char* id, float px, const char* hint)
    {
        const auto c = print::picture.spot (px, 407);
        toggle (id, {}, c.x, c.y, 34, red).setLook (LedButton::Look::coloured, 27).setHint (hint, &status);
    };
    button ("subOn", 52, "SUB OSC: a square an octave below");
    button ("accentAll", 1447, "ACCENT: every step is accented");

    const auto shown = [this] (float px, std::function<bool()> isLit)
    {
        const auto c = print::picture.spot (px, print::gateLampRow);
        lamp (c.x, c.y, orange, std::move (isLit), 13);
    };
    shown (929, [this] { return processor.gateIsOn(); });
    shown (1048, [this] { return processor.envelope (false) > 0.25f; });
    shown (1168, [this] { return processor.envelope (true) > 0.25f; });
}

void BassLineEditor::addSockets()
{
    static const PatchBay bays[] = { BassLineEngine::makePatchBay (plain), BassLineEngine::makePatchBay (modded) };
    const auto across = [] (float px) { return (double) print::picture.x (px); };
    if (model == plain)
    {
        const double down = print::picture.y (print::plainSocketRow);
        const auto x = [&] (int i) { return across (print::plainSocket (i)); };
        patchBay (bays[0], { { "filterIn", false, x (0), down, true }, { "sync", false, x (1), down, true }, { "cv", true, x (2), down, true }, { "gate", true, x (3), down, true }, { "phones", true, x (4), down, true } }, false);
    }
    else
    {
        const double down = print::picture.y (print::moddedSocketRow);
        const auto x = [&] (int i) { return across (print::moddedSocket (i)); };
        patchBay (bays[1], { { "filterIn", false, x (0), down, true }, { "filterFm", false, x (1), down, true }, { "filterCv", false, x (2), down, true }, { "accentIn", false, x (3), down, true },
                             { "slideIn", false, x (4), down, true }, { "gateIn", false, x (5), down, true }, { "cvIn", false, x (6), down, true }, { "sync", false, x (7), down, true },
                             { "accentOut", true, x (8), down, true }, { "gate", true, x (9), down, true }, { "cv", true, x (10), down, true }, { "filterOut", true, x (11), down, true }, { "phones", true, x (12), down, true } }, false);
    }
    setRoundJacks();
}

// ---- The keys

void BassLineEditor::addKeys()
{
    using Look = LedButton::Look;
    const auto own = model == plain ? whiteKey : darkKey;

    key (keyClear, 93, 552, Look::keyBroad, 30, own, "CLEAR: in PATTERN WRITE empties the pattern, or while it plays starts the metronome for tapping a timing in. In TRACK WRITE goes back to the first bar");
    const auto s = print::picture.spot (93, print::whiteRow);
    auto& start = press (ids::start, {}, s.x, s.y, Look::keyBlock, colour::accent, 52);
    start.setLook (Look::keyBlock, 52).setBare().setRestColour (own);
    start.setHint ("START / STOP: in a DAW the pattern plays while the DAW does, and this stops it or brings it back in time", &status);
    light (lightStart, 93, print::whiteLamp);
    word (120, 577, 166, 598, [] { return juce::String ("RAND: a new random pattern over the one chosen, in PATTERN WRITE"); }, [this] { processor.press (keyRandom); });

    key (keyPitch, 259, 552, Look::keyBroad, 30, own, "PITCH MODE: in PATTERN WRITE, write the notes one after another. In PATTERN PLAY, press it and then a key to move the pattern to that key");
    light (lightPitch, 259, 502);
    key (keyFunction, 212, print::whiteRow, Look::keyTall, 52, own, "FUNCTION: back to NORMAL MODE. From there it blinks: in PATTERN WRITE, DEL, COPY, PASTE, STEP or the triplet key; with a track, the lamps show the bar's number and the keys choose one, then DEL or INS");
    light (lightNormal, 306, print::whiteLamp);

    static constexpr const char* edits[] = { "DEL: after FUNCTION, empties the pattern, or takes a bar out of a track", "INS: after FUNCTION in TRACK WRITE, puts a bar in", "CH: the MIDI channel, which a plugin has no need of",
                                             "COPY: after FUNCTION, copies the pattern", "PASTE: after FUNCTION, pastes it here" };
    int white = 0, black = 0;
    for (int i = 0; i <= keyHighC; ++i)
    {
        const float px = print::keyboard[i];
        if (print::isBlack (i))
        {
            key (i, px, print::blackRow, Look::keyTall, 52, blackKey, juce::String (edits[black++]) + ". In PITCH MODE, this note");
            light (i, px, print::blackLamp);
        }
        else
        {
            const int number = ++white;
            auto& k = key (i, px, print::whiteRow, Look::keyTall, 52, own, {});
            k.setHint ([this, number] { return "PATTERN " + juce::String (number) + ": right-click for a chain from the chosen one to this. In PITCH MODE, this note. Now " + describePattern(); }, &status);
            light (i, px, print::whiteLamp);
        }
    }

    key (keyTime, 1287, 520, Look::keyBroad, 30, own, "TIME MODE: write the timing one step after another: a note, a longer note, or a rest");
    light (lightTime, 1165, 502);
    key (keyDown, print::timeKeys[0], print::whiteRow, Look::keyTall, 52, own, "In TIME MODE a new note. In PITCH MODE an octave down. After FUNCTION, STEP: press once for every step the pattern should have");
    key (keyUp, print::timeKeys[1], print::whiteRow, Look::keyTall, 52, own, "In TIME MODE the last note goes on. In PITCH MODE an octave up. After FUNCTION, triplets");
    key (keyAccent, print::timeKeys[2], print::whiteRow, Look::keyTall, 52, own, "In TIME MODE a rest. In PITCH MODE an accent on the note just written. Otherwise PATTERN SECTION A");
    key (keySlide, print::timeKeys[3], print::whiteRow, Look::keyTall, 52, own, "In PITCH MODE a slide from the note just written into the next. Otherwise PATTERN SECTION B");
    for (int i = 0; i < 4; ++i)
        light (lightDown + i, print::timeKeys[i], print::whiteLamp);

    key (keyBack, 1406, 552, Look::keyBroad, 30, own, "BACK: one step back, in PITCH MODE or TIME MODE. In TRACK WRITE puts the sign on this bar, or takes it off: D.S. goes back there");
    key (keyWrite, 1406, print::whiteRow, Look::keyBlock, 52, own, "WRITE / NEXT: the next step as it is, or in TRACK WRITE the pattern into the track. TAP: with the metronome going, plays the timing in. D.S.: while a track plays, back to the bar with the sign");
    word (1334, 577, 1380, 598, [] { return juce::String ("SYNC: click, then a white key. 1 to 4: INT is the TEMPO knob, MIDI and USB follow the DAW, TRIG waits for SYNC IN. 5 to 8: SYNC IN's pulses"); },
          [this] { askForSync(); });
}
} // namespace omega::bassline
