#include "Audio/Mother32Engine.h"

#include <Audio/ControlMaps.h>
#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::mother32
{
namespace
{
constexpr float egFullScale = 7.5f;   // the envelope's output at its peak, in volts
constexpr int controlInterval = 8;

float clamp01 (float v) noexcept { return std::clamp (v, 0.0f, 1.0f); }
} // namespace

PatchBay Mother32Engine::makePatchBay()
{
    using K = JackKind;
    PatchBay layout (
        { { "vca", "VCA", K::audio }, { "noise", "NOISE", K::audio }, { "vcf", "VCF", K::audio },
          { "vcoSaw", "VCO SAW", K::audio }, { "vcoPulse", "VCO PULSE", K::audio }, { "lfoTri", "LFO TRI", K::cv },
          { "lfoSq", "LFO SQ", K::cv }, { "vcMix", "VC MIX", K::cv }, { "mult1", "MULT 1", K::cv },
          { "mult2", "MULT 2", K::cv }, { "assign", "ASSIGN", K::cv }, { "eg", "EG", K::cv },
          { "kb", "KB", K::cv }, { "gate", "GATE", K::gate } },
        { { "extAudio", "EXT AUDIO", K::audio }, { "mixCv", "MIX CV", K::cv }, { "vcaCv", "VCA CV", K::cv },
          { "vcfCutoff", "VCF CUTOFF", K::cv }, { "vcfRes", "VCF RES", K::cv }, { "vco1VOct", "VCO 1V/OCT", K::cv },
          { "vcoLinFm", "VCO LIN FM", K::cv }, { "vcoMod", "VCO MOD", K::cv }, { "lfoRate", "LFO RATE", K::cv },
          { "mix1", "MIX 1", K::cv }, { "mix2", "MIX 2", K::cv }, { "vcMixCtrl", "VC MIX CTRL", K::cv },
          { "mult", "MULT", K::cv }, { "gate", "GATE", K::gate }, { "tempo", "TEMPO", K::clock },
          { "runStop", "RUN/STOP", K::gate }, { "reset", "RESET", K::gate }, { "hold", "HOLD", K::gate } });

    const auto source = [] (int output) { return PatchBay::sourceOfOutput (output); };
    layout.setNormalSource (inExtAudio, source (outNoise));
    layout.setNormalSource (inVcaCv, source (outEg));
    layout.setNormalSource (inVco1VOct, source (outKb));
    layout.setNormalSource (inVcoMod, source (outEg));
    layout.setNormalSource (inMix2, PatchBay::fiveVoltSource);   // MIX 1 is normalled to 0 V, MIX 2 to +5 V
    return layout;
}

Mother32Engine::Mother32Engine() : bay (makePatchBay()), state (makeDefaultState())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
}

void Mother32Engine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    noise.prepare (sampleRate);
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    sawOsc.prepare (sampleRate);
    pulseOsc.prepare (sampleRate);
    filter.prepare (sampleRate);
    vcaInput.prepare (sampleRate);
    for (auto* fade : { &vcoPulse, &highPass, &vcaOn })
        fade->prepare (sampleRate);
    eg.prepare (sampleRate);
    clock.prepare (sampleRate);
    for (auto* edge : { &clockEdge, &runEdge, &resetEdge, &gateEdge })
        edge->reset();
    bay.clear();
    head.prepare (sampleRate);
    controlCounter = 0;
    pitchVolts = pitchTarget = 0.0f;
    accentLevel = 0.0f;
    lfoPhase = 0.0;
    allNotesOff(); // a note-off lost while audio was stopped must not leave a note hanging
    egGateWasHigh = false;
    resetSequence();
}

void Mother32Engine::setSettings (const Settings& s)
{
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
    clock.setHostSync (s.hostSync, (double) s.hostPulsesPerQuarter);
    eg.setRounded (s.smooth);
}

void Mother32Engine::setSequencerState (const SequencerState& incoming) noexcept
{
    state = incoming;
    state.selected = std::clamp (state.selected, 0, numPatterns - 1);
    ++edits;
}

void Mother32Engine::setRunning (bool on, bool transport) noexcept
{
    const bool was = isRunning(), started = transport && ! transportPlays;
    running = on;
    transportPlays = transport;
    if (! isRunning() || was)
        return;
    head.forgetInterval();
    clock.relock(); // following the host, it joins on the song's step
    if (started && ! settings.hostSync)
        resetSequence();
}

