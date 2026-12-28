#include "UI/Rd9Editor.h"
#include "Plugin/Rd9Processor.h"
#include "UI/Rd9Print.h"

#include <omega_rd9_art.h>

namespace omega::rd9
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
    std::array<juce::Colour, 16> all;
    all.fill (juce::Colour (0xfff0eee8));
    return all;
}
} // namespace

Rd9Editor::Rd9Editor (Rd9Processor& p)
    : DesignerPanel (p, {
        .picture = print::picture, .channelKeysName = "drums' keys", .sendName = "ON",
        .master = { 125, 155 }, .phones = { 382, 155 }, .cutoff = { 125, 275 }, .resonance = { 382, 275 }, .highPass = { 216, 282 }, .filterOn = { 301, 282 },
        .attack = { 125, 408 }, .sustain = { 382, 408 }, .signalLamp = { 216, 413 }, .send = { 301, 413 },
        .edit = row<4> (131, 84.7f, 518), .modes = row<3> (147, 111, 611),
        .sync = { 131, 694 }, .syncLamps = row<4> (213, 58.3f, 685),
        .tap = { 145, 794 }, .display = { 312, 794 }, .data = { 473, 794 }, .dataMode = { 646, 819 }, .dataLamps = row<4> (559, 58.3f, 755),
        .scroll = { 850, 794 }, .back = { 944, 819 }, .length = { 1038, 819 }, .forward = { 1132, 819 },
        .pageLamps = row<4> (944, 62.7f, 755), .countLamps = row<4> (1236, 77, 755), .counts = row<4> (1236, 77, 819),
        .stepRepeat = { 1544, 819 }, .noteRepeat = { 1621, 819 }, .trigger = { 1715, 794 },
        .mute = { 1853, 772 }, .solo = { 1853, 827 }, .settings = { 1853, 899 }, .fill = { 1853, 954 },
        .record = { 145, 927 }, .stop = { 256, 927 }, .play = { 369, 927 },
        .steps = row<16> (print::stepX (0), 85, print::stepRow), .stepColours = stepColours(), .stepLook = Look::keyLamped, .stepHeight = 52, .stepAccents = true,
        .cap = juce::Colour (0xff17181a), .capLine = juce::Colour (0xffe9e7e0), .drums = true })
{
    setInk (print::ink, print::cream, print::ink);
    setFace ({ omega_rd9_art::facerd9_jpg, omega_rd9_art::facerd9_jpgSize }, true);
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), line = juce::String (product.panelLine1).toUpperCase()] (juce::Graphics& g) { print::paint (g, title, line); });
    build();

    for (const auto& k : print::knobs)
        round (knobSpecs[k.knob].id, { k.x, k.y }).setDrum (print::orange, false);
    for (int v = 0; v < numVoices; ++v)
    {
        const auto& at = print::keys[(size_t) v];
        auto& k = addChannelKey ({ at.x, at.y }, v == accent ? Look::lettering : Look::framedWide, at.name);
        if (v == accent)
            k.setRestColour (print::orange);
    }
    start();
}
} // namespace omega::rd9
