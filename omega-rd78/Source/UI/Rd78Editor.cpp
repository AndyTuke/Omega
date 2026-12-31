#include "UI/Rd78Editor.h"
#include "Plugin/Rd78Processor.h"
#include "UI/Rd78Print.h"

#include <omega_rd78_art.h>

namespace omega::rd78
{
using namespace omega::ui;

namespace
{
constexpr int smallKnob = 58, chooserKnob = 54, bigKnob = 96; // the space for each; the knob fills 93 % of it
constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
} // namespace

StepKeyPanel::Layout Rd78Editor::keysLayout()
{
    const juce::Colour white { 0xffe9e9ee }, yellow { 0xffffd04a }, green { 0xff3cc846 }, blue { 0xff35c2f5 }, grey { 0xff9a9a9e }, red { 0xffee3a37 };
    Layout l;
    l.picture = print::picture;
    l.clear = { 124, 694 };
    l.start = { 124, print::keyRow };
    l.startLamp = { 192, 352 }; // beside TEMPO
    l.group = { 1875, 694 };
    l.groupOne = { 1821, 641 };
    l.groupTwo = { 1930, 641 };
    l.tap = { 1875, print::keyRow };
    l.scale = { 280, 677 };
    l.function = { print::functionX, print::keyRow };
    l.randWord = Box::leftTopRightBottom (165, 795, 220, 822);
    l.syncWord = Box::leftTopRightBottom (1780, 795, 1834, 822);
    l.lastStepWord = Box::leftTopRightBottom (246, 946, 357, 967);
    l.firstKey = print::firstKey;
    l.keyPitch = print::keyPitch;
    l.lampRow = print::lampRow;
    l.keyRow = print::keyRow;
    l.barBox = print::barBox;
    l.paintBarWord = print::paintBarWord;
    for (int i = 0; i < 16; ++i)
        l.keys[i] = i < 4 ? white : i < 8 ? yellow : i < 12 ? green : blue;
    l.functionKey = l.groupKey = grey;
    l.clearKey = red;
    l.startKey = l.tapKey = white;
    return l;
}

Rd78Editor::Rd78Editor (Rd78Processor& p) : StepKeyPanel (p, keysLayout()), processor (p), manual (p.getState(), "btnManual")
{
    setInk (print::ink, print::paper, print::red);
    setPointer (juce::Colour (0xffffc62e));
    setFace ({ omega_rd78_art::facerd78_jpg, omega_rd78_art::facerd78_jpgSize }, true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), line = juce::String (product.panelLine1), side = juce::String (product.panelLine2)] (juce::Graphics& g) { print::paint (g, title, line, side); });
    addSound();
    addChoosers();
    buildKeys();
    addSockets();
    start();
}

void Rd78Editor::addSound()
{
    const auto place = [this] (const char* id, float px, float py, int size)
    {
        const auto c = print::spot (px, py);
        auto& k = knob (id, {}, c.x, c.y, size);
        k.setBody (OmegaLookAndFeel::Body::ringed);
        k.setTravel (210.0f * degree, 510.0f * degree);
    };
    for (int i = bassLevel; i <= balance; ++i)
        place (knobSpecs[i].id, print::knobs[i], print::knobRow, smallKnob);
    place ("tempo", print::tempoX, print::middleRow, bigKnob);
    place ("volume", print::volumeX, print::middleRow, bigKnob);
    const auto power = print::spot (1636, 352);
    lamp (power.x, power.y, powerLight, [] { return true; }, 14);
}

