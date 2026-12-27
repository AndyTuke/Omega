#include "UI/MiniPopsEditor.h"
#include "Plugin/MiniPopsProcessor.h"
#include "UI/MiniPopsPrint.h"

namespace omega::minipops7
{
using namespace omega::ui;

namespace
{
constexpr float bigRow = 618.0f, lampRow = 1012.0f, keyRow = 1096.0f;
constexpr int smallKnob = 58, bigKnob = 89; // the space for each; the knob fills 93 % of it
} // namespace

StepKeyPanel::Layout MiniPopsEditor::keysLayout()
{
    const juce::Colour white { 0xfffffcf8 }, dark { 0xff505052 };
    Layout l;
    l.picture = print::picture;
    l.clear = { 156, 933 };
    l.start = { 156, keyRow };
    l.startLamp = { 156, lampRow };
    l.group = { 2350, 933 };
    l.groupOne = { 2298, 849 };
    l.groupTwo = { 2402, 849 };
    l.tap = { 2350, keyRow };
    l.scale = { 350, 878 };
    l.function = { 350, keyRow };
    l.randWord = Box::leftTopRightBottom (202, 974, 278, 1010);
    l.syncWord = Box::leftTopRightBottom (2229, 974, 2305, 1010);
    l.lastStepWord = Box::leftTopRightBottom (292, 1177, 440, 1207);
    l.firstKey = print::firstKey;
    l.keyPitch = print::keyPitch;
    l.lampRow = lampRow;
    l.keyRow = keyRow;
    l.barBox = print::barBox;
    l.paintBarWord = print::paintBarWord;
    std::fill (std::begin (l.keys), std::end (l.keys), white);
    l.functionKey = white;
    l.clearKey = l.startKey = l.groupKey = l.tapKey = dark;
    return l;
}

MiniPopsEditor::MiniPopsEditor (MiniPopsProcessor& p) : StepKeyPanel (p, keysLayout()), processor (p)
{
    setInk (print::ink, print::paper, print::orange);
    setFace ("minipops7", true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), lip = juce::String (product.panelLine1)] (juce::Graphics& g) { print::paint (g, title, lip); });
    addSound();
    addInstrumentAndMode();
    buildKeys();
    addSockets();
    start();
}

bool MiniPopsEditor::isWriting() const { return choiceOf ("mode") != 0; }
juce::String MiniPopsEditor::groupHint() const
{
    return "PATTERN GROUP: patterns I-1 to I-16 or II-1 to II-16. The original's 20 rhythms are I-13 to II-16. Now " + describePattern();
}

void MiniPopsEditor::addSound()
{
    constexpr float pi = juce::MathConstants<float>::pi;
    const auto place = [this] (const char* id, float px, float py, int size)
    {
        const auto c = print::spot (px, py);
        auto& k = knob (id, {}, c.x, c.y, size);
        k.setBody (OmegaLookAndFeel::Body::facet);
        k.setTravel (pi * (2.0f - 5.0f / 6.0f), pi * (2.0f + 5.0f / 6.0f)); // from the first printed mark to the last
    };
    struct Small { const char* id; float px; };
    for (const auto& s : { Small { "quijadaPitch", 156 }, { "quijadaLevel", 355 }, { "guiroPitch", 555 }, { "guiroLevel", 754 }, { "tambourineLevel", 954 },
                           { "balance", 1153 }, { "distortion", 1951 }, { "tone", 2152 }, { "distortionLevel", 2350 } })
        place (s.id, s.px, 334, smallKnob);
    place ("tempo", 155, bigRow, bigKnob);
    place ("volume", 2350, bigRow, bigKnob);

    const auto variant = print::spot (429, bigRow), pedal = print::spot (2078, bigRow);
    selector ("variant", variant.x, variant.y, { 1, 0 }, { "", "" }, Side::left, "DRUM VARIANT: which of its two snares the snare plays, short (1) or long (2)").setLever (variant);
    selector ("distortionOn", pedal.x, pedal.y, { 1, 0 }, { "", "" }, Side::left, "DISTORTION: the pedal after the mix, on (up) or off (down)").setLever (pedal);
    const auto power = print::spot (1705, 450);
    lamp (power.x, power.y, powerLight, [] { return true; }, 14);
}

void MiniPopsEditor::addInstrumentAndMode()
{
    constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
    // The names, under the numbers' own places so that both can be clicked.
    struct Area { float l, t, r, b; };
    static constexpr Area areas[numInstruments] = {
        { 575, 604, 640, 632 }, { 575, 571, 642, 599 }, { 588, 541, 653, 568 }, { 612, 516, 674, 540 }, { 612, 492, 702, 515 }, { 566, 516, 602, 540 },
        { 556, 474, 590, 500 }, { 902, 476, 938, 502 }, { 807, 493, 900, 516 }, { 834, 517, 900, 540 }, { 855, 541, 928, 568 }, { 866, 572, 946, 599 }, { 868, 604, 944, 632 } };
    for (int i = 0; i < numInstruments; ++i)
        word (Box::leftTopRightBottom (areas[i].l, areas[i].t, areas[i].r, areas[i].b),
              [i] { return juce::String (instruments[(size_t) i].name).toUpperCase() + ": click to put its steps on the keys"; },
              [this, i] { setChoice ("instrument", i); });
    const auto chooser = print::spot (755, bigRow), mode = print::spot (1154, bigRow);
    auto& k = knob ("instrument", {}, chooser.x, chooser.y, bigKnob);
    k.setBody (OmegaLookAndFeel::Body::bar);
    k.setTravel (270.0f * degree, 450.0f * degree);

    // Songs come later, so MODE turns between its two pattern places.
    word (Box::leftTopRightBottom (1230, 508, 1445, 602), [] { return juce::String ("TRACK: a song made of patterns. Not here yet"); }, {});
    word (Box::leftTopRightBottom (1262, 638, 1450, 668), [] { return juce::String ("PATTERN PLAY: the 16 keys choose which pattern plays"); }, [this] { setChoice ("mode", 0); });
    word (Box::leftTopRightBottom (1230, 696, 1330, 728), [] { return juce::String ("PATTERN WRITE: the 16 keys put steps in for the instrument chosen"); }, [this] { setChoice ("mode", 1); });
    auto& m = knob ("mode", {}, mode.x, mode.y, bigKnob);
    m.setBody (OmegaLookAndFeel::Body::bar);
    m.setTravel (464.0f * degree, 490.0f * degree);
}

void MiniPopsEditor::addSockets()
{
    static const auto bay = MiniPopsEngine::makePatchBay();
    const auto across = [] (int i) { return (double) print::x (1311.0f + 120.8f * (float) i); };
    const double down = print::y (240);
    patchBay (bay, { { "sync", false, across (0), down, true }, { "quijada", true, across (1), down, true }, { "guiro", true, across (2), down, true },
                     { "tambourine", true, across (3), down, true }, { "mix", true, across (4), down, true } }, false);
    setRoundJacks();
}
} // namespace omega::minipops7
