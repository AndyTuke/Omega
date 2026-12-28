#include "UI/Rd6Editor.h"
#include "Plugin/Rd6Processor.h"
#include "UI/Rd6Print.h"

#include <omega_rd6_art.h>

namespace omega::rd6
{
using namespace omega::ui;

Rd6Editor::Rd6Editor (Rd6Processor& p) : StepBoxPanel (p, keysLayout (print::keys, print::keys, print::paintBarWord))
{
    setInk (print::ink, print::paper, print::ink);
    setFace ({ omega_rd6_art::facerd6_jpg, omega_rd6_art::facerd6_jpgSize }, true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), line = juce::String (product.panelLine1), side = juce::String (product.panelLine2)] (juce::Graphics& g) { print::paint (g, title, line, side); });
    addKnobs ({ "accent", "bassLevel", "snareLevel", "tomLevel", "cymbalLevel", "hatLevel", "distortion", "tone", "distortionLevel" });
    addSwitches();
    addInstruments();
    buildKeys();
    static const auto bay = Rd6Engine::makePatchBay();
    addSockets (bay, "sync", { "syncOut", "lowTom", "highTom", "mix" });
    start();
}

juce::String Rd6Editor::groupHint() const
{
    return "PATTERN GROUP: patterns I-1 to I-16 or II-1 to II-16. Now " + describePattern();
}

void Rd6Editor::addSwitches()
{
    slide ("clap", spot ({ print::selectX, StepBoxPrinter::bigRow }), 2, true, 26.0f, "SELECT: whether place 6 of the INSTRUMENT knob is the cymbal or the clap. Both play whatever this is at");
    slide ("distortionOn", spot ({ print::pedalX, StepBoxPrinter::bigRow }), 2, true, 26.0f, "DISTORTION: the pedal after the mix");
}

void Rd6Editor::addInstruments()
{
    for (int i = 0; i < numPlaces; ++i)
    {
        const auto& at = print::places[(size_t) i];
        const float left = std::min (at.numberX, at.nameX) - (i == 4 || i > 5 ? 14.0f : 22.0f), right = std::max (at.numberX, at.nameX) + (i == cymbalOrClap ? 34.0f : 18.0f);
        word (Box::leftTopRightBottom (left, at.y - 15.0f, right, at.y + 15.0f),
              [i] { return i == cymbalOrClap ? juce::String ("CYMBAL or CLAP, by the SELECT switch: click to put its steps on the keys")
                                             : juce::String (voiceName (places[(size_t) i])).toUpperCase() + ": click to put its steps on the keys"; },
              [this, i] { setChoice ("instrument", i); });
    }
    addInstrumentKnob (255, 465);
    addModeKnob();
}
} // namespace omega::rd6
