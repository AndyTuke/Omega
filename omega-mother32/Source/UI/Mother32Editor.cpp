#include "UI/Mother32Editor.h"
#include "Audio/Mother32Engine.h"
#include "Plugin/Mother32Processor.h"

namespace omega::mother32
{
using namespace omega::ui;

namespace
{
constexpr int bigKnob = 66, midKnob = 56;
const char* const noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

juce::String noteText (int midi)
{
    return juce::String (noteNames[midi % 12]) + juce::String (midi / 12 - 1);
}
} // namespace

Mother32Editor::Mother32Editor (Mother32Processor& p)
    : PanelEditor (p, "OMEGA MOTHER-32", "SEMI-MODULAR", "ANALOG SYNTHESIZER"), processor (p)
{
    setPictureMapping (0.743, 0.0, 0.0);
    setTitlePosition (40, 592, 455);
    addSynthKnobs();
    addSequencerButtons();
    addExtraStrip();
    addPatchJacks();
    finish();
}

void Mother32Editor::addSynthKnobs()
{
    // Row 1: the oscillator, the mixer, the filter and the output.
    knob ("frequency", "FREQUENCY", X (160), Y (130), bigKnob);
    selector ("vcoWave", X (350), Y (130), 50, 64, { 1, 0 }, "VCO WAVE: pulse (top) or sawtooth (bottom) from the oscillator into the mixer");
    printLegend ("PULSE", X (350) + 36, Y (130) - 14);
    printLegend ("SAW", X (350) + 36, Y (130) + 14);
    knob ("pulseWidth", "PULSE WIDTH", X (520), Y (130), midKnob);
    knob ("mix", "MIX", X (690), Y (130), midKnob);
    printEnds (X (690), Y (130), midKnob, "VCO", "NOISE / EXT");
    knob ("cutoff", "CUTOFF", X (945), Y (130), bigKnob);
    printEnds (X (945), Y (130), bigKnob, "200Hz", "2kHz", true);
    printEnds (X (945), Y (130), bigKnob, "20Hz", "20kHz");
    knob ("resonance", "RESONANCE", X (1145), Y (130), midKnob);
    selector ("vcaMode", X (1287), Y (130), 50, 64, { 1, 0 }, "VCA MODE: the sound is always on (top) or the envelope shapes the volume (bottom)");
    printLegend ("ON", X (1287) + 30, Y (130) - 14);
    printLegend ("EG", X (1287) + 30, Y (130) + 14);
    knob ("volume", "VOLUME", X (1430), Y (130), midKnob);

    // Row 2: glide and the two modulation routes.
    knob ("glide", "GLIDE", X (160), Y (305), bigKnob);
    selector ("vcoModSource", X (350), Y (305), 50, 64, { 1, 0 }, "VCO MOD SOURCE: the envelope (top) or the LFO (bottom) moves the oscillator");
    printLegend ("EG", X (350) + 30, Y (305) - 14);
    printLegend ("LFO", X (350) + 30, Y (305) + 14);
    knob ("vcoModAmount", "VCO MOD AMOUNT", X (520), Y (305), midKnob);
    selector ("vcoModDest", X (712), Y (305), 50, 64, { 1, 0 }, "VCO MOD DESTINATION: pulse width (top) or pitch (bottom)");
    printLegend ("PW", X (712) + 32, Y (305) - 14);
    printLegend ("FREQ", X (712) + 32, Y (305) + 14);
    selector ("vcfMode", X (890), Y (305), 50, 64, { 1, 0 }, "VCF MODE: high pass (top) or low pass (bottom)");
    printLegend ("HP", X (890) + 28, Y (305) - 14);
    printLegend ("LP", X (890) + 28, Y (305) + 14);
    selector ("vcfModSource", X (1070), Y (305), 50, 64, { 1, 0 }, "VCF MOD SOURCE: the envelope (top) or the LFO (bottom) moves the cutoff");
    printLegend ("EG", X (1070) + 30, Y (305) - 14);
    printLegend ("LFO", X (1070) + 30, Y (305) + 14);
    knob ("vcfModAmount", "VCF MOD AMOUNT", X (1252), Y (305), midKnob);
    selector ("vcfModPolarity", X (1430), Y (305), 50, 64, { 0, 1 }, "VCF MOD POLARITY: positive (top) or negative (bottom)");
    printLegend ("+", X (1430) + 24, Y (305) - 14);
    printLegend ("-", X (1430) + 24, Y (305) + 14);

    // Row 3: tempo, the LFO and the envelope.
    knob ("tempo", "TEMPO / GATE LENGTH", X (290), Y (485), midKnob);
    knob ("lfoRate", "LFO RATE", X (525), Y (485), midKnob);
    lamp (X (622), Y (485), colour::bitOn, [this] { return processor.lfoIsPositive(); }, 14);
    selector ("lfoWave", X (712), Y (485), 50, 64, { 1, 0 }, "LFO WAVE: square (top) or triangle (bottom)");
    printLegend ("SQ", X (712) + 28, Y (485) - 14);
    printLegend ("TRI", X (712) + 28, Y (485) + 14);
    knob ("attack", "ATTACK", X (895), Y (485), midKnob);
    selector ("sustain", X (1070), Y (485), 50, 64, { 1, 0 }, "SUSTAIN: the envelope holds while the key does (top) or falls straight away (bottom)");
    printLegend ("ON", X (1070) + 30, Y (485) - 14);
    printLegend ("OFF", X (1070) + 30, Y (485) + 14);
    knob ("decay", "DECAY", X (1250), Y (485), midKnob);
    knob ("vcMix", "VC MIX", X (1410), Y (485), midKnob);
}

void Mother32Editor::addSequencerButtons()
{
    using B = PanelButton;
    const auto button = [this] (B b, const char* label, int x, int y, LedButton::Look look = LedButton::Look::black, int width = 54) -> LedButton&
    {
        return press (buttonId (b), label, x, y, look, colour::accent, 20, width);
    };

    hold ("hold", "HOLD / REST", X (283), Y (610), LedButton::Look::black, colour::accent, 20)
        .setHint ("HOLD: keep repeating the current step", &status);
    button (B::pattern, "PATTERN (BANK)", X (463), Y (610), LedButton::Look::black, 80).setHint ("PATTERN: then press a step button to pick one of its eight patterns (with SHIFT, one of the eight banks)", &status);
    auto& resetButton = button (B::reset, "RESET / ACCENT", X (283), Y (688), LedButton::Look::black, 72);
    resetButton.setHint ("RESET: back to step 1 (with SHIFT, ACCENT: accent the notes you record)", &status);
    hold ("shift", "(SHIFT)", X (376), Y (688), LedButton::Look::black, colour::accent, 20)
        .setHint ("SHIFT: hold it for the second job of RUN/STOP (record), RESET (accent) and PATTERN (bank)", &status);
    auto& run = button (B::runStop, "RUN / STOP (REC)", X (463), Y (688), LedButton::Look::black, 76);
    run.setHint ("RUN/STOP: start or stop the sequencer (with SHIFT, record)", &status);
    auto& kb = button (B::kbMode, "(KB)", X (590), Y (688));
    kb.setHint ("KB: the keyboard plays the synth, or records notes when recording", &status);
    auto& stepMode = button (B::stepMode, "(STEP)", X (688), Y (688));
    stepMode.setHint ("STEP: the step buttons edit the pattern", &status);

    // The four pages of eight steps, and where the pattern ends.
    const double pageX[] = { 855, 947, 1133, 1225 };
    const char* const pageNames[] = { "1-8", "9-16", "17-24", "25-32" };
    LedButton* pageButtons[4] {};
    for (int i = 0; i < 4; ++i)
        pageButtons[i] = &button ((B) ((int) B::page1 + i), pageNames[i], X (pageX[i]), Y (608));
    auto& setEnd = button (B::setEnd, "SET END", X (1317), Y (608));
    setEnd.setHint ("SET END: then press a step button to end the pattern there", &status);

    LedButton* stepButtons[8] {};
    std::vector<juce::Point<int>> playLights, patternLights;
    for (int i = 0; i < 8; ++i)
    {
        const double x = 808 + 93.0 * i;
        stepButtons[i] = &button ((B) ((int) B::step1 + i), juce::String (i + 1).toRawUTF8(), X (x), Y (683), LedButton::Look::pad);
        stepButtons[i]->setHint ("STEP " + juce::String (i + 1) + ": switch the step on or off, or edit it with the buttons beneath", &status);
        playLights.push_back ({ X (x), Y (730) });
        patternLights.push_back ({ X (533.0 + 29.7 * i), Y (605) });
    }
    lightRow (playLights, colour::bitOn, [this] { auto w = processor.viewWord0(); return ((w >> 8) | (w >> 16)) & 0xffu; }, 12);
    for (int i = 0; i < 8; ++i)
        printLegend (juce::String (i + 1), X (533.0 + 29.7 * i) - 3, Y (605) + 10, 8.5f);
    printLabel ("OCTAVE / LOCATION", X (533.0), Y (605) - 28, 9.5f);
    lightRow (patternLights, colour::accent, [this] { return 1u << (processor.viewWord1() & 7u); }, 10);

    onTimer = [this, stepButtons, pageButtons, &run, &kb, &stepMode, &setEnd]
    {
        const auto w0 = processor.viewWord0();
        for (int i = 0; i < 8; ++i)
            stepButtons[i]->setLit ((w0 >> i) & 1u);
        for (int i = 0; i < 4; ++i)
            pageButtons[i]->setLit ((int) (w0 >> 30) == i);
        run.setLit ((w0 >> 24) & 1u);
        kb.setLit (! ((w0 >> 26) & 1u));
        stepMode.setLit ((w0 >> 26) & 1u);
        setEnd.setLit ((w0 >> 29) & 1u);
    };
}

void Mother32Editor::addExtraStrip()
{
    // The selected step's values: the readouts follow whichever step button was last pressed.
    auto& note = pressPair (buttonId (PanelButton::noteUp), buttonId (PanelButton::noteDown), "NOTE", 545, 596, 56);
    auto& gate = pressPair (buttonId (PanelButton::gateUp), buttonId (PanelButton::gateDown), "GATE", 610, 596, 56);
    auto& ratchet = pressPair (buttonId (PanelButton::ratchetUp), buttonId (PanelButton::ratchetDown), "RATCHET", 680, 596, 62);
    auto& glide = press (buttonId (PanelButton::glide), "GLIDE", 750, 596, LedButton::Look::black, colour::accent, 20, 50);
    auto& accent = press (buttonId (PanelButton::accent), "ACCENT", 810, 596, LedButton::Look::black, colour::accent, 20, 54);
    auto& rest = press (buttonId (PanelButton::rest), "REST", 870, 596, LedButton::Look::black, colour::accent, 20, 50);

    toggle ("hostSync", "HOST SYNC", 945, 596, 72).setHint ("HOST SYNC: step from the host's tempo and position instead of the TEMPO knob", &status);
    cycle ("hostSteps", "STEPS / BEAT", 1030, 596, 80, false).setHint ("STEPS / BEAT: sequencer steps per quarter note when synced to the host", &status);
    cycle ("tempoInput", "TEMPO JACK", 1117, 596, 76, false).setHint ("TEMPO JACK: the TEMPO input takes a control voltage for the speed, or a clock for each step", &status);
    cycle ("assign", "ASSIGN OUT", 1220, 596, 100, false).setHint ("ASSIGN OUT: what the ASSIGN jack carries (the real one is set from a MIDI program change)", &status);
    knob ("swing", "SWING", 1310, 596, 44);

    const auto previous = onTimer;
    onTimer = [this, previous, &note, &gate, &ratchet, &glide, &accent, &rest]
    {
        if (previous)
            previous();
        const auto w = processor.viewWord1();
        const bool has = (w >> 9) & 1u;
        note.setReadout (has ? noteText ((int) ((w >> 10) & 127u)) : "-");
        gate.setReadout (has ? juce::String ((int) ((w >> 17) & 15u)) + "/8" : "-");
        ratchet.setReadout (has ? "x" + juce::String ((int) ((w >> 21) & 7u)) : "-");
        glide.setLit (has && ((w >> 24) & 1u));
        accent.setLit (has ? ((w >> 25) & 1u) : ((w >> 27) & 1u));
        rest.setLit (has && ((w >> 26) & 1u));
    };
}

void Mother32Editor::addPatchJacks()
{
    const auto bay = Mother32Engine::makePatchBay();
    const double c[] = { 1598, 1682, 1766, 1850 };
    const double r[] = { 115, 197, 280, 363, 447, 530, 618, 700 };
    const auto in = [&] (const char* id, int col, int row) { return PanelEditor::JackPlace { id, false, c[col], r[row] }; };
    const auto out = [&] (const char* id, int col, int row) { return PanelEditor::JackPlace { id, true, c[col], r[row] }; };
    patchBay (bay,
    {
        in ("extAudio", 0, 0), in ("mixCv", 1, 0), in ("vcaCv", 2, 0), out ("vca", 3, 0),
        out ("noise", 0, 1), in ("vcfCutoff", 1, 1), in ("vcfRes", 2, 1), out ("vcf", 3, 1),
        in ("vco1VOct", 0, 2), in ("vcoLinFm", 1, 2), out ("vcoSaw", 2, 2), out ("vcoPulse", 3, 2),
        in ("vcoMod", 0, 3), in ("lfoRate", 1, 3), out ("lfoTri", 2, 3), out ("lfoSq", 3, 3),
        in ("mix1", 0, 4), in ("mix2", 1, 4), in ("vcMixCtrl", 2, 4), out ("vcMix", 3, 4),
        in ("mult", 0, 5), out ("mult1", 1, 5), out ("mult2", 2, 5), out ("assign", 3, 5),
        in ("gate", 0, 6), out ("eg", 1, 6), out ("kb", 2, 6), out ("gate", 3, 6),
        in ("tempo", 0, 7), in ("runStop", 1, 7), in ("reset", 2, 7), in ("hold", 3, 7),
    });
    printHostJack ("MIDI IN", X (125), Y (485) + 52);
}
} // namespace omega::mother32