void Rd78Editor::addChoosers()
{
    const auto chooser = [this] (const char* id, float px, float from, float to) -> PanelKnob&
    {
        const auto c = print::spot (px, print::middleRow);
        auto& k = knob (id, {}, c.x, c.y, chooserKnob);
        k.setBody (OmegaLookAndFeel::Body::ringed);
        k.setTravel (from * degree, to * degree);
        return k;
    };
    chooser ("variationEvery", print::measureX, 300, 420);
    chooser ("instrument", print::instrumentX, 195, 525);
    chooser ("mode", print::modeX, 390, 510).setStops ({ 0.0, 0.75, 1.0, 0.5, 0.25 }); // the parameter has the two TRACK places last
    chooser ("variation", print::variationX, 180, 510);
    for (int i = 0; i < numInstrumentSwitches; ++i)
    {
        const auto& p = places[(size_t) (firstSwitched + i)];
        slide ("instrument" + juce::String (firstSwitched + i + 1), print::spot (print::instrumentSwitchX, print::instrumentSwitchRows[i]), 2, true, 26.0f,
               "which of the two place " + juce::String (firstSwitched + i + 1) + " of the INSTRUMENT knob is: " + juce::String (voiceName (p.voice)).toLowerCase() + " or "
                   + juce::String (voiceName (p.other)).toLowerCase());
    }
    slide ("fadeIn", print::spot (1398, 469), 3, false, 13.0f, "at START the sound comes up over 8 steps (short) or 48 (long)");
    slide ("fadeOut", print::spot (1494, 469), 3, false, 13.0f, "at STOP it plays on and dies away over 8 steps (short) or 32 (long)");
    slide ("variationAuto", print::spot (124, 774), 2, true, 26.0f, "AUTO varies the last bar of every so many (VARIATION MEASURE); MANUAL, the bar after the red key is pressed");

    // What is printed round the knobs can be clicked.
    struct Area { float l, t, r, b; };
    static constexpr Area areas[numPlaces] = { { 544, 537, 592, 559 }, { 506, 516, 554, 537 }, { 486, 479, 534, 501 }, { 486, 436, 534, 458 }, { 506, 399, 554, 421 }, { 544, 378, 592, 399 },
                                               { 611, 378, 651, 399 }, { 649, 399, 700, 421 }, { 670, 436, 700, 458 }, { 670, 479, 700, 501 }, { 649, 516, 700, 538 }, { 611, 538, 662, 559 } };
    for (int i = 0; i < numPlaces; ++i)
        word (Box::leftTopRightBottom (areas[i].l, areas[i].t, areas[i].r, areas[i].b),
              [i] { const auto& p = places[(size_t) i];
                    return juce::String (voiceName (p.voice)).toUpperCase() + (p.other != p.voice ? " or " + juce::String (voiceName (p.other)).toUpperCase() + ", by its switch" : juce::String())
                           + ": click to put its steps on the keys"; },
              [this, i] { setChoice ("instrument", i); });
    word (Box::leftTopRightBottom (998, 390, 1080, 411), [] { return juce::String ("RHYTHM: the keys choose the machine's own 34 rhythms"); }, [this] { setChoice ("mode", playRhythm); });
    word (Box::leftTopRightBottom (1024, 413, 1100, 436), [] { return trackWriteHint(); }, [this] { setChoice ("mode", numModes + 1); });
    word (Box::leftTopRightBottom (1024, 457, 1100, 481), [] { return trackPlayHint(); }, [this] { setChoice ("mode", numModes); });
    word (Box::leftTopRightBottom (1024, 500, 1080, 521), [] { return juce::String ("PATTERN PLAY: the 16 keys choose which pattern of yours plays"); }, [this] { setChoice ("mode", playPattern); });
    word (Box::leftTopRightBottom (998, 526, 1062, 549), [] { return juce::String ("PATTERN WRITE: the 16 keys put steps in for the instrument chosen"); }, [this] { setChoice ("mode", writePattern); });
}

void Rd78Editor::addSockets()
{
    static const auto bay = Rd78Engine::makePatchBay();
    const auto across = [] (int i) { return (double) print::picture.x (1762.0f + 83.7f * (float) i); };
    const double down = print::picture.y (133);
    patchBay (bay, { { "sync", false, across (0), down, true }, { "syncOut", true, across (1), down, true }, { "mix", true, across (2), down, true } }, false);
    setRoundJacks();
}

// ---- What the keys do in RHYTHM

bool Rd78Editor::isWriting() const { return mode() == writePattern; }
bool Rd78Editor::canEdit() const { return mode() != playRhythm; }

void Rd78Editor::chooseRhythm (int key) { setChoice ("rhythm", 2 * key + choiceOf ("rhythm") % 2); }

