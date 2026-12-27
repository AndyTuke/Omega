#include "Audio/SubharmoniconEngine.h"

#include <numeric>

#include <Audio/ControlMaps.h>
#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::subharmonicon
{
namespace
{
constexpr int controlInterval = 8;     // envelope times and divisions are refreshed this often (samples)
constexpr float egFullScale = 8.0f;    // an envelope's output at its peak, in volts
} // namespace

PatchBay SubharmoniconEngine::makePatchBay()
{
    using K = JackKind;
    PatchBay layout (
        { { "vca", "VCA", K::audio }, { "vco1", "VCO 1", K::audio }, { "vco1Sub1", "VCO 1 SUB 1", K::audio },
          { "vco1Sub2", "VCO 1 SUB 2", K::audio }, { "vcaEg", "VCA EG", K::cv }, { "vco2", "VCO 2", K::audio },
          { "vco2Sub1", "VCO 2 SUB 1", K::audio }, { "vco2Sub2", "VCO 2 SUB 2", K::audio }, { "vcfEg", "VCF EG", K::cv },
          { "seq1", "SEQ 1", K::cv }, { "seq1Clk", "SEQ 1 CLK", K::clock }, { "seq2", "SEQ 2", K::cv },
          { "seq2Clk", "SEQ 2 CLK", K::clock }, { "clock", "CLOCK", K::clock }, { "trigger", "TRIGGER", K::gate } },
        { { "vco1", "VCO 1", K::cv }, { "vco1Sub", "VCO 1 SUB", K::cv }, { "vco1Pwm", "VCO 1 PWM", K::cv },
          { "vca", "VCA", K::cv }, { "vco2", "VCO 2", K::cv }, { "vco2Sub", "VCO 2 SUB", K::cv },
          { "vco2Pwm", "VCO 2 PWM", K::cv }, { "cutoff", "CUTOFF", K::cv }, { "play", "PLAY", K::gate },
          { "reset", "RESET", K::gate }, { "trigger", "TRIGGER", K::gate }, { "rhythm1", "RHYTHM 1", K::cv },
          { "rhythm2", "RHYTHM 2", K::cv }, { "rhythm3", "RHYTHM 3", K::cv }, { "rhythm4", "RHYTHM 4", K::cv },
          { "clock", "CLOCK", K::clock } });

    // The VCO 1 pitch input also drives VCO 2 until a cable is plugged into VCO 2's.
    layout.setNormalFromInput (inVco2, inVco1);
    return layout;
}

SubharmoniconEngine::SubharmoniconEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
}

void SubharmoniconEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    for (auto& osc : vco)
        osc.prepare (sampleRate);
    for (auto& pair : subs)
        for (auto& sub : pair)
            sub.reset();
    drifts[0].prepare (sampleRate, 101u);
    drifts[1].prepare (sampleRate, 202u);
    filter.prepare (sampleRate);
    vcaInput.prepare (sampleRate);
    for (auto* fades : { &mainSaw, &subSaw })
        for (auto& fade : *fades)
            fade.prepare (sampleRate);
    for (auto* eg : { &vcfEg, &vcaEg })
    {
        eg->prepare (sampleRate);
        eg->setIgnoreTriggersDuringAttack (true); // an envelope's attack is never restarted
    }
    clock.prepare (sampleRate);
    for (auto* edge : { &clockEdge, &playEdge, &resetEdge, &resetButtonEdge, &triggerEdge })
        edge->reset();
    bay.clear();
    seqTriggerSamples = buttonTriggerSamples = controlCounter = 0;
    busWasHigh = egWasHeld = false;
    allNotesOff(); // a note-off lost while audio was stopped must not leave a note hanging
    resetSequencers();
}

void SubharmoniconEngine::setSettings (const Settings& s)
{
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
    clock.setHostSync (s.hostSync, (double) s.hostPulsesPerQuarter);
    for (auto* envelope : { &vcfEg, &vcaEg })
        envelope->setRounded (s.smooth);
}

void SubharmoniconEngine::press (Button button)
{
    if (button == Button::play)
        setPlaying (! isPlaying(), transportPlays);
    else
        pendingNext = true;
}

void SubharmoniconEngine::noteOn (int midiNote) noexcept
{
    midiNote = std::clamp (midiNote, 0, 127);
    if (! notesHeld[(size_t) midiNote])
        ++heldCount;
    notesHeld[(size_t) midiNote] = true;
    transpose = (float) (midiNote - 60) / 12.0f; // notes are an offset from C4
}

void SubharmoniconEngine::noteOff (int midiNote) noexcept
{
    midiNote = std::clamp (midiNote, 0, 127);
    if (notesHeld[(size_t) midiNote])
        --heldCount;
    notesHeld[(size_t) midiNote] = false;
}

