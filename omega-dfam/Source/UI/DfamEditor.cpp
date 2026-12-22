#include "UI/DfamEditor.h"
#include "Audio/DfamEngine.h"
#include "Plugin/DfamProcessor.h"

namespace omega::dfam
{
using namespace omega::ui;

namespace
{
constexpr int bigKnob = 84, midKnob = 58, smallKnob = 40;
constexpr double stepX[] = { 527, 677, 826, 975, 1122, 1270, 1420, 1569 };
} // namespace

DfamEditor::DfamEditor (DfamProcessor& p)
    : PanelEditor (p, "OMEGA DFAM", "DRUMMER FROM ANOTHER MOTHER", "SEMI-MODULAR ANALOG PERCUSSION SYNTHESIZER"), processor (p)
{
    setPictureMapping (0.743, 0.0, 0.0);
    setTitlePosition (60, 584, 760);
    addControls();
    addSequencer();
    addPatchJacks();
    finish();
}

void DfamEditor::addControls()
{
    // Oscillators: the decay and amounts of the VCO envelope, then the two frequencies.
    knob ("vcoDecay", "VCO DECAY", X (122), Y (150), midKnob);
    knob ("vco1EgAmt", "VCO 1 EG AMOUNT", X (413), Y (150), midKnob);
    knob ("vco1Freq", "VCO 1 FREQUENCY", X (560), Y (150), bigKnob);
    knob ("fmAmt", "1>2 FM AMOUNT", X (122), Y (375), midKnob);
    knob ("vco2EgAmt", "VCO 2 EG AMOUNT", X (413), Y (375), midKnob);
    knob ("vco2Freq", "VCO 2 FREQUENCY", X (560), Y (375), bigKnob);

    // Mixer.
    knob ("vco1Level", "VCO 1", X (846), Y (130), smallKnob);
    knob ("noiseLevel", "NOISE / EXT", X (846), Y (265), smallKnob);
    knob ("vco2Level", "VCO 2", X (846), Y (400), smallKnob);

    // Filter and amplifier.
    knob ("cutoff", "CUTOFF", X (1135), Y (150), midKnob);
    knob ("resonance", "RESONANCE", X (1283), Y (150), midKnob);
    knob ("volume", "VOLUME", X (1572), Y (150), midKnob);
    knob ("vcfDecay", "VCF DECAY", X (995), Y (375), midKnob);
    knob ("vcfEgAmt", "VCF EG AMOUNT", X (1193), Y (375), midKnob);
    knob ("noiseVcfMod", "NOISE / VCF MOD", X (1350), Y (375), midKnob);
    knob ("vcaDecay", "VCA DECAY", X (1550), Y (375), midKnob);

    // Switches, each with its positions printed beside it.
    selector ("seqPitchMod", X (282), Y (155), 60, 80, { 0, 1, 2 }, "SEQ PITCH MOD: send the sequencer's pitch to VCO 1 and 2 (top), neither (middle) or VCO 2 only (bottom)");
    printLegend ("VCO 1&2", X (282) - 54, Y (155) - 24);
    printLegend ("OFF", X (282) - 54, Y (155));
    printLegend ("VCO 2", X (282) - 54, Y (155) + 24);

    selector ("vco1Wave", X (722), Y (150), 50, 60, { 1, 0 }, "VCO 1 WAVE: square (top) or triangle (bottom)");
    selector ("vco2Wave", X (722), Y (372), 50, 60, { 1, 0 }, "VCO 2 WAVE: square (top) or triangle (bottom)");
    selector ("vcfMode", X (965), Y (160), 50, 60, { 1, 0 }, "VCF MODE: high pass (top) or low pass (bottom)");
    selector ("vcaAttack", X (1432), Y (155), 50, 60, { 0, 1 }, "VCA EG ATTACK: fast, 1 ms (top) or slow, 100 ms (bottom)");
    for (const double x : { 722.0 })
    {
        printLegend ("SQR", X (x) - 40, Y (150) - 14);
        printLegend ("TRI", X (x) - 40, Y (150) + 14);
        printLegend ("SQR", X (x) - 40, Y (372) - 14);
        printLegend ("TRI", X (x) - 40, Y (372) + 14);
    }
    printLegend ("HP", X (965) - 36, Y (160) - 14);
    printLegend ("LP", X (965) - 36, Y (160) + 14);
    printLegend ("FAST", X (1432) - 36, Y (155) - 14);
    printLegend ("SLOW", X (1432) - 36, Y (155) + 14);

    // HARD SYNC is a switch on the original: on at the top.
    printLabel ("HARD SYNC", X (280) - 30, Y (372) - 46, 11.0f);
    selector ("hardSync", X (280), Y (372), 50, 60, { 1, 0 }, "HARD SYNC: oscillator 2 restarts with every cycle of oscillator 1 (top) or runs free (bottom)");
    printLegend ("ON", X (280) + 24, Y (372) - 14);
    printLegend ("OFF", X (280) + 24, Y (372) + 14);

    // The scales printed round the knobs.
    printBipolar (X (413), Y (150), midKnob);
    printBipolar (X (413), Y (375), midKnob);
    printBipolar (X (1193), Y (375), midKnob);
    printEnds (X (1135), Y (150), midKnob, "200Hz", "2kHz", true);
    printEnds (X (1135), Y (150), midKnob, "20Hz", "20kHz");
}

void DfamEditor::addSequencer()
{
    knob ("tempo", "TEMPO", X (310), Y (545), bigKnob);

    auto& triggerPad = press ("trigger", "TRIGGER", X (140), Y (560), LedButton::Look::pad, colour::padGrey, 44, 70);
    triggerPad.setHint ("TRIGGER: fire the three envelopes now (works while stopped)", &status);

    auto& runPad = led ("RUN / STOP", X (258), Y (690), LedButton::Look::pad, colour::padRed, 44, 80);
    runPad.setHint ("RUN / STOP: start or stop the sequencer", &status);
    runPad.onDown = [this] (bool) { setChoice ("run", choiceOf ("run") == 0 ? 1 : 0); };
    onTimer = [this, &runPad] { runPad.setLit (processor.isRunning()); };

    press ("advance", "ADVANCE", X (378), Y (690), LedButton::Look::black, colour::accent);

    std::vector<juce::Point<int>> lights;
    for (int i = 0; i < numSteps; ++i)
    {
        const auto x = stepX[i];
        knob (knobSpecs[pitch1 + i].id, {}, X (x), Y (545), smallKnob);
        knob (knobSpecs[velocity1 + i].id, {}, X (x), Y (690), smallKnob);
        printLabel (juce::String (i + 1), X (x), Y (483), 11.0f);
        lights.push_back ({ X (x), Y (615) });
    }
    lightRow (lights, colour::bitOn, [this] { return (std::uint32_t) 1u << processor.currentStep(); }, 12);
    printLabel ("PITCH", X (527) - 52, Y (545), 11.0f);
    printLabel ("VELOCITY", X (527) - 52, Y (690), 11.0f);

    // Setup switches, along the foot of the panel.
    toggle ("hostSync", "HOST SYNC", 1035, 604, 72).setHint ("HOST SYNC: step from the host's tempo and position instead of TEMPO", &status);
    cycle ("hostSteps", "STEPS / BEAT", 1130, 604, 72).setHint ("STEPS / BEAT: how many steps fit in a beat when synced to the host", &status);
}

void DfamEditor::addPatchJacks()
{
    const auto bay = DfamEngine::makePatchBay();
    constexpr double c1 = 1697, c2 = 1786, c3 = 1874;
    constexpr double r[] = { 128, 211, 295, 378, 461, 545, 628, 712 };
    patchBay (bay,
    {
        { "trigger", false, c1, r[0] }, { "vcaCv", false, c2, r[0] }, { "vca", true, c3, r[0] },
        { "velocity", false, c1, r[1] }, { "vcaDecay", false, c2, r[1] }, { "vcaEg", true, c3, r[1] },
        { "extAudio", false, c1, r[2] }, { "vcfDecay", false, c2, r[2] }, { "vcfEg", true, c3, r[2] },
        { "noiseLevel", false, c1, r[3] }, { "vcoDecay", false, c2, r[3] }, { "vcoEg", true, c3, r[3] },
        { "vcfMod", false, c1, r[4] }, { "vco1Cv", false, c2, r[4] }, { "vco1", true, c3, r[4] },
        { "fmAmt", false, c1, r[5] }, { "vco2Cv", false, c2, r[5] }, { "vco2", true, c3, r[5] },
        { "tempo", false, c1, r[6] }, { "runStop", false, c2, r[6] }, { "advClock", false, c3, r[6] },
        { "trigger", true, c1, r[7] }, { "velocity", true, c2, r[7] }, { "pitch", true, c3, r[7] },
    });
}
} // namespace omega::dfam
