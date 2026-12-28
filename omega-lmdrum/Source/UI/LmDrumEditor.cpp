#include "UI/LmDrumEditor.h"
#include "Plugin/LmDrumProcessor.h"
#include "UI/LmDrumPrint.h"

#include <omega_lmdrum_art.h>

namespace omega::lmdrum
{
using namespace omega::ui;

namespace
{
// Each pad's sound in PADS mode, as printed round it: 1, 2 and 3 are softer to louder. PERCUSSION, the last, changes the upper row.
struct PrintedSound { Voice voice; LmDrumProcessor::Strength strength; };
constexpr auto faint = LmDrumProcessor::faint, soft = LmDrumProcessor::soft, loud = LmDrumProcessor::loud;
constexpr int numPads = 16, percussionPad = 15;
constexpr PrintedSound drumPads[percussionPad] = { { closedHat, soft }, { closedHat, loud }, { openHat, loud }, { hiTom, loud }, { midTom, loud }, { loTom, loud }, { ride, soft }, { ride, loud },
                                                   { sidestick, loud }, { snare, faint }, { snare, soft }, { snare, loud }, { bass, soft }, { bass, loud }, { crash, loud } };
constexpr PrintedSound percussionPads[8] = { { cabasa, soft }, { cabasa, loud }, { tambourine, soft }, { tambourine, loud }, { hiConga, loud }, { loConga, loud }, { cowbell, loud }, { claps, loud } };

// A drum's tuning knob: its own where it has one, else the clock every other drum shares.
const char* tuneIdOf (int voice)
{
    switch (voice)
    {
        case snare: case sidestick: return "snareTune";
        case hiTom:   return "hiTomTune";
        case midTom:  return "midTomTune";
        case loTom:   return "loTomTune";
        case hiConga: return "hiCongaTune";
        case loConga: return "loCongaTune";
        default:      return "drumClock";
    }
}

// Every place in the picture's pixels.
auto padPlaces()
{
    std::vector<juce::Point<float>> all;
    for (int i = 0; i < numPads; ++i)
        all.push_back ({ print::padX (i), print::padY (i) });
    return all;
}
auto keyPlaces()
{
    std::vector<juce::Point<float>> all;
    for (int c = 0; c < numChannels; ++c)
        all.push_back ({ print::sliderX (c), print::voiceRow });
    return all;
}
constexpr float functionRow = 231, editRow = 347, keyRow = 451, pageRow = 530, transportRow = 636, soundRow = 253;
} // namespace

LmDrumEditor::LmDrumEditor (LmDrumProcessor& p)
    : DrumPanel (p, {
        .picture = print::picture,
        .grid = { .steps = numPads, .cell = 9, .row = 4.0f, .group = 0 },
        .channelKeysName = "VOICE SELECT keys",
        .functions = {{ { 118, functionRow }, { 217, functionRow }, { 316, functionRow }, { 415, functionRow }, { 516, functionRow }, { 615, functionRow }, { 715, functionRow }, { 814, functionRow } }},
        .modes = {{ { 118, editRow }, { 217, editRow }, { 316, editRow }, { 415, editRow }, { 516, editRow }, { 615, editRow }, { 715, editRow }, { 814, editRow } }},
        .tempo = { 955, 253 }, .tap = { 955, editRow },
        .length = { 118, keyRow }, .sound = { 203, keyRow }, .bank = { 287, keyRow }, .quantise = { 372, keyRow },
        .back = { 118, pageRow }, .mute = { 203, pageRow }, .solo = { 287, pageRow }, .forward = { 372, pageRow },
        .record = { print::padX (0), transportRow }, .stop = { print::padX (1), transportRow }, .play = { print::padX (2), transportRow },
        .screen = { 579, 497 }, .no = { 475, 660 }, .menu = { 578, 660 }, .yes = { 682, 660 },
        .up = { 870, 470 }, .down = { 870, 630 }, .left = { 780, 550 }, .right = { 960, 550 }, .wheel = { 870, 549 },
        .attack = { 1102, soundRow }, .sustain = { 1272, soundRow }, .send = { 1187, soundRow }, .signalLamp = { 1187, 200 },
        .cutoff = { 1367, soundRow }, .resonance = { 1622, soundRow }, .highPass = { 1452, soundRow }, .filterOn = { 1537, soundRow },
        .input = { 1751, soundRow }, .recordLamp = { 1817, 200 }, .volume = { 1882, soundRow },
        .pads = padPlaces(), .channelKeys = keyPlaces() })
{
    setInk (print::orange, print::panel, print::orange);
    setFace ({ omega_lmdrum_art::facelmdrum_jpg, omega_lmdrum_art::facelmdrum_jpgSize });
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), subtitle = juce::String (product.panelLine1)] (juce::Graphics& g) { print::paint (g, title, subtitle); });
    build();

    const auto light = spot ({ 1002, 727 });
    lamp (light.x, light.y, loudLight, [this] { return percussion && choiceOf ("mode") == playPads; }, 9).setOblong();
    static constexpr struct { const char* id; float px; } tunes[] = { { "snareTune", 1102 }, { "hiTomTune", 1233 }, { "midTomTune", 1362 }, { "loTomTune", 1492 },
                                                                      { "hiCongaTune", 1622 }, { "loCongaTune", 1752 }, { "hatDecay", 1882 } };
    for (const auto& t : tunes)
        round (t.id, { t.px, 385 });

    constexpr int panTravel = 50, levelTravel = 115;
    for (int c = 0; c <= numChannels; ++c) // the last pair is the metronome's, which is switched on in the MENU
    {
        const auto id = c < numChannels ? channelId (c) : juce::String ("click");
        const auto pan = spot ({ print::sliderX (c), print::panRow }), level = spot ({ print::sliderX (c), print::levelRow });
        slimFader (id + "Pan", pan.x, pan.y, panTravel).setUpsideDown(); // left at the top, as printed
        slimFader (id + "Level", level.x, level.y, levelTravel);
    }
    start();
}