void Mother32Engine::start() noexcept
{
    if (! running)
        head.forgetInterval();
    running = true;
}

void Mother32Engine::resetSequence() noexcept
{
    head.reset (sequencerPanel.pattern().length);
}

void Mother32Engine::press (PanelButton button, bool shift)
{
    const int selectedBefore = state.selected;
    const auto action = sequencerPanel.press (button, shift);
    if (action.toggleRun)
        setRunning (! isRunning(), transportPlays);
    if (action.reset)
        resetSequence();
    if (state.selected != selectedBefore)
        resetSequence();
    ++edits; // any button may have changed a pattern
}

void Mother32Engine::noteOn (int midiNote, int velocity) noexcept
{
    midiNote = std::clamp (midiNote, 0, 127);
    midiValues[midiVelocity] = (float) velocity / 127.0f;

    const bool written = sequencerPanel.writeNote (midiNote, isRunning(), head.place()); // it is heard as well
    if (written)
        ++edits;

    if (! keysHeld[(size_t) midiNote])
        ++heldCount;
    keysHeld[(size_t) midiNote] = true;
    lastKey = midiNote;

    if (isRunning() && ! written)
        transposeSemitones = std::clamp (midiNote - 60, -24, 24);   // played over a sequence, a key transposes it
    else
    {
        setTargetPitch (midiNote, true);
        liveGate = true;
    }
}

void Mother32Engine::noteOff (int midiNote) noexcept
{
    midiNote = std::clamp (midiNote, 0, 127);
    if (keysHeld[(size_t) midiNote])
        --heldCount;
    keysHeld[(size_t) midiNote] = false;
    if (heldCount <= 0)
    {
        heldCount = 0;
        liveGate = false;
        transposeSemitones = 0;
    }
}

void Mother32Engine::allNotesOff() noexcept
{
    keysHeld.fill (false);
    heldCount = 0;
    liveGate = false;
    transposeSemitones = 0;
}

void Mother32Engine::setTargetPitch (int note, bool glided) noexcept
{
    pitchTarget = (float) (note - 60) / 12.0f;
    glideNext = glided;
    if (! glided)
        pitchVolts = pitchTarget;
}

// A step has begun: play its note.
void Mother32Engine::beginStep() noexcept
{
    randomHold = random.nextUnit() * 5.0f;
    if (! head.step().rest)
        setTargetPitch (head.step().note + transposeSemitones, head.step().glide != 0);
}

void Mother32Engine::onClockPulse() noexcept
{
    const bool hold = settings.holdButton || bay.read (inHold) > 2.5f;
    if (head.pulse (sequencerPanel.pattern(), hold, settings.knobs[Knob::swing]))
        beginStep();
}