void SubharmoniconEngine::allNotesOff() noexcept
{
    notesHeld.fill (false);
    heldCount = 0;
}

void SubharmoniconEngine::setPlaying (bool on, bool transport) noexcept
{
    const bool was = isPlaying(), started = transport && ! transportPlays;
    playing = on;
    transportPlays = transport;
    if (! isPlaying() || was)
        return;
    clock.relock(); // following the host, it joins on the song's step
    if (started && ! settings.hostSync)
        resetSequencers();
}

void SubharmoniconEngine::resetSequencers() noexcept
{
    step.fill (0);
    armed.fill (true); // the next clock pulse plays step 1 rather than moving on
    rhythmCount.fill (0);
    rhythmPassing.fill (false);
    seqClockHigh.fill (false);
    refreshSequencerVolts();
}

// The step's knob as a voltage, snapped to the QUANTIZE tuning: SEQ 1 and SEQ 2 output exactly this.
void SubharmoniconEngine::refreshSequencerVolts() noexcept
{
    for (int s = 0; s < numSequencers; ++s)
        seqVolts[(size_t) s] = quantizeTuning (stepKnob (s, step[(size_t) s]) * seqOctaves[std::clamp (settings.seqOct, 0, 2)], settings.tuning);
}

void SubharmoniconEngine::advanceSequencer (int s, bool forced) noexcept
{
    const auto i = (size_t) s;
    if (forced)
    {
        armed[i] = false;
        step[i] = (step[i] + 1) % stepsPerSequencer;
    }
    else if (armed[i])
        armed[i] = false;                                   // plays step 1
    else if (! holding)
        step[i] = (step[i] + 1) % stepsPerSequencer;        // RESET held keeps it on step 1
    refreshSequencerVolts();
}

int SubharmoniconEngine::rhythmDivision (int n) const noexcept
{
    const int knobPosition = (int) std::lround (settings.knobs[(size_t) (rhythm1 + n)]);
    return offsetDivision (17 - knobPosition, -bay.read (inRhythm1 + n));
}

// How many times a sequencer has stepped in base pulses 0 to lastPulse, or before pulse 0 (a pre-roll) minus
// the steps still to come before it, so bar 1 always starts on step 1. From its assigned rhythm
// divisions, by inclusion-exclusion over their common multiples (closed form, so a jump deep into a
// song costs no more than one at bar 1). OR counts pulses where any division lands; XOR counts
// those where an odd number land, which weights each k-way overlap by (-2)^(k-1).
static std::int64_t stepsUpTo (std::int64_t lastPulse, const int* divisions, int count, bool xorLogic) noexcept
{
    const bool before = lastPulse < 0;
    const std::int64_t span = before ? -(lastPulse + 1) : lastPulse;
    std::int64_t total = 0;
    for (int subset = 1; subset < (1 << count); ++subset)
    {
        std::int64_t multiple = 1;
        int members = 0;
        for (int i = 0; i < count; ++i)
            if (subset & (1 << i))
            {
                multiple = std::lcm (multiple, (std::int64_t) divisions[i]);
                ++members;
            }
        const std::int64_t landings = span / multiple + (before ? 0 : 1); // pulse 0 is a landing for every division
        const std::int64_t weight = xorLogic ? (std::int64_t) 1 << (members - 1) : 1;
        total += ((members % 2 == 1) ? weight : -weight) * landings;
    }
    return before ? -total : total;
}

void SubharmoniconEngine::lockToTimeline (std::int64_t lastPulse) noexcept
{
    for (int n = 0; n < numRhythms; ++n)
        rhythmCount[(size_t) n] = TimelineLock::wrap (lastPulse + 1, rhythmDivision (n));
    rhythmPassing.fill (false);

    for (int s = 0; s < numSequencers; ++s)
    {
        int divisions[numRhythms] {};
        int count = 0;
        for (int n = 0; n < numRhythms; ++n)
            if (settings.rhythmTo[n][s])
                divisions[count++] = rhythmDivision (n);

        const auto steps = stepsUpTo (lastPulse, divisions, count, settings.xorLogic);
        armed[(size_t) s] = steps == 0; // the first step it takes plays step 1
        step[(size_t) s] = steps == 0 ? 0 : TimelineLock::wrap (steps - 1, stepsPerSequencer);
    }
    seqClockHigh.fill (false);
    clockEdge.reset(); // a pulse already high at the new position still counts as this pulse
    refreshSequencerVolts();
}

