#include "UI/Sds3Editor.h"
#include "Audio/Sds3Engine.h"
#include "Plugin/Sds3Processor.h"

#include <omega_sds3_art.h>

namespace omega::sds3
{
using namespace omega::ui;

namespace
{
// Everything printed that is not lettering, the fader slots, the screws and the MIDI socket are in the
// face's picture (sds3_face in tools/panel-art/render.py): a control moved here moves there too.
constexpr int knobSize = 40;
constexpr int drumWidth = 296;
constexpr int masterX = size::cheek + numDrums * drumWidth;

// The rows, top to bottom.
constexpr int jackRow = 84, headingRow = 127, firstRow = 192, secondRow = 306, thirdRow = 420, switchRow = 468, faderRow = 570;

// Across a channel, from its left edge.
constexpr int bendSwitchX = 27, blueX = 80, lfoSwitchX = 152, redX = 209, runSwitchX = 266;

// Across the master section.
constexpr int overallX = 82, effectsX = 226, runOnX = 166;

constexpr int drumLeft (int drum) { return size::cheek + drum * drumWidth; }
} // namespace

Sds3Editor::Sds3Editor (Sds3Processor& p) : PanelEditor (p), processor (p)
{
    setTitlePosition (masterX + 52, 480, masterX + 82, 446);
    setFace ({ omega_sds3_art::facesds3_jpg, omega_sds3_art::facesds3_jpgSize });
    for (int d = 0; d < numDrums; ++d)
        addDrum (d);
    addMaster();
    addJacks();
    finish();
}

void Sds3Editor::toggleSwitch (const juce::String& id, int x, int y, const juce::String& above, const juce::String& below, const juce::String& hint)
{
    printLegend (above, x, y - 30, 10.5f);
    printLabel (below, x, y + 32, 10.5f);
    selector (id, x, y, { 0, 1 }, { "", "" }, Side::left, hint);
}

void Sds3Editor::printFaderNames (int x, int y, int length, const juce::String& name)
{
    printLegend ("min", x - length / 2, y + 24, 11.0f);
    printLegend ("max", x + length / 2, y + 24, 11.0f);
    printLabel (name, x, y + 24, 12.5f);
}

void Sds3Editor::addDrum (int drum)
{
    const int x = drumLeft (drum), blue = x + blueX, red = x + redX;
    const auto id = [drum] (const char* name) { return Sds3Processor::drumId (drum, name); };
    const auto control = [&] (const char* name, int cx, int cy, const juce::String& low, const juce::String& high)
    {
        knob (id (name), {}, cx, cy, knobSize).setBody (OmegaLookAndFeel::Body::skirted);
        printLegend (low, cx - 25, cy + 32, 10.5f);
        printLegend (high, cx + 25, cy + 32, 10.5f);
    };

    printLabel ("CHANNEL " + juce::String (drum + 1), x + 74, headingRow, 15.0f);
    auto& hit = press (id ("hit"), "HIT", x + 142, headingRow - 1, LedButton::Look::black, colour::accent, 18, 26);
    hit.setHint ("HIT: play this channel. From MIDI, C, C#, D and D# in any octave play channels 1 to 4", &status);
    lamp (x + bendSwitchX, 414, colour::bitOn, [this, drum] { return processor.isDrumSounding (drum); }, 10);

    control ("sensitivity", x + 216, jackRow, "min", "max");
    printLabel ("MIC SENS.", x + 216, jackRow + 45, 10.5f);
    toggleSwitch (id ("mic"), x + 272, jackRow + 8, "off", "MIC", "MIC: hits arriving at the MIC jack play the channel (down) or are ignored (up)");

    control ("click", blue, firstRow, "min", "max");
    printLabel ("IMPACT CLICK", blue, firstRow + 46, 11.0f);
    control ("decay", blue, secondRow, "short", "long");
    printLabel ("DECAY TIME", blue, secondRow + 46, 11.0f);
    control ("bend", blue, thirdRow, "off", "max");
    printLabel ("BEND", blue, thirdRow + 47, 11.0f);
    printLabel ("LEVEL", blue, thirdRow + 60, 11.0f);
    toggleSwitch (id ("bendDirection"), x + bendSwitchX, switchRow, "up", "down", "BEND: the pitch rises into place (up) or falls into place (down)");

    printLabel ("PITCH", red, firstRow - 36, 11.0f);
    control ("pitch", red, firstRow, "low", "high");
    control ("balance", red, secondRow, "noise", "tone");
    control ("effect", red, thirdRow, "off", "max");
    printLabel ("EFFECT", red, thirdRow + 47, 11.0f);
    printLabel ("RANGE", red, thirdRow + 60, 11.0f);
    toggleSwitch (id ("lfo"), x + lfoSwitchX, switchRow, "off", "LFO", "LFO: the LFO moves this channel's pitch by EFFECT RANGE (down)");
    toggleSwitch (id ("run"), x + runSwitchX, switchRow, "off", "RUN", "RUN: hits start high, by EFFECT RANGE, and step down over RUN TIME (down)");

    constexpr int length = 196;
    fader (id ("level"), x + drumWidth / 2, faderRow, length);
    printFaderNames (x + drumWidth / 2, faderRow, length, "CHANNEL " + juce::String (drum + 1) + " LEVEL");
}

void Sds3Editor::addMaster()
{
    const int overall = masterX + overallX, effects = masterX + effectsX;
    printLabel ("OVERALL", masterX + 34, 186, 10.5f);
    printLabel ("PITCH", masterX + 34, 199, 10.5f);
    fader ("overallPitch", overall, 272, 176, true);
    printLegend ("high", overall, 164, 10.5f);
    printLegend ("low", overall, 382, 10.5f);
    printLabel ("0", overall + 30, 272, 11.0f);

    knob ("lfoRate", {}, effects, 88, knobSize).setBody (OmegaLookAndFeel::Body::skirted);
    printLegend ("slow", effects - 23, 120, 10.5f);
    printLegend ("fast", effects + 23, 120, 10.5f);
    printLabel ("LFO RATE", effects, 133, 11.0f);
    lamp (effects, 152, colour::bitOn, [this] { return processor.isLfoHigh(); }, 10);

    const auto heading = [&] (const juce::String& text, int y) { printLabel (text, effects, y - 36, 11.0f); };
    heading ("RANGE", 210);
    selector ("lfoRange", effects + 16, 210, { 1, 0 }, { "fast", "slow" }, Side::left, "LFO RANGE: fast, 20 Hz to 4.3 kHz, for metal and bells (up) or slow, 0.1 to 20 Hz (down)");
    heading ("SHAPE", 288);
    selector ("lfoShape", effects + 16, 288, { 0, 1 }, { "square", "sine" }, Side::left, "LFO SHAPE: square (up) or sine (down)");
    heading ("LFO", 364);
    selector ("lfoOn", effects + 16, 364, { 0, 1 }, { "off", "on" }, Side::left, "LFO: on (down) or off for every channel (up)");

    knob ("runTime", {}, effects, thirdRow + 6, knobSize).setBody (OmegaLookAndFeel::Body::skirted);
    printLegend ("short", effects - 24, thirdRow + 38, 10.5f);
    printLegend ("long", effects + 24, thirdRow + 38, 10.5f);
    printLabel ("RUN TIME", effects, thirdRow + 51, 11.0f);
    toggleSwitch ("runOn", masterX + runOnX, switchRow, "off", "RUN TIME", "RUN TIME: runs are on (down) or off for every channel (up). The knob sets how long a run lasts");

    constexpr int length = 186;
    fader ("output", masterX + 136, faderRow, length);
    printFaderNames (masterX + 136, faderRow, length, "OUTPUT LEVEL");
}

void Sds3Editor::addJacks()
{
    static const auto bay = Sds3Engine::makePatchBay();
    for (int d = 0; d < numDrums; ++d)
    {
        const auto n = std::to_string (d + 1);
        const std::string mic = "mic" + n, channel = "channel" + n;
        const double x = drumLeft (d);
        patchBay (bay, { { mic.c_str(), true, x + 32, jackRow, true }, { channel.c_str(), true, x + 92, jackRow, true },
                         { mic.c_str(), false, x + 152, jackRow, true } }, false);
    }
    patchBay (bay, { { "mix", true, masterX + 32, jackRow, true }, { "pitchPedal", false, masterX + 92, jackRow, true } }, false);
    printLabel ("MIDI IN", masterX + 150, 50, 10.0f); // its socket is in the face; the host is what is plugged in
}
} // namespace omega::sds3