float Mother32Engine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();

    // --- Transport jacks ---
    if (runEdge.process (bay.read (inRunStop)))
        setRunning (! isRunning(), transportPlays);
    if (resetEdge.process (bay.read (inReset)))
        resetSequence();

    // --- The clock: an external pulse train in TEMPO, or the host, MIDI clock or the TEMPO knob ---
    float base;
    const bool externalClock = settings.clockInput && bay.isCabled (inTempo) && ! clock.isMidiClockActive();
    if (externalClock)
        base = bay.read (inTempo);
    else
    {
        const double bpm = (double) k[Knob::tempo] * (bay.isCabled (inTempo) ? std::exp2 ((double) bay.read (inTempo)) : 1.0);
        clock.setInternalRateHz (bpm / 15.0);   // sixteenth-note steps
        const float generated = clock.next();
        base = isRunning() ? generated : 0.0f;
    }
    const bool clockHigh = base > 2.5f;

    // Timeline lock: after a transport start, loop or jump, sit on the step the host position implies.
    std::int64_t lastPulse = 0;
    if (clock.takeTimelineLock (lastPulse) && ! externalClock)
    {
        head.sitOn (lastPulse, sequencerPanel.pattern().length);
        clockEdge.reset();
    }
    if (clockEdge.process (base) && isRunning())
        onClockPulse();

    if (head.next (sequencerPanel.pattern()))
        beginStep();

    // --- Gate and accent: the sequencer, a key held on the keyboard, or the GATE jack ---
    const bool gateJack = bay.isCabled (inGate) && bay.read (inGate) > 2.5f;
    const bool seqGate = isRunning() && head.gate();
    const bool gate = seqGate || liveGate || gateJack;
    const bool accented = (seqGate && head.step().accent != 0) || (liveGate && midiValues[midiVelocity] > 0.8f);
    accentLevel += ((accented ? 1.0f : 0.0f) - accentLevel) * (accented ? 0.01f : 0.0007f);
    bay.write (outGate, gate ? 5.0f : 0.0f);

    if (gate && ! egGateWasHigh)
    {
        eg.gateOn();
        if (! settings.sustain)
            eg.gateOff(); // without sustain the envelope runs attack then decay whatever the gate does
    }
    else if (! gate && egGateWasHigh)
        eg.gateOff();
    egGateWasHigh = gate;

    if (++controlCounter >= controlInterval)
    {
        controlCounter = 0;
        eg.setAttackSeconds ((double) k[Knob::attack]);
        eg.setDecaySeconds ((double) k[Knob::decay]);
    }
    const float egLevel = eg.next();
    bay.write (outEg, egLevel * egFullScale);

    // --- Pitch: the keyboard / sequence note with glide, plus pitch bend ---
    if (pitchVolts != pitchTarget)
    {
        const double seconds = glideNext ? (double) k[Knob::glide] : 0.0;
        const float coefficient = seconds <= 0.0005 ? 1.0f : (float) (1.0 - std::exp (-1.0 / (seconds * 0.3 * sampleRate)));
        pitchVolts += (pitchTarget - pitchVolts) * coefficient;
        if (std::fabs (pitchTarget - pitchVolts) < 1.0e-5f)
            pitchVolts = pitchTarget;
    }
    bay.write (outKb, pitchVolts);

    // --- LFO and noise ---
    const double lfoHz = (double) k[Knob::lfoRate] * std::exp2 ((double) bay.read (inLfoRate));
    lfoPhase += std::min (lfoHz, 600.0) / sampleRate;
    lfoPhase -= std::floor (lfoPhase);
    const float lfoTriangle = (float) (1.0 - 4.0 * std::fabs (lfoPhase - 0.5));
    const float lfoSquare = lfoPhase < 0.5 ? 1.0f : -1.0f;
    lfoPositive = lfoPhase < 0.5;
    bay.write (outLfoTri, lfoTriangle * 5.0f);
    bay.write (outLfoSq, lfoSquare * 5.0f);
    bay.write (outNoise, noise.next() * 5.0f);
    const float lfo = settings.lfoSquare ? lfoSquare : lfoTriangle;

    // --- The oscillator: pitch from the 1V/OCT jack (normalled to the keyboard), the knob, the modulator ---
    const float modSource = settings.vcoModEg ? clamp01 (bay.read (inVcoMod) / egFullScale) : lfo;
    const float vcoMod = k[Knob::vcoModAmount] * modSource;
    double octaves = (double) bay.read (inVco1VOct) + (double) k[Knob::frequency] + (double) midiValues[midiBend] * 1.0;
    if (! settings.vcoModPulseWidth)
        octaves += (double) vcoMod * 2.0;
    const double frequency = std::min (261.6256 * std::exp2 (octaves), sampleRate * 0.45);
    sawOsc.setFrequency (frequency);
    pulseOsc.setFrequency (frequency);

    float width = k[Knob::pulseWidth];
    if (settings.vcoModPulseWidth)
        width = std::clamp (width + vcoMod * 0.48f, 0.02f, 0.98f);
    pulseOsc.setPulseWidth (width);

    const float linearFm = bay.read (inVcoLinFm) / 5.0f * 0.5f;   // cycles of phase per volt-fifth
    const float saw = sawOsc.next (Waveform::saw, linearFm);
    const float pulse = pulseOsc.next (Waveform::pulse, linearFm);
    bay.write (outVcoSaw, saw * 5.0f);
    bay.write (outVcoPulse, pulse * 5.0f);

    // --- The mixer: VCO against noise (or the external input), the MIX CV adds to the knob ---
    const float mixAmount = clamp01 (k[Knob::mix] + bay.read (inMixCv) / 5.0f);
    const float oscillator = saw + (pulse - saw) * vcoPulse.next (settings.vcoPulse);
    const float mixed = softClip (oscillator * (1.0f - mixAmount) + bay.read (inExtAudio) / 5.0f * mixAmount);

    // --- The ladder filter: its cutoff jack, the modulator and the accent move the cutoff ---
    float filterMod = 0.0f;
    if (settings.vcfModEg)
        filterMod = egLevel;
    else
        filterMod = lfo;
    const float polarity = settings.vcfModNegative ? -1.0f : 1.0f;
    const double cutoffOctaves = (double) bay.read (inVcfCutoff) + (double) (k[Knob::vcfModAmount] * filterMod * polarity * 5.0f)
                                 + (double) accentLevel * 1.5;
    filter.setCutoff ((double) k[Knob::cutoff] * std::exp2 (cutoffOctaves));
    filter.setResonance (std::min ((k[Knob::resonance] + bay.read (inVcfRes) / 5.0f) * 1.35f, 1.2f));
    const float lowPass = filter.process (mixed);
    const float filtered = lowPass + (filter.highPass() - lowPass) * highPass.next (settings.highPass);
    bay.write (outVcf, filtered * 5.0f);

    // --- The amplifier: the envelope through VCA CV (normalled), or always open; accent adds a boost ---
    const float envelopeGain = clamp01 (bay.read (inVcaCv) / egFullScale);
    const float gain = (envelopeGain + (1.0f - envelopeGain) * vcaOn.next (settings.vcaOn)) * (1.0f + accentLevel * 0.35f);
    const float voice = vcaInput.process (filtered) * gain;
    bay.write (outVca, voice * 5.0f);

    // --- The voltage-controlled mixer and the splitter, and the ASSIGN jack ---
    const float crossfade = clamp01 (k[Knob::vcMix] + bay.read (inVcMixCtrl) / 5.0f);
    bay.write (outVcMix, bay.read (inMix1) * (1.0f - crossfade) + bay.read (inMix2) * crossfade);
    bay.write (outMult1, bay.read (inMult));
    bay.write (outMult2, bay.read (inMult));
    bay.write (outAssign, assignedVolts (settings.assignMode, head, sequencerPanel.pattern().length, clockHigh, accentLevel > 0.5f, randomHold, midiValues, sampleRate));

    return softClip (voice * k[Knob::volume] * 1.6f);
}

