#include "UI/Rd8Editor.h"
#include "Plugin/Rd8Processor.h"
#include "UI/Rd8Print.h"

#include <omega_rd8_art.h>

namespace omega::rd8
{
using namespace omega::ui;

namespace
{
// Every place in the picture's pixels.
template <size_t count>
constexpr auto row (float x, float pitch, float y)
{
    std::array<juce::Point<float>, count> all;
    for (size_t i = 0; i < count; ++i)
        all[i] = { x + pitch * (float) i, y };
    return all;
}
auto stepColours()
{
    const juce::Colour groups[] = { juce::Colour (0xff17181a), juce::Colour (0xffffe61a), juce::Colour (0xfff57f12), juce::Colour (0xffe2331a) };
    std::array<juce::Colour, 16> all;
    for (size_t i = 0; i < all.size(); ++i)
        all[i] = groups[i / 4];
    return all;
}
const juce::Colour levelCap { 0xfffafaf8 }, soundCap { 0xffff8e2c }, darkLine { 0xff17181a };
} // namespace

Rd8Editor::Rd8Editor (Rd8Processor& p)
    : DesignerPanel (p, {
        .picture = print::picture, .channelKeysName = "SELECT keys", .sendName = "SEND",
        .master = { 159, 167 }, .phones = { 405, 167 }, .cutoff = { 159, 280 }, .resonance = { 405, 280 }, .highPass = { 242, 280 }, .filterOn = { 324, 280 },
        .attack = { 159, 408 }, .sustain = { 405, 408 }, .signalLamp = { 242, 410 }, .send = { 324, 408 },
        .edit = row<4> (160, 82, 509), .modes = row<3> (176, 108, 599),
        .sync = { 160, 679 }, .syncLamps = row<4> (239, 56.7f, 671),
        .tap = { 176, 776 }, .display = { 336, 776 }, .data = { 491, 776 }, .dataMode = { 659, 799 }, .dataLamps = row<4> (574, 56.3f, 739),
        .scroll = { 855, 776 }, .back = { 946, 799 }, .length = { 1037, 799 }, .forward = { 1128, 799 },
        .pageLamps = row<4> (946, 60.7f, 739), .countLamps = row<4> (1228, 74.3f, 739), .counts = row<4> (1228, 74.3f, 799),
        .stepRepeat = { 1525, 799 }, .noteRepeat = { 1600, 799 }, .trigger = { 1690, 776 },
        .mute = { 1825, 752 }, .solo = { 1825, 807 }, .settings = { 1825, 879 }, .fill = { 1825, 933 },
        .record = { 176, 904 }, .stop = { 284, 904 }, .play = { 392, 904 },
        .steps = row<16> (print::stepX (0), 82, print::stepRow), .stepColours = stepColours(),
        .cap = juce::Colour (0xff101112), .capLine = colour::pointer })
{
    setInk (print::ink, print::dark, print::ink);
    setFace ({ omega_rd8_art::facerd8_jpg, omega_rd8_art::facerd8_jpgSize }, true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), line = juce::String (product.panelLine1), side = juce::String (product.panelLine2)] (juce::Graphics& g) { print::paint (g, title, line, side); });
    build();

    for (int v = 0; v < numVoices; ++v)
    {
        round (knobSpecs[firstLevel + v].id, { print::stripX (v), print::levelRow }).setCap (levelCap, darkLine);
        addChannelKey ({ print::stripX (v), print::selectRow }, Look::framedWide, "SELECT");
    }
    struct Sound { int strip; Knob knob; bool low = false; };
    for (const auto& s : { Sound { accent, bassTuning }, Sound { bassDrum, bassTone }, Sound { bassDrum, bassDecay, true }, Sound { snare, snareTone }, Sound { snare, snareSnappy, true },
                           Sound { lowTom, lowTuning }, Sound { midTom, midTuning }, Sound { hiTom, hiTuning }, Sound { handClap, clapOffset }, Sound { cymbal, cymbalTone },
                           Sound { cymbal, cymbalDecay, true }, Sound { openHat, openTone }, Sound { openHat, openDecay, true }, Sound { closedHat, closedTone } })
        round (knobSpecs[s.knob].id, { print::stripX (s.strip), s.low ? print::lowRow : print::middleRow }).setCap (soundCap, darkLine);
    for (int i = 0; i < numSwitches; ++i)
        slide (switchSpecs[i].id, spot ({ print::stripX (switchedVoice[i]), print::switchRow }), 2, false, 12.0f,
               juce::String (switchSpecs[i].on).toUpperCase() + " up, " + juce::String (switchSpecs[i].off).toUpperCase() + " down");
    start();
}
} // namespace omega::rd8
