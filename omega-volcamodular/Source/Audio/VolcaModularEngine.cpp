#include "Audio/VolcaModularEngine.h"

#include <Audio/Pitch.h>
#include <Audio/Saturation.h>

namespace omega::volcamodular
{
namespace
{
constexpr int controlEvery = 8;        // samples between two looks at the slow things
constexpr float full = 5.0f;           // volts: a signal's peak, and a control that is all the way up
constexpr float deepestFold = 7.0f, deepestMod = 3.5f, tempoReach = 20.0f;

float triangle (double phase) noexcept { return (float) (4.0 * std::fabs (phase - 0.5) - 1.0); }
void turn (double& phase, double hz, double sampleRate) noexcept
{
    phase += hz / sampleRate;
    phase -= std::floor (phase);
}
} // namespace

PatchBay VolcaModularEngine::makePatchBay()
{
    using K = JackKind;
    PatchBay b ({ { "modulator", "MODULATOR", K::audio }, { "carrier", "CARRIER", K::audio },
                  { "fourth", "GATE /4", K::gate }, { "third", "GATE /3", K::gate }, { "half", "GATE /2", K::gate }, { "gateOut", "GATE", K::gate }, { "pitchOut", "PITCH", K::cv },
                  { "ahrOut", "AHR +", K::cv }, { "ahrInverted", "AHR -", K::cv }, { "ahrEnd", "AHR END", K::gate },
                  { "riseOut", "RISE-FALL +", K::cv }, { "riseInverted", "RISE-FALL -", K::cv }, { "riseEnd", "RISE-FALL END", K::gate },
                  { "stepped", "WOGGLE STEPPED", K::cv }, { "smooth", "WOGGLE SMOOTH", K::cv },
                  { "split1a", "SPLIT 1 A", K::cv }, { "split1b", "SPLIT 1 B", K::cv }, { "split2a", "SPLIT 2 A", K::cv }, { "split2b", "SPLIT 2 B", K::cv },
                  { "cvOut", "CV-IN SIGNAL", K::cv }, { "cvPitch", "CV-IN PITCH", K::cv },
                  { "lpg1Out", "LPG 1 OUT", K::audio }, { "lpg2Out", "LPG 2 OUT", K::audio },
                  { "sum", "a+bxc", K::cv }, { "difference", "a-bxc", K::cv }, { "spaceOut", "SPACE OUT", K::audio },
                  { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio }, { "gates", "BOTH GATES", K::audio, true } },
                { { "pitch", "SOURCE PITCH", K::cv }, { "ratio", "RATIO", K::cv }, { "fold", "FOLD", K::cv }, { "mod", "MOD", K::cv },
                  { "clock", "CLOCK OFFSET", K::cv }, { "gate", "AHR GATE", K::gate }, { "attack", "ATTACK", K::cv }, { "release", "RELEASE", K::cv },
                  { "trigger", "RISE-FALL TRIGGER", K::gate }, { "shape", "SHAPE", K::cv }, { "time", "TIME", K::cv },
                  { "sample", "WOGGLE SAMPLE", K::cv }, { "hold", "WOGGLE TRIGGER", K::gate }, { "split1", "SPLIT 1", K::cv }, { "split2", "SPLIT 2", K::cv },
                  { "lpg1", "LPG 1 IN", K::audio }, { "lpg1Level", "LPG 1 LEVEL", K::cv }, { "lpg2", "LPG 2 IN", K::audio }, { "lpg2Level", "LPG 2 LEVEL", K::cv },
                  { "a", "UTILITY a", K::cv }, { "b", "UTILITY b", K::cv }, { "c", "UTILITY c", K::cv }, { "space", "SPACE OUT IN", K::audio }, { "amount", "SPACE OUT AMOUNT", K::cv },
                  { "cvIn", "CV-IN", K::cv }, { "sync", "SYNC IN", K::clock } });
    // The thin lines on the panel
    b.setNormalSource (inPitch, PatchBay::sourceOfOutput (outPitch));
    b.setNormalSource (inGate, PatchBay::sourceOfOutput (outGate));
    b.setNormalSource (inGateOne, PatchBay::sourceOfOutput (outCarrier));
    b.setNormalSource (inLevelOne, PatchBay::sourceOfOutput (outHold));
    b.setNormalSource (inSpace, PatchBay::sourceOfOutput (outBothGates));
    b.setNormalSource (inB, PatchBay::fiveVoltSource);
    return b;
}

VolcaModularEngine::VolcaModularEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    // Turned back at each threshold, with a corner a little rounder than a perfect one.
    folder.build ([] (double x)
    {
        const double sine = std::sin (1.5707963267948966 * x);
        return 0.75 * 0.6366197723675814 * std::asin (sine) + 0.25 * sine;
    }, (double) deepestFold + 1.0);
    prepare (sampleRate);
}

void VolcaModularEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    for (size_t i = 0; i < moved.size(); ++i)
    {
        moved[i].prepare (sampleRate, 0.003);
        moved[i].snapTo (settings.knobs[i]);
    }
    folder.reset();
    foldNow.prepare (sampleRate);
    amountNow.prepare (sampleRate);
    holds.prepare (sampleRate);
    rises.prepare (sampleRate);
    riseEdge.reset();
    gateEdge.reset();
    holdEnd.prepare (sampleRate);
    riseEnd.prepare (sampleRate);
    woggle.prepare (sampleRate);
    white.prepare (sampleRate);
    for (auto& g : gates)
    {
        g.level.prepare (sampleRate);
        g.filter.prepare (sampleRate);
        g.filter.setResonance (0.25f);
        g.untilControl = 0;
    }
    room.prepare (sampleRate);
    coupling.prepare (sampleRate);
    bay.clear();
    sequence.prepare (sampleRate);
    lines.reset();
    gate = isShort = wentRound = false;
    gateLeft = gapLeft = untilTimes = 0;
    gatesCounted = -1;
    carrier = modulator = 0.25; // a triangle's middle
}

void VolcaModularEngine::setSettings (const Settings& s) noexcept
{
    settings = s;
    knobs.setTargets (s.knobs);
    sequencer().selectPattern (s.sequence);
    sequence.setSettings (settings.steps);
}

// ---- Notes

void VolcaModularEngine::begin (int, const StepNotePlayer::Event& e, bool byHand) noexcept
{
    played = e.note;
    isShort = ! byHand && ! settings.longGates;
    gateLeft = sequence.stepSamples() / 5;
    if (gate && ! e.slides)
        gapLeft = (int) (0.0005 * sampleRate); // the gate falls for a moment, or nothing would hear the new note begin
    if (! gate || ! e.slides)
        gatesCounted = (gatesCounted + 1) % 12;
    gate = true;
}

void VolcaModularEngine::end (int, int note) noexcept { gate = gate && note != played; }

void VolcaModularEngine::allNotesOff() noexcept
{
    lines.reset();
    gate = false;
}

// ---- The modules, in the order a signal usually goes through them

void VolcaModularEngine::tickSequence() noexcept
{
    const float bpm = std::clamp (knobs[tempo] + tempoReach * std::clamp (0.2f * bay.read (inClock), -1.0f, 1.0f), 10.0f, 300.0f);
    if (sequence.tick ((double) bpm, bay.isCabled (inSync), bay.read (inSync)))
        lines.step (settings.steps.recording, [] (int) { return true; });
    if (sequence.hasStopped())
        gatesCounted = -1;
    lines.next (*this);

    if (isShort && gate && --gateLeft <= 0)
        gate = false;
    const bool isUp = gate && gapLeft <= 0;
    gapLeft = std::max (0, gapLeft - 1);
    const float volts = isUp ? full : 0.0f;
    const auto every = [&] (int n) { return gatesCounted % n == 0 ? volts : 0.0f; };
    bay.write (outFourth, every (4));
    bay.write (outThird, every (3));
    bay.write (outHalf, every (2));
    bay.write (outGate, volts);
    pitchVolts = ((float) played + 0.01f * settings.cents[(size_t) (played % 12)] - zeroVoltNote) / 12.0f;
    bay.write (outPitch, pitchVolts);
    bay.write (outSync, sequence.syncOutVolts());
}

