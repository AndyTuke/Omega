#include "UI/SubharmoniconEditor.h"
#include "Audio/SubharmoniconEngine.h"
#include "Plugin/SubharmoniconProcessor.h"

namespace omega::subharmonicon
{
using namespace omega::ui;

namespace
{
constexpr int bigKnob = 70, midKnob = 56, smallKnob = 50;
using Scale = omega::ui::OmegaLookAndFeel::Scale;
constexpr double stepX[] = { 289, 398, 508, 617 };
} // namespace

SubharmoniconEditor::SubharmoniconEditor (SubharmoniconProcessor& p)
    : PanelEditor (p, "OMEGA SUBHARMONICON", "POLYRHYTHMIC", "ANALOG SYNTHESIZER"), processor (p)
{
    // The picture is the whole manual page: the panel starts at (183, 288) in it.
    setPictureMapping (0.7237, 183.0, 288.0);
    setTitlePosition (50, 584, 1250);
    addSequencers();
    addTransport();
    addOscillators();
    addFilterSection();
    addPatchJacks();
    finish();
}

void SubharmoniconEditor::addSequencers()
{
    for (int s = 0; s < numSequencers; ++s)
    {
        const double y = s == 0 ? 395 : 540;
        std::vector<juce::Point<int>> lights;
        for (int i = 0; i < stepsPerSequencer; ++i)
        {
            knob (knobSpecs[seq1Step1 + s * stepsPerSequencer + i].id, "STEP " + juce::String (i + 1), X (stepX[i]), Y (y), 40).setScale (Scale::marks);
            lights.push_back ({ X (stepX[i]), Y (y + 52) });
        }
        lightRow (lights, colour::bitOn, [this, s] { return (processor.stepLights() >> (s * 4)) & 0xfu; }, 12);
        printLabel ("SEQUENCER " + juce::String (s + 1), (X (stepX[0]) + X (stepX[3])) / 2 - 42, Y (y - 74), 11.0f);
    }

    printLabel ("POLYRHYTHM", (X (stepX[0]) + X (stepX[3])) / 2 - 42, Y (705) - 58, 11.0f);

    // Four rhythm generators, each sending its beat to either or both sequencers.
    for (int n = 0; n < numRhythms; ++n)
    {
        const double x = stepX[n];
        knob (knobSpecs[rhythm1 + n].id, "RHYTHM " + juce::String (n + 1), X (x), Y (705), 44).setScale (Scale::ring);
        toggle (juce::String ("rhythm") + juce::String (n + 1) + "Seq1", "SEQ 1", X (x), Y (780), 50).setLook (LedButton::Look::keyWide, 27);
        toggle (juce::String ("rhythm") + juce::String (n + 1) + "Seq2", "SEQ 2", X (x), Y (832), 50).setLook (LedButton::Look::keyWide, 27);
    }
}

void SubharmoniconEditor::addTransport()
{
    knob ("tempo", "TEMPO", X (333), Y (975), bigKnob).setScale (Scale::ring);

    hold ("reset", "RESET", X (465), Y (928), LedButton::Look::keyNamed, colour::accent, 32)
        .setHint ("RESET: back to step 1; hold it to keep both sequencers on step 1 while the envelopes keep firing", &status);
    press ("next", "NEXT", X (615), Y (928), LedButton::Look::keyNamed, colour::accent, 32, 50);

    auto& eg = led ("EG", X (540), Y (928), LedButton::Look::keyNamed, colour::accent, 32, 50);
    eg.setHint ("EG: off (steps do not fire the envelopes), on, or held (envelopes held open); click to step through", &status);
    eg.onDown = [this] (bool secondary) { setChoice ("egMode", (choiceOf ("egMode") + (secondary ? 2 : 1)) % 3); };

    auto& play = press ("play", "PLAY", X (483), Y (996), LedButton::Look::keyWide, colour::padRed, 32, 62);
    play.setHint ("PLAY: start or stop the sequencers and the clock", &status);

    hold ("trigger", "TRIGGER", X (591), Y (996), LedButton::Look::keyWide, colour::accent, 32)
        .setHint ("TRIGGER: fire the envelopes (a held gate when EG is off)", &status);

    int blink = 0;
    onTimer = [this, &play, &eg, blink]() mutable
    {
        play.setLit (processor.isPlaying());
        const int mode = choiceOf ("egMode");
        blink = (blink + 1) % 10;
        eg.setLit (mode == 1 || (mode == 2 && blink < 5)); // held blinks
    };
}

void SubharmoniconEditor::addOscillators()
{
    // The header over the two oscillators, with a rule either side of its name.
    const int headerX = X (1108);
    printLabel ("OSCILLATORS", headerX, Y (330) + 12, 12.0f);
    printLine (X (700), Y (330) + 12, headerX - 62, Y (330) + 12);
    printLine (headerX + 62, Y (330) + 12, X (1500), Y (330) + 12);

    for (int v = 0; v < 2; ++v)
    {
        const double freqX = v == 0 ? 904 : 1312, switchX = v == 0 ? 795 : 1422;
        const double sub1X = v == 0 ? 823 : 1232, sub2X = v == 0 ? 985 : 1393;
        const juce::String n (v + 1);

        knob (v == 0 ? "vco1Freq" : "vco2Freq", "VCO " + n + " FREQ", X (freqX), Y (462), bigKnob).setScale (Scale::ring);
        // The switch's three positions are printed on the side away from the frequency knob.
        selector (v == 0 ? "wave1" : "wave2", X (switchX), Y (462), { 0, 1, 2 }, { "SQUARE", "PWM", "SAW" },
                  v == 0 ? Side::left : Side::right,
                  "VCO " + n + " WAVE: square on all three (top), square with saw subs and sub 1 pulse-width modulating it (middle), saw on all three (bottom)");
        knob (knobSpecs[vco1Sub1 + v * 2].id, "SUB 1 FREQ", X (sub1X), Y (611), smallKnob).setScale (Scale::ring);
        knob (knobSpecs[vco1Sub2 + v * 2].id, "SUB 2 FREQ", X (sub2X), Y (611), smallKnob).setScale (Scale::ring);

        knob (knobSpecs[vco1Level + v * 3].id, "VCO " + n + " LEVEL", X (freqX - 1), Y (860), smallKnob - 4);
        knob (knobSpecs[vco1Sub1Level + v * 3].id, "SUB 1 LEVEL", X (sub1X), Y (993), smallKnob - 4);
        knob (knobSpecs[vco1Sub2Level + v * 3].id, "SUB 2 LEVEL", X (sub2X), Y (993), smallKnob - 4);

        // What this oscillator's sequencer moves.
        const double assignX[] = { v == 0 ? 828.0 : 1245.0, v == 0 ? 904.0 : 1320.0, v == 0 ? 978.0 : 1394.0 };
        const char* const names[] = { v == 0 ? "OSC 1" : "OSC 2", "SUB 1", "SUB 2" };
        const char* const ids1[] = { "seq1Osc", "seq1Sub1", "seq1Sub2" };
        const char* const ids2[] = { "seq2Osc", "seq2Sub1", "seq2Sub2" };
        for (int a = 0; a < 3; ++a)
            toggle (v == 0 ? ids1[a] : ids2[a], names[a], X (assignX[a]), Y (760), 50).setLook (LedButton::Look::keyNamed, 30);
        printLabel ("SEQ " + n + " ASSIGN", X (assignX[1]), Y (760) - 44, 11.0f);
        printBox ({ X (assignX[0]) - 30, Y (760) - 34, X (assignX[2]) - X (assignX[0]) + 60, 56 });
    }

    choiceLamps ("seqOct", X (1097) - 26, Y (519) - 74, { "+/-5", "+/-2", "+/-1" }, "SEQ OCT: how far a step knob's full turn moves pitch", 0, 56, 14);
    choiceLamps ("quantize", X (1097) - 26, Y (854) - 88, { "12-ET", "8-ET", "12-JI", "8-JI" }, "QUANTIZE: snap the sequencers' pitches to 12 or 8 notes, equal or just tuned (the button below turns it off)", 1, 56, 14);
    cycle ("seqOct", "SEQ OCT", X (1097), Y (519), 64).setLook (LedButton::Look::keyWide, 27).setHint ("SEQ OCT: how far a step knob's full turn moves pitch (+/-5, 2 or 1 octaves)", &status);
    cycle ("quantize", "QUANTIZE", X (1097), Y (854), 64).setLook (LedButton::Look::keyWide, 27).setHint ("QUANTIZE: snap the sequencers' pitches to 12 or 8 notes, equal or just tuned", &status);

    toggle ("hostSync", "HOST SYNC", 700, 604, 72).setHint ("HOST SYNC: step from the host's tempo and position instead of TEMPO", &status);
    cycle ("hostSteps", "CLOCKS / BEAT", 790, 604, 80).setHint ("CLOCKS / BEAT: base clock pulses per beat when synced to the host", &status);
    toggle ("xorLogic", "RHYTHM XOR", 880, 604, 72).setHint ("RHYTHM XOR: rhythms that coincide cancel instead of merging (the default is OR)", &status);
    toggle ("smooth", "SMOOTH", 1030, 604, 60).setHint ("SMOOTH: rounds the envelopes off as an analogue synth's capacitors do, so notes run together without a click. Off is the old sound, to compare", &status);
    toggle ("drift", "DRIFT", 960, 604, 60).setHint ("DRIFT: the two oscillators' tuning wanders a few cents, as analogue oscillators do", &status);
}

void SubharmoniconEditor::addFilterSection()
{
    knob ("cutoff", "CUTOFF", X (1596), Y (410), midKnob);
    knob ("volume", "VOLUME", X (1769), Y (410), midKnob);
    knob ("resonance", "RESONANCE", X (1596), Y (585), midKnob);
    knob ("vcfEgAmt", "VCF EG AMT", X (1769), Y (585), midKnob);
    printBipolar (X (1769), Y (585), midKnob);
    knob ("vcfAttack", "VCF ATTACK", X (1596), Y (805), midKnob).setScale (Scale::ring);
    knob ("vcfDecay", "VCF DECAY", X (1769), Y (805), midKnob).setScale (Scale::ring);
    knob ("vcaAttack", "VCA ATTACK", X (1596), Y (985), midKnob).setScale (Scale::ring);
    knob ("vcaDecay", "VCA DECAY", X (1769), Y (985), midKnob).setScale (Scale::ring);
}

void SubharmoniconEditor::addPatchJacks()
{
    const auto bay = SubharmoniconEngine::makePatchBay();
    const double c[] = { 1245, 1305, 1365, 1425 };
    const double r[] = { 110, 170, 229, 289, 349, 408, 468, 524 };
    const auto in = [&] (const char* id, int col, int row) { return PanelEditor::JackPlace { id, false, c[col], r[row], true }; };
    const auto out = [&] (const char* id, int col, int row) { return PanelEditor::JackPlace { id, true, c[col], r[row], true }; };
    patchBay (bay,
    {
        in ("vco1", 0, 0), in ("vco1Sub", 1, 0), in ("vco1Pwm", 2, 0), out ("vca", 3, 0),
        out ("vco1", 0, 1), out ("vco1Sub1", 1, 1), out ("vco1Sub2", 2, 1), in ("vca", 3, 1),
        in ("vco2", 0, 2), in ("vco2Sub", 1, 2), in ("vco2Pwm", 2, 2), out ("vcaEg", 3, 2),
        out ("vco2", 0, 3), out ("vco2Sub1", 1, 3), out ("vco2Sub2", 2, 3), in ("cutoff", 3, 3),
        in ("play", 0, 4), in ("reset", 1, 4), in ("trigger", 2, 4), out ("vcfEg", 3, 4),
        in ("rhythm1", 0, 5), in ("rhythm2", 1, 5), in ("rhythm3", 2, 5), in ("rhythm4", 3, 5),
        out ("seq1", 0, 6), out ("seq1Clk", 1, 6), out ("seq2", 2, 6), out ("seq2Clk", 3, 6),
        in ("clock", 1, 7), out ("clock", 2, 7), out ("trigger", 3, 7),
    });
    printHostJack ("MIDI IN", (int) c[0], (int) r[7]);
}
} // namespace omega::subharmonicon