void SubharmoniconEngine::updateControlRate() noexcept
{
    const auto& k = settings.knobs;
    vcfEg.setAttackSeconds ((double) k[vcfAttack]);
    vcfEg.setDecaySeconds ((double) k[vcfDecay]);
    vcaEg.setAttackSeconds ((double) k[vcaAttack]);
    vcaEg.setDecaySeconds ((double) k[vcaDecay]);
    refreshSequencerVolts();

    // The subharmonic divisions: the knob, the VCO's SUB CV jack, and the sequencer when it is assigned to a sub.
    for (int v = 0; v < 2; ++v)
        for (int m = 0; m < 2; ++m)
        {
            int division = (int) std::lround (k[(size_t) (vco1Sub1 + v * 2 + m)]);
            division = offsetDivision (division, bay.read (v == 0 ? inVco1Sub : inVco2Sub));
            if (settings.assign[v][1 + m])
                division = std::clamp (division + (int) std::lround (stepKnob (v, step[(size_t) v]) * 8.0f), 1, 16);
            subs[(size_t) v][(size_t) m].setDivision (division);
        }
}

float SubharmoniconEngine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();

    // --- Transport: PLAY and RESET ---
    if (bay.isCabled (inPlay))
    {
        const bool wasHigh = playEdge.isHigh();
        const bool rose = playEdge.process (bay.read (inPlay));
        if (rose)
            setPlaying (true, transportPlays);
        else if (wasHigh && ! playEdge.isHigh())
            playing = false;
    }

    const bool jackReset = resetEdge.process (bay.read (inReset));
    const bool buttonReset = resetButtonEdge.process (settings.resetButton ? clockHighVolts : 0.0f);
    holding = settings.resetButton || resetEdge.isHigh();
    if (jackReset || buttonReset)
    {
        resetSequencers();
        rhythmCount.fill (0);
    }

    // --- The base clock: MIDI clock, else a cable in CLOCK, else the host or the TEMPO knob ---
    float base;
    const bool externalClock = ! clock.isMidiClockActive() && bay.isCabled (inClock);
    if (externalClock)
        base = bay.read (inClock);
    else
    {
        clock.setInternalRateHz ((double) k[tempo]);
        const float generated = clock.next();
        base = isPlaying() ? generated : 0.0f;
    }
    bay.write (outClock, base);
    const bool baseHigh = base > 2.5f;

    // --- Timeline lock: after a transport start, loop or jump, put the rhythm generators and both
    //     sequencers where they would be had they run from the start of the song ---
    std::int64_t lastPulse = 0;
    if (clock.takeTimelineLock (lastPulse) && ! externalClock)
        lockToTimeline (lastPulse);

    // --- Rhythm generators: each passes every Nth base pulse ---
    if (clockEdge.process (base))
        for (int n = 0; n < numRhythms; ++n)
        {
            const int division = rhythmDivision (n);
            rhythmCount[(size_t) n] %= division;
            rhythmPassing[(size_t) n] = rhythmCount[(size_t) n] == 0;
            rhythmCount[(size_t) n] = (rhythmCount[(size_t) n] + 1) % division;
        }

    // --- Sequencers: each steps on the OR (or XOR) of the rhythm generators assigned to it ---
    bool anyStep = false;
    for (int s = 0; s < numSequencers; ++s)
    {
        int high = 0;
        for (int n = 0; n < numRhythms; ++n)
            if (settings.rhythmTo[n][s] && rhythmPassing[(size_t) n] && baseHigh)
                ++high;
        const bool combined = settings.xorLogic ? (high % 2 == 1) : high > 0;
        if (combined && ! seqClockHigh[(size_t) s])
        {
            advanceSequencer (s, false);
            anyStep = true;
        }
        seqClockHigh[(size_t) s] = combined;
        bay.write (s == 0 ? outSeq1Clk : outSeq2Clk, combined ? clockHighVolts : 0.0f);
    }
    if (pendingNext)
    {
        for (int s = 0; s < numSequencers; ++s)
            advanceSequencer (s, true);
        pendingNext = false;
    }
    bay.write (outSeq1, seqVolts[0]);
    bay.write (outSeq2, seqVolts[1]);

    // --- Triggers: the sequencers (EG On), the TRIGGER button and jack, and held MIDI notes ---
    const int pulseLength = (int) (0.002 * sampleRate);
    if (anyStep && settings.egMode == 1)
        seqTriggerSamples = pulseLength;
    const bool buttonHeld = settings.triggerButton;
    if (buttonHeld && ! triggerWasHeld && settings.egMode == 1)
        buttonTriggerSamples = pulseLength;      // with the EG button on, the button is a trigger
    triggerWasHeld = buttonHeld;

    triggerEdge.process (bay.read (inTrigger));
    const bool busHigh = triggerEdge.isHigh() || seqTriggerSamples > 0 || buttonTriggerSamples > 0
                         || (buttonHeld && settings.egMode == 0)   // with it off, the button is a gate
                         || heldCount > 0;
    seqTriggerSamples = std::max (0, seqTriggerSamples - 1);
    buttonTriggerSamples = std::max (0, buttonTriggerSamples - 1);
    bay.write (outTrigger, busHigh ? clockHighVolts : 0.0f);

    if (busHigh && ! busWasHigh)
    {
        vcfEg.gateOn();
        vcaEg.gateOn();
    }
    else if (! busHigh && busWasHigh)
    {
        vcfEg.gateOff();
        vcaEg.gateOff();
    }
    busWasHigh = busHigh;

    const bool held = settings.egMode == 2;
    if (held != egWasHeld)
    {
        vcfEg.setHeld (held);
        vcaEg.setHeld (held);
        egWasHeld = held;
    }

    if (++controlCounter >= controlInterval)
    {
        controlCounter = 0;
        updateControlRate();
    }

    const float vcfLevel = vcfEg.next(), vcaLevel = vcaEg.next();
    bay.write (outVcfEg, vcfLevel * egFullScale);
    bay.write (outVcaEg, vcaLevel * egFullScale);

    // --- Oscillators and their subharmonics ---
    std::array<float, 6> voices {};
    for (int v = 0; v < 2; ++v)
    {
        const auto i = (size_t) v;
        const double detune = settings.drift ? (double) drifts[i].next() : 0.0;
        const double octaves = (double) bay.read (v == 0 ? inVco1 : inVco2) + (settings.assign[v][assignOsc] ? (double) seqVolts[i] : 0.0)
                               + (double) transpose + detune;
        const double frequency = std::min ((double) k[(size_t) (vco1Freq + v)] * std::exp2 (octaves), sampleRate * 0.45);
        const double increment = frequency / sampleRate;
        vco[i].setFrequency (frequency);

        const double phase = vco[i].getPhase();
        const int wave = settings.wave[i];
        const float sub1Saw = subs[i][0].saw (phase, increment);

        // The pulse width: the PWM jack if patched, else (middle wave position) the first sub's saw, else a square.
        const int pwmInput = v == 0 ? inVco1Pwm : inVco2Pwm;
        float width = 0.5f;
        if (bay.isCabled (pwmInput))
            width = 0.5f + std::clamp (bay.read (pwmInput) / 5.0f, -1.0f, 1.0f) * 0.49f;
        else if (wave == 1)
            width = 0.5f + 0.4f * sub1Saw;
        vco[i].setPulseWidth (width);

        const float main = vco[i].nextBlend (Waveform::pulse, Waveform::saw, mainSaw[i].next (wave == 2));
        const bool wrapped = vco[i].getPhase() < phase;

        const float subSawAmount = subSaw[i].next (wave != 0);
        float sub[2];
        for (size_t m = 0; m < 2; ++m)
        {
            const float square = subSawAmount < 1.0f ? subs[i][m].pulse (phase, increment, width) : 0.0f;
            const float saw = subSawAmount > 0.0f ? subs[i][m].saw (phase, increment) : 0.0f;
            sub[m] = square + (saw - square) * subSawAmount;
        }
        for (auto& s : subs[i])
            s.advance (wrapped);

        voices[i * 3] = main;
        voices[i * 3 + 1] = sub[0];
        voices[i * 3 + 2] = sub[1];
        bay.write (v == 0 ? outVco1 : outVco2, main * 5.0f);
        bay.write (v == 0 ? outVco1Sub1 : outVco2Sub1, sub[0] * 5.0f);
        bay.write (v == 0 ? outVco1Sub2 : outVco2Sub2, sub[1] * 5.0f);
    }

    // --- The mixer: six channels that saturate warmly when they are all up ---
    float sum = 0.0f;
    for (size_t c = 0; c < 6; ++c)
        sum += voices[c] * k[(size_t) (vco1Level + (int) c)];
    const float mixed = softClip (sum * 0.6f);

    // --- The ladder filter, its envelope and the CUTOFF jack, then the amplifier ---
    const double cutoffOctaves = (double) k[vcfEgAmt] * (double) vcfLevel * 5.0 + (double) bay.read (inCutoff);
    filter.setCutoff ((double) k[cutoff] * std::exp2 (cutoffOctaves));
    filter.setResonance (std::min (k[resonance] * 1.35f, 1.2f));
    const float filtered = filter.process (mixed);

    const float gain = std::clamp ((vcaLevel * egFullScale + bay.read (inVca)) / egFullScale, 0.0f, 1.0f);
    const float voice = vcaInput.process (filtered) * gain;
    bay.write (outVca, voice * 5.0f);
    return softClip (voice * k[volume] * 0.8f);
}
} // namespace omega::subharmonicon