void VolcaModularEngine::tickFunctions() noexcept
{
    if (--untilTimes <= 0)
    {
        untilTimes = controlEvery;
        attackTime = attackSeconds (driven (attack, inAttack));
        releaseTime = releaseSeconds (driven (release, inRelease));
        cycleTime = cycleSeconds (driven (riseTime, inTime));
        rising = riseShare (driven (shape, inShape));
    }
    gateEdge.process (bay.read (inGate));
    if (holds.next (gateEdge.isHigh(), attackTime, releaseTime))
        holdEnd.fire();
    bay.write (outHold, full * holds.get());
    bay.write (outHoldInverted, -full * holds.get());
    bay.write (outHoldEnd, holdEnd.next());

    // Cabled from its own end it starts itself, then goes round for ever. Any other cable waits for its first trigger.
    const bool goesRound = bay.isSource (inTrigger, PatchBay::sourceOfOutput (outRiseEnd));
    if (riseEdge.process (bay.read (inTrigger)) || (goesRound && ! wentRound))
        rises.trigger();
    wentRound = goesRound;
    if (rises.next (cycleTime, rising))
        riseEnd.fire();
    bay.write (outRise, full * rises.get());
    bay.write (outRiseInverted, -full * rises.get());
    bay.write (outRiseEnd, riseEnd.next());
}

void VolcaModularEngine::tickSource() noexcept
{
    const double hz = std::clamp (frequencyFromOctaves (261.6255653, (double) (bay.read (inPitch) + (float) settings.octave + (0.01f * knobs[tuning] + wheel) / 12.0f)), 4.0, 12000.0);
    turn (modulator, std::min (18000.0, hz * (double) ratioOf (driven (ratio, inRatio))), sampleRate);
    const float bends = triangle (modulator), depth = driven (modulation, inMod);
    // Through nothing and backwards, so that the note stays the note however far it is bent.
    turn (carrier, hz * (1.0 + (double) (deepestMod * depth * depth * bends)), sampleRate);
    const float push = foldNow.process (driven (fold, inFold));
    bay.write (outModulator, full * bends);
    bay.write (outCarrier, full * folder.process ((1.0f + (deepestFold - 1.0f) * push * push) * triangle (carrier)));
}

float VolcaModularEngine::throughGate (LowPassGate& g, float in, float levelVolts, float cutoffKnob) noexcept
{
    const float level = g.level.process (std::clamp (0.2f * levelVolts, 0.0f, 1.0f));
    if (--g.untilControl <= 0)
    {
        g.untilControl = controlEvery;
        const double top = openHertz (cutoffKnob);
        g.filter.setCutoff (30.0 * std::pow (top / 30.0, std::sqrt ((double) level)));
    }
    return level * g.filter.process (in).low;
}

float VolcaModularEngine::tick() noexcept
{
    const auto& k = knobs.next();
    for (int i = 0; i < numMotionKnobs; ++i)
    {
        moved[(size_t) i].setTarget (sequence.knob (0, i, k[(size_t) i]));
        moved[(size_t) i].next();
    }
    bay.write (outCv, std::clamp (bay.read (inCv), -full, full));
    bay.write (outCvPitch, bay.read (inCv));
    tickSequence();

    const float hiss = woggle.noise (white.next());
    woggle.next (bay.isCabled (inSample) ? bay.read (inSample) : hiss, bay.read (inHold));
    bay.write (outStepped, woggle.stepped());
    bay.write (outSmooth, woggle.smoothed());
    tickFunctions();

    bay.write (outSplitOneA, bay.read (inSplitOne));
    bay.write (outSplitOneB, bay.read (inSplitOne));
    bay.write (outSplitTwoA, bay.read (inSplitTwo));
    bay.write (outSplitTwoB, bay.read (inSplitTwo));
    const float a = bay.read (inA), scaled = bay.read (inB) * std::clamp (k[scaling] + 0.2f * bay.read (inC), -1.0f, 1.0f);
    bay.write (outSum, PatchBay::heldInRange (a + scaled));
    bay.write (outDifference, PatchBay::heldInRange (a - scaled));

    tickSource();
    const float one = throughGate (gates[0], bay.read (inGateOne), bay.read (inLevelOne), knob (cutoffOne));
    const float two = throughGate (gates[1], bay.read (inGateTwo), bay.read (inLevelTwo), knob (cutoffTwo));
    bay.write (outGateOne, one);
    bay.write (outGateTwo, two);
    bay.write (outBothGates, PatchBay::heldInRange (one + two));

    const float dry = 0.2f * bay.read (inSpace), wet = amountNow.process (driven (space, inAmount));
    const float spaced = dry * (1.0f - 0.75f * wet) + room.next (dry) * wet * (0.22f + 0.28f * wet);
    bay.write (outSpace, full * spaced);
    const float out = softClip (1.8f * k[volume] * k[volume] * coupling.process (spaced));
    bay.write (outMix, full * out);
    return out;
}
} // namespace omega::volcamodular
