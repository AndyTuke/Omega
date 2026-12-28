#include "UI/BmxEditor.h"
#include "Plugin/BmxProcessor.h"
#include "UI/BmxPrint.h"

#include <omega_bmx_art.h>

namespace omega::bmx
{
using namespace omega::ui;

namespace
{
// Every place in the picture's pixels.
auto keyRow (float y)
{
    std::array<juce::Point<float>, 8> all;
    for (int i = 0; i < 8; ++i)
        all[(size_t) i] = { print::keyColumnX (i), y };
    return all;
}
auto cardRow (float y)
{
    std::vector<juce::Point<float>> all;
    for (int c = 0; c < numCards; ++c)
        all.push_back ({ print::columnX (c), y });
    return all;
}
auto padPlaces()
{
    std::vector<juce::Point<float>> all;
    for (const float y : print::padRows)
        for (const auto& place : cardRow (y))
            all.push_back (place);
    return all;
}
constexpr float editRow = 526, lengthRow = 875, bottomRow = 970, noRow = 841, filterRow = 211, waveRow = 322;

// Which pad plays a drum: a column to a card, its three drums from the top down.
constexpr int voiceOnPad (int pad) { return pad % numCards * padsPerCard + pad / numCards; }

// What each of the assignable things does, and the light its key has.
struct Control { const char* name; const char* note; };
constexpr Control controls[] = { { "TUNE", "in semitones; 0 is the original's pitch" }, { "DECAY", "at the top it plays to the end of its memory" },
                                 { "BITS", "12 is clean; fewer are rougher" }, { "DRIVE", "distortion" } };
const juce::Colour controlLights[] = { {}, juce::Colour (0xfffafcff), juce::Colour (0xff4db4f0), juce::Colour (0xffff6e1c) }; // TUNE is dark
static_assert (std::size (controls) == std::size (assignable) && std::size (controlLights) == std::size (assignable));
} // namespace

BmxEditor::BmxEditor (BmxProcessor& p)
    : DrumPanel (p, {
        .picture = print::picture,
        .grid = { .steps = numVoices, .cell = 6, .row = 2.5f, .group = padsPerCard },
        .channelKeysName = "eight small keys",
        .functions = keyRow (434), .modes = keyRow (editRow),
        .tempo = { 1111, 210 }, .tap = { 1111, 323 },
        .length = { print::keyColumnX (4), lengthRow }, .sound = { print::keyColumnX (5), lengthRow }, .bank = { print::keyColumnX (6), lengthRow }, .quantise = { print::keyColumnX (7), lengthRow },
        .back = { print::keyColumnX (4), bottomRow }, .mute = { print::keyColumnX (5), bottomRow }, .solo = { print::keyColumnX (6), bottomRow }, .forward = { print::keyColumnX (7), bottomRow },
        .record = { 1157, bottomRow }, .stop = { 1274, bottomRow }, .play = { 1390, bottomRow },
        .screen = { 1274, 675 }, .no = { 1144, noRow }, .menu = { 1274, noRow }, .yes = { 1404, noRow },
        .up = { 1708, 623 }, .down = { 1708, 782 }, .left = { 1618, 703 }, .right = { 1798, 703 }, .wheel = { 1710, 703 },
        .attack = { 1270, waveRow }, .sustain = { 1564, waveRow }, .send = { 1465, waveRow }, .signalLamp = { 1367, 324 },
        .cutoff = { 1270, filterRow }, .resonance = { 1564, filterRow }, .highPass = { 1367, filterRow }, .filterOn = { 1465, filterRow },
        .input = { 1725, waveRow }, .recordLamp = { 1797, 324 }, .volume = { 1873, filterRow },
        .pads = padPlaces(), .channelKeys = cardRow (print::assignKeyRow) })
{
    setInk (print::white, print::panel, print::white);
    setFace ({ omega_bmx_art::facebmx_jpg, omega_bmx_art::facebmx_jpgSize });
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), subtitle = juce::String (product.panelLine1)] (juce::Graphics& g) { print::paint (g, title, subtitle); });
    build();

    round ("clickLevel", { 1725, filterRow });
    deadKnob ({ 1873, waveRow }, 0.0f, "PHONES: the level of the original's headphone socket, which is not here");
    constexpr int faderTravel = 88;
    for (int c = 0; c < numCards; ++c)
    {
        const auto id = channelId (c);
        round (id + "Pan", { print::columnX (c), print::panRow });
        const auto at = spot ({ print::columnX (c), print::faderRow });
        chromeFader (id + "Level", at.x, at.y, faderTravel);
        for (int i = 0; i < numAssignable; ++i)
        {
            auto& k = round (id + assignable[i], { print::columnX (c), print::assignRow });
            k.setBody (OmegaLookAndFeel::Body::endless);
            assigned[(size_t) c][(size_t) i] = &k;
        }
        watch (id + "Assign", [this, c] (float v)
        {
            for (int i = 0; i < numAssignable; ++i)
                assigned[(size_t) c][(size_t) i]->setVisible (i == juce::roundToInt (v));
        });
    }
    start();
}

std::optional<DrumPanel::PadSound> BmxEditor::padSound (int pad) const { return PadSound { voiceOnPad (pad), BmxProcessor::loud }; }

void BmxEditor::useChannelKey (int c, bool secondary)
{
    const auto id = channelId (c) + "Assign";
    setChoice (id, (choiceOf (id) + (secondary ? numAssignable - 1 : 1)) % numAssignable);
}

juce::String BmxEditor::channelKeyHint (int c) const
{
    const auto& now = controls[choiceOf (channelId (c) + "Assign")];
    return juce::String (cardNames[c].name).toUpperCase() + ": the knob over it turns " + now.name + " (" + now.note + "). Click for the next: TUNE, DECAY, BITS, DRIVE";
}

std::optional<juce::Colour> BmxEditor::channelKeyLight (int c) const
{
    const int now = choiceOf (channelId (c) + "Assign");
    return now == 0 ? std::nullopt : std::optional (controlLights[now]);
}

std::vector<DrumPanel::Setting> BmxEditor::soundSettings()
{
    const auto id = channelId (cardOf (voice()));
    std::vector<Setting> all { dial ("LEV", id + "Level"), dial ("PAN", id + "Pan") };
    for (int i = 0; i < numAssignable; ++i)
        all.push_back (dial (controls[i].name, id + assignable[i], controls[i].note));
    all.push_back (switchOf ("SEND", "Send"));
    all.push_back (switchOf ("MUTE", "Mute"));
    all.push_back (switchOf ("SOLO", "Solo"));
    return all;
}
} // namespace omega::bmx