std::uint32_t Mother32Engine::viewWord0() const noexcept
{
    const auto& p = sequencerPanel.pattern();
    const int first = sequencerPanel.page * 8;
    std::uint32_t word = 0;
    for (int i = 0; i < 8; ++i)
    {
        const int step = first + i;
        if (step < p.length && ! p.steps[(size_t) step].rest)
            word |= 1u << i;
        if (isRunning() && step == head.place())
            word |= 1u << (8 + i);
        if (step == sequencerPanel.editStep)
            word |= 1u << (16 + i);
    }
    word |= (isRunning() ? 1u : 0u) << 24;
    word |= (sequencerPanel.recording ? 1u : 0u) << 25;
    word |= (sequencerPanel.stepMode ? 1u : 0u) << 26;
    word |= (std::uint32_t) sequencerPanel.patternSelect << 27;
    word |= (sequencerPanel.setEndArmed ? 1u : 0u) << 29;
    word |= (std::uint32_t) sequencerPanel.page << 30;
    return word;
}

std::uint32_t Mother32Engine::viewWord1() const noexcept
{
    std::uint32_t word = (std::uint32_t) state.selected & 63u;
    word |= (std::uint32_t) (sequencerPanel.bank & 7) << 6;
    if (sequencerPanel.editStep >= 0)
    {
        const auto& s = sequencerPanel.pattern().steps[(size_t) sequencerPanel.editStep];
        word |= 1u << 9;                                   // an edit step exists
        word |= (std::uint32_t) s.note << 10;              // 7 bits
        word |= (std::uint32_t) (s.gateLength & 15) << 17; // 4 bits
        word |= (std::uint32_t) (s.ratchet & 7) << 21;     // 3 bits
        word |= (std::uint32_t) (s.glide ? 1 : 0) << 24;
        word |= (std::uint32_t) (s.accent ? 1 : 0) << 25;
        word |= (std::uint32_t) (s.rest ? 1 : 0) << 26;
    }
    word |= (std::uint32_t) (sequencerPanel.accentArmed ? 1 : 0) << 27;
    return word;
}
} // namespace omega::mother32