juce::String Rd78Editor::rhythmTitle() const { return juce::String (rhythms[(size_t) choiceOf ("rhythm")].name).toUpperCase(); }

bool Rd78Editor::useKey (int key, bool secondary)
{
    if (secondary && ! isWriting())
    {
        const auto id = Rd78Processor::muteId (key);
        setChoice (id, 1 - choiceOf (id));
        return true;
    }
    if (mode() != playRhythm)
        return false;
    chooseRhythm (key + 1);
    return true;
}

juce::String Rd78Editor::otherKeyHint (int key) const
{
    if (isWriting())
    {
        const int voice = processor.chosen();
        const char* level = voice == tambourine ? "tambourineLevel" : voice == guiro ? "guiroLevel" : nullptr;
        return level != nullptr && processor.getState().getRawParameterValue (level)->load() <= 0.0f
                   ? juce::String (voiceName (voice)).toUpperCase() + ": click to put it on this step. Its knob is at 0: turn it up to hear it"
                   : juce::String();
    }
    const bool muted = choiceOf (Rd78Processor::muteId (key)) != 0;
    const auto voice = juce::String (voiceName (mutedBy[(size_t) key])).toLowerCase();
    const auto mute = ". Right-click " + juce::String (muted ? "brings back the " : "mutes the ") + voice + (muted ? ", now muted" : "");
    if (mode() == playRhythm)
        return "RHYTHM " + juce::String (rhythms[(size_t) (2 * (key + 1))].name).toUpperCase() + " and " + juce::String (rhythms[(size_t) (2 * (key + 1) + 1)].name).toUpperCase() + mute;
    return "PATTERN " + processor.patternTitle (processor.selectedPattern() / 16 * 16 + key) + mute;
}

// The rhythm chosen; what is muted blinks.
std::optional<std::uint32_t> Rd78Editor::otherLights() const
{
    if (isWriting())
        return {};
    std::uint32_t bits = 0;
    if (juce::Time::getMillisecondCounter() / 250 % 2 == 0)
        for (int i = 0; i < numMutes; ++i)
            bits |= (std::uint32_t) choiceOf (Rd78Processor::muteId (i)) << i;
    const int key = mode() == playRhythm ? choiceOf ("rhythm") / 2 - 1 : processor.selectedPattern() % 16;
    return key >= 0 ? bits | 1u << key : bits;
}

bool Rd78Editor::useFunction()
{
    if (mode() == playRhythm)
        chooseRhythm (0);
    return mode() == playRhythm;
}

juce::String Rd78Editor::otherFunctionHint() const
{
    return mode() == playRhythm ? juce::String ("RHYTHM WALTZ A and WALTZ B. To cancel (mute) an instrument, right-click the key it is printed under") : juce::String();
}

std::optional<bool> Rd78Editor::otherFunctionLight() const
{
    return mode() == playRhythm ? std::optional (choiceOf ("rhythm") < 2) : std::nullopt;
}

bool Rd78Editor::useClear()
{
    if (isWriting())
        return false;
    manual.fire();
    return true;
}

juce::String Rd78Editor::otherClearHint() const
{
    if (isWriting())
        return {};
    return choiceOf ("variation") == variationOff ? juce::String ("MANUAL: a variation in the next bar. The VARIATION knob is at OFF: turn it to choose one")
                                                  : "MANUAL: " + parameter ("variation")->getCurrentValueAsText() + " in the next bar";
}

void Rd78Editor::changeGroup()
{
    if (mode() == playRhythm)
        setChoice ("rhythm", choiceOf ("rhythm") ^ 1);
    else
        StepKeyPanel::changeGroup();
}

bool Rd78Editor::isSecondGroup() const { return mode() == playRhythm ? choiceOf ("rhythm") % 2 == 1 : StepKeyPanel::isSecondGroup(); }

juce::String Rd78Editor::groupHint() const
{
    return mode() == playRhythm ? "RHYTHM GROUP: the A or the B of each rhythm. Now " + rhythmTitle()
                                : "PATTERN GROUP: your patterns I-1 to I-16 or II-1 to II-16. Now " + describePattern();
}
} // namespace omega::rd78
