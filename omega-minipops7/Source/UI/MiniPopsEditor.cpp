#include "UI/MiniPopsEditor.h"
#include "Plugin/MiniPopsProcessor.h"
#include "UI/MiniPopsPrint.h"

#include <omega_minipops7_art.h>

namespace omega::minipops7
{
using namespace omega::ui;

MiniPopsEditor::MiniPopsEditor (MiniPopsProcessor& p) : StepBoxPanel (p, keysLayout (juce::Colour (0xfffffcf8), juce::Colour (0xff505052), print::paintBarWord))
{
    setInk (print::ink, print::paper, print::orange);
    setFace ({ omega_minipops7_art::faceminipops7_jpg, omega_minipops7_art::faceminipops7_jpgSize }, true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), lip = juce::String (product.panelLine1)] (juce::Graphics& g) { print::paint (g, title, lip); });
    addKnobs ({ "quijadaPitch", "quijadaLevel", "guiroPitch", "guiroLevel", "tambourineLevel", "balance", "distortion", "tone", "distortionLevel" });
    addSwitches();
    addInstruments();
    buildKeys();
    static const auto bay = MiniPopsEngine::makePatchBay();
    addSockets (bay, "sync", { "quijada", "guiro", "tambourine", "mix" });
    start();
}

juce::String MiniPopsEditor::groupHint() const
{
    return "PATTERN GROUP: patterns I-1 to I-16 or II-1 to II-16. The original's 20 rhythms are I-13 to II-16. Now " + describePattern();
}

void MiniPopsEditor::addSwitches()
{
    const auto variant = spot ({ 429, StepBoxPrinter::bigRow }), pedal = spot ({ 2078, StepBoxPrinter::bigRow });
    selector ("variant", variant.x, variant.y, { 1, 0 }, { "", "" }, Side::left, "DRUM VARIANT: which of its two snares the snare plays, short (1) or long (2)").setLever (variant);
    selector ("distortionOn", pedal.x, pedal.y, { 1, 0 }, { "", "" }, Side::left, "DISTORTION: the pedal after the mix, on (up) or off (down)").setLever (pedal);
}

void MiniPopsEditor::addInstruments()
{
    // The names, under the numbers' own places so that both can be clicked.
    struct Area { float l, t, r, b; };
    static constexpr Area areas[numInstruments] = {
        { 575, 604, 640, 632 }, { 575, 571, 642, 599 }, { 588, 541, 653, 568 }, { 612, 516, 674, 540 }, { 612, 492, 702, 515 }, { 566, 516, 602, 540 },
        { 556, 474, 590, 500 }, { 902, 476, 938, 502 }, { 807, 493, 900, 516 }, { 834, 517, 900, 540 }, { 855, 541, 928, 568 }, { 866, 572, 946, 599 }, { 868, 604, 944, 632 } };
    for (int i = 0; i < numInstruments; ++i)
        word (Box::leftTopRightBottom (areas[i].l, areas[i].t, areas[i].r, areas[i].b),
              [i] { return juce::String (instruments[(size_t) i].name).toUpperCase() + ": click to put its steps on the keys"; },
              [this, i] { setChoice ("instrument", i); });
    addInstrumentKnob (270, 450);
    addModeKnob();
}
} // namespace omega::minipops7