std::optional<DrumPanel::PadSound> LmDrumEditor::padSound (int pad) const
{
    if (pad == percussionPad)
        return {};
    const auto& s = percussion && pad < 8 ? percussionPads[pad] : drumPads[pad];
    return PadSound { s.voice, s.strength };
}

juce::String LmDrumEditor::otherPadHint (int) const
{
    return juce::String ("PERCUSSION:  ") + (percussion ? "On" : "Off") + "  |  lit, the upper pads play what is printed over them; dark, what is printed under them";
}

void LmDrumEditor::useChannelKey (int c, bool)
{
    chooseVoice (c == hiHatOut ? (voice() == closedHat ? openHat : closedHat) : c < hiHatOut ? c : c + 1);
}

juce::String LmDrumEditor::channelKeyHint (int c) const
{
    return juce::String (channelNames[c].name).toUpperCase() + (c == hiHatOut ? ": click to work on the closed one, again for the open one" : ": click to work on it");
}

std::optional<juce::Colour> LmDrumEditor::channelKeyLight (int c) const
{
    return channelOf (voice()) == c ? std::optional (whiteLight) : std::nullopt;
}

std::vector<DrumPanel::Setting> LmDrumEditor::soundSettings()
{
    const auto id = channelId (channelOf (voice()));
    const juce::String tune (tuneIdOf (voice()));
    std::vector<Setting> all { dial ("LEV", id + "Level"), dial ("PAN", id + "Pan"),
                               dial ("TUNE", tune, tune == "drumClock" ? "the bass, hi-hat, cymbals and percussion share one clock, so it changes all of them" : "") };
    if (voice() == closedHat)
        all.push_back (dial ("DEC", "hatDecay"));
    all.push_back (switchOf ("SEND", "Send"));
    all.push_back (switchOf ("MUTE", "Mute"));
    all.push_back (switchOf ("SOLO", "Solo"));
    return all;
}

void LmDrumEditor::addMenuSettings (std::vector<Setting>& all)
{
    all.push_back (dial ("CLOCK", "drumClock", "the speed of every drum that has no TUNE knob: a trimmer inside the original"));
}
} // namespace omega::lmdrum
