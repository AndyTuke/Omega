#include "Audio/GrindEngine.h"

#include <Audio/ControlMaps.h>
#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace omega::grind
{
namespace
{
constexpr float envelopeVolts = 8.0f, zeroVoltNote = 36.0f;
constexpr int controlInterval = 8;
float held01 (float v) noexcept { return std::clamp (v, 0.0f, 1.0f); }
float blend (float a, float b, float share) noexcept { return a + (b - a) * share; }
} // namespace

PatchBay GrindEngine::makePatchBay()
{
    using K = JackKind;
    PatchBay layout (
        { { "vcMix", "VC MIX", K::cv }, { "lfoTri", "LFO TRI", K::cv }, { "osc1", "OSC OUT 1", K::audio }, { "osc2", "OSC OUT 2", K::audio },
          { "env", "ENV", K::cv }, { "vca", "VCA / LINE", K::audio }, { "phones", "PHONES", K::audio }, { "lfoSq", "LFO SQU", K::cv },
          { "noise", "NOISE", K::audio }, { "assign", "ASSIGN", K::cv }, { "kb", "KB CV", K::cv }, { "gate", "GATE", K::gate }, { "vcf", "VCF", K::audio } },
        { { "timbre", "OSC TIMBRE", K::cv }, { "harmonics", "OSC HAR", K::cv }, { "fm", "OSC FM", K::cv }, { "morph", "OSC MORPH", K::cv },
          { "vcfIn", "VCF IN", K::audio }, { "cutoff", "VCF CUTOFF", K::cv }, { "resonance", "VCF RES", K::cv }, { "mix1", "MIX 1", K::cv },
          { "mix2", "MIX 2", K::cv }, { "mixControl", "VC MIX", K::cv }, { "model", "OSC MODEL", K::cv }, { "vOct", "OSC V/OCT", K::cv },
          { "level", "OSC LEVEL", K::cv }, { "trig", "OSC TRIG", K::gate }, { "tempo", "TEMPO", K::clock }, { "play", "PLAY / STOP", K::gate },
          { "reset", "RESET", K::gate }, { "hold", "HOLD", K::gate }, { "envGate", "ENV GATE", K::gate }, { "vcaCv", "VCA CV", K::cv }, { "lfoRate", "LFO RATE", K::cv } });
    const auto source = [] (int output) { return PatchBay::sourceOfOutput (output); };
    layout.setNormalSource (inFilter, source (outOsc1));
    layout.setNormalSource (inVOct, source (outKb));
    layout.setNormalSource (inEnvGate, source (outGate));
    layout.setNormalSource (inVca, source (outEnv));
    layout.setNormalSource (inMix2, PatchBay::fiveVoltSource); // with nothing plugged in, VC MIX goes from 0 to 5 V
    return layout;
}

GrindEngine::GrindEngine() : bay (makePatchBay()), patterns (makeFactoryPatterns())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    for (size_t i = 0; i < settings.choices.size(); ++i)
        settings.choices[i] = choiceSpecs[i].initially;
}

void GrindEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    oscillator.prepare (sampleRate);
    noise.prepare (sampleRate);
    filter.prepare (sampleRate);
    vcaInput.prepare (sampleRate);
    envelope.prepare (sampleRate);
    for (auto* fade : { &highPass, &squareLfo, &filterFromEnvelope, &filterUpwards, &gateMode, &alwaysOn })
        fade->prepare (sampleRate);
    clock.prepare (sampleRate);
    head.prepare (sampleRate);
    arpHead.prepare (sampleRate);
    for (auto* edge : { &clockEdge, &tempoEdge, &playEdge, &resetEdge, &trigEdge })
        edge->reset();
    bay.clear();
    const auto share = [this] (double seconds) { return (float) (1.0 - std::exp (-1.0 / (seconds * sampleRate))); };
    accentRise = share (0.001);
    vactrolRise = share (0.003);
    accentFall = share (0.015);
    slowShare = share (0.005);
    pitch = pitchTarget = accent = bend = vactrol = gateLow1 = gateLow2 = 0.0f;
    gateOpens = 0.001f;
    glides = gateWas = false;
    controlCounter = 0;
    lfoPhase = 0.0;
    keysWere = settings.keys; // a key already down is not a new one
    allNotesOff();
    resetSequence();
}

void GrindEngine::setSettings (const Settings& s)
{
    const bool otherKeys = s.choices[stepMode] != settings.choices[stepMode], otherPattern = s.pattern != patterns.selected;
    const int arpWas = choice (arpMode);
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
    clock.setHostSync (s.hostSync, (double) s.hostPulsesPerQuarter);
    if (otherPattern)
        patterns.selected = std::clamp (s.pattern, 0, NotePatternMemory::count - 1); // it plays on from the step it is at
    if (otherKeys || otherPattern)
        sequencerPanel.leaveStep();
    if (choice (arpMode) != arpWas && choice (arpMode) != arpHold)
    {
        arpKeys = choice (arpMode) == arpOn ? keys : HeldKeys();
        if (arpKeys.size() == 0)
            arpHead.silence();
    }

    const auto went = settings.keys & ~keysWere, left = keysWere & ~settings.keys;
    keysWere = settings.keys;
    for (int k = 0; k < numKeys; ++k)
    {
        if ((left >> k & 1u) != 0 && keyNotes[(size_t) k] > 0)
            noteOff (std::exchange (keyNotes[(size_t) k], 0));
        if ((went >> k & 1u) == 0)
            continue;
        const int note = 12 * (choice (octave) + 1) + k;
        sequencerPanel.running = isRunning();
        if (sequencerPanel.keyDown (k, settings.shift, choice (stepMode) != 0))
            ++edits;
        else
        {
            keyNotes[(size_t) k] = note;
            noteOn (note, 100);
        }
    }
}

void GrindEngine::setMemory (const NotePatternMemory& incoming) noexcept
{
    patterns = incoming;
    patterns.makeSafe();
    patterns.selected = settings.pattern;
    sequencerPanel.leaveStep();
    ++edits;
}

void GrindEngine::start() noexcept
{
    if (! running)
        head.forgetInterval();
    running = true;
}

void GrindEngine::setRunning (bool on, bool transport) noexcept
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

void GrindEngine::resetSequence() noexcept
{
    head.reset (pattern().length);
    tempoCount = 0;
    secondPulseIn = -1;
}

void GrindEngine::press (PanelButton button)
{
    sequencerPanel.running = isRunning();
    const auto action = sequencerPanel.press (button, settings.shift, choice (stepMode) != 0);
    if (action.toggleRun)
        setRunning (! isRunning(), transportPlays);
    if (action.reset)
        resetSequence();
    ++edits;
}

void GrindEngine::noteOn (int midiNote, int velocity) noexcept
{
    midiNote = std::clamp (midiNote, 0, 127);
    midiValues[midiVelocity] = (float) velocity / 127.0f;
    sequencerPanel.running = isRunning();
    const bool written = sequencerPanel.writeNote (midiNote, choice (stepMode) != 0, head.place()); // it is heard as well
    if (written)
        ++edits;
    const bool first = keys.size() == 0;
    keys.press (midiNote);
    if (choice (arpMode) != arpOff && ! written)
    {
        if (first)
            arpKeys.clear(); // a new hand of keys replaces what HOLD kept
        if (arpKeys.size() == 0)
        {
            arpeggiator.restart();
            arpHead.reset();
            arpHead.forgetInterval();
            if (! isRunning())
            {
                clock.restartInternal(); // the first note plays now
                clockEdge.reset();
            }
        }
        arpKeys.press (midiNote);
    }
    else if (isRunning() && ! written)
        transposed = std::clamp (midiNote - 60, -24, 24); // played over a sequence, a key transposes it
    else
    {
        playNote (midiNote, ! first);
        liveGate = true;
        gateWas = false; // a percussion sound is struck by every key, held ones or not
    }
}

void GrindEngine::noteOff (int midiNote) noexcept
{
    keys.release (std::clamp (midiNote, 0, 127));
    if (choice (arpMode) == arpOn)
    {
        arpKeys.release (std::clamp (midiNote, 0, 127));
        if (arpKeys.size() == 0)
            arpHead.silence();
    }
    if (keys.size() == 0)
    {
        liveGate = false;
        transposed = 0;
    }
    else if (liveGate && ! isRunning())
        playNote (keys.last(), true);
}

void GrindEngine::allNotesOff() noexcept
{
    keys.clear();
    arpKeys.clear();
    arpHead.silence();
    keyNotes.fill (0);
    liveGate = false;
    transposed = 0;
}

void GrindEngine::playNote (int note, bool glided) noexcept
{
    pitchTarget = ((float) note - zeroVoltNote) / 12.0f;
    glides = glided;
}

void GrindEngine::beginStep() noexcept
{
    randomVolts = random.nextUnit() * 5.0f;
    if (! head.step().rest && ! arpeggiates())
        playNote (head.step().note + transposed, head.step().glide != 0);
}

void GrindEngine::beginArpeggio() noexcept
{
    playNote (arpHead.step().note, false);
}

// The clock's next step, for the sequencer, the arpeggiator or both.
void GrindEngine::clockPulse() noexcept
{
    const float swung = settings.knobs[swing];
    if (isRunning() && head.pulse (pattern(), settings.holdKey || bay.read (inHold) > 2.5f, swung, choice (reverse) != 0))
        beginStep();
    if (! arpeggiates())
        return;
    using Order = Arpeggiator::Order;
    struct Way { Order order; int octaves, below; };
    static constexpr Way ways[8] { { Order::up, 1, 0 }, { Order::down, 1, 0 }, { Order::downUp, 1, 0 }, { Order::random, 1, 0 },
                                   { Order::up, 2, 0 }, { Order::down, 2, 0 }, { Order::up, 2, 1 }, { Order::down, 2, 1 } };
    const auto& way = ways[choice (arpOrder)];
    const int note = arpeggiator.next (arpKeys, way.order, way.octaves, way.below, &random);
    arpPattern.length = 2; // so that swing has an even and an odd step
    for (size_t i = 0; i < 2; ++i)
        arpPattern.steps[i].note = (std::uint8_t) note;
    if (arpHead.pulse (arpPattern, false, swung))
        beginArpeggio();
}

// The TEMPO socket as a clock: true when a step is due.
bool GrindEngine::tempoPulse (float volts) noexcept
{
    static constexpr int perStep[] { 1, 1, 6, 12 };
    ++sinceTempo;
    bool due = false;
    if (secondPulseIn >= 0 && --secondPulseIn < 0)
        due = true;
    if (tempoEdge.process (volts))
    {
        const int type = std::min (choice (tempoInput), (int) tempo48);
        due = due || tempoCount == 0;
        tempoCount = (tempoCount + 1) % perStep[type];
        if (type == tempo2 && sinceTempo < (int) (2.0 * sampleRate)) // two pulses a beat are four steps: one half way to the next
            secondPulseIn = sinceTempo / 2;
        sinceTempo = 0;
    }
    return due;
}

// The model the panel chose, moved within its bank by the MODEL socket: at each trigger if there is one, always if not.
int GrindEngine::pickModel() noexcept
{
    const int chosen = choice (Choice::model);
    if (! bay.isCabled (inModel))
        return chosen;
    const int bank = chosen / modelsPerBank, count = modelsIn (bank);
    const float place = (float) (chosen % modelsPerBank) + bay.read (inModel) / 5.0f * (float) (count - 1);
    if (modelNow / modelsPerBank == bank && std::fabs (place - (float) (modelNow % modelsPerBank)) < 0.6f) // no fluttering at an edge
        return modelNow;
    return bank * modelsPerBank + std::clamp ((int) std::lround (place), 0, count - 1);
}

float GrindEngine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();

    // --- Transport sockets
    if (playEdge.process (bay.read (inPlay)))
        setRunning (! isRunning(), transportPlays);
    if (resetEdge.process (bay.read (inReset)))
        resetSequence();

    // --- The clock: pulses in TEMPO, or the song, MIDI clock or the TEMPO knob
    const bool cabledTempo = bay.isCabled (inTempo), outside = cabledTempo && choice (tempoInput) != tempoCv && ! clock.isMidiClockActive();
    clock.setInternalRateHz ((double) k[tempo] * (cabledTempo && ! outside ? std::exp2 ((double) bay.read (inTempo)) : 1.0) / 15.0); // sixteenths
    const float generated = clock.next();
    std::int64_t lastPulse = 0;
    if (clock.takeTimelineLock (lastPulse) && ! outside)
    {
        head.sitOn (lastPulse, pattern().length, choice (reverse) != 0);
        clockEdge.reset();
    }
    bool clockHigh;
    if (outside)
    {
        if (tempoPulse (bay.read (inTempo)))
            clockPulse();
        clockHigh = head.progress() < 0.5;
    }
    else
    {
        clockHigh = generated > 2.5f;
        if (clockEdge.process (generated))
            clockPulse();
    }
    if (head.next (pattern()))
        beginStep();
    if (arpHead.next (arpPattern) && arpeggiates())
        beginArpeggio();

    // --- Gate and accent: the sequencer, the arpeggiator or a key
    const bool arps = arpeggiates(), fromSequencer = isRunning() && ! arps && choice (mute) == 0 && head.gate();
    const bool gate = fromSequencer || liveGate || (arps && arpHead.gate());
    const bool accented = (fromSequencer && head.step().accent != 0) || (! fromSequencer && gate && midiValues[midiVelocity] > 0.8f);
    accent += ((accented ? 1.0f : 0.0f) - accent) * (accented ? accentRise : accentFall);
    bay.write (outGate, gate ? 5.0f : 0.0f);

    // --- Every few samples: what the slower controls come to
    if (controlCounter-- <= 0)
    {
        controlCounter = controlInterval - 1;
        envelope.setTimes ((double) k[attack], (double) k[decay], (double) k[decay]);
        envelope.setSustain (k[sustain]);
        const double seconds = k[glide] <= 0.0025f ? 0.0 : (double) k[glide];
        glideShare = seconds <= 0.0 ? 1.0f : (float) (1.0 - std::exp (-1.0 / (0.3 * seconds * sampleRate)));
        // The low-pass gate's decay, eight times as fast or as slow; and its colour, from one that shuts out all brightness
        // as it falls to one that only gets quieter.
        vactrolFall = accentFall * std::exp2 (6.0f * (0.5f - k[gateDecay]));
        const double open = std::max (0.0, 1.0 - 2.0 * (1.0 - (double) vactrol) * (1.0 - (double) k[gateColour]));
        gateOpens = (float) (1.0 - std::exp (-6.2831853 * std::min (18000.0, 25.0 * std::exp2 (9.5 * open)) / sampleRate));
    }

    // --- The envelope, and pitch with its glide
    envelope.setGate (bay.read (inEnvGate) > 2.5f);
    const float env = envelope.next();
    bay.write (outEnv, env * envelopeVolts);
    pitch = glides ? pitch + glideShare * (pitchTarget - pitch) : pitchTarget;
    bay.write (outKb, pitch);

    // --- LFO and noise
    lfoPhase += std::min (std::exp2 ((double) bay.read (inLfoRate)) * (double) k[lfoRate], 2000.0) / sampleRate;
    lfoPhase -= std::floor (lfoPhase);
    const float triangle = (float) (1.0 - 4.0 * std::fabs (lfoPhase - 0.5)), square = lfoPhase < 0.5 ? 1.0f : -1.0f;
    bay.write (outLfoTri, triangle * 5.0f);
    bay.write (outLfoSquare, square * 5.0f);
    bay.write (outNoise, noise.next() * 5.0f);
    const float lfo = blend (triangle, square, squareLfo.next (choice (lfoShape) == 0));

    // --- The oscillator
    bend += slowShare * (midiValues[midiBend] - bend);
    const bool pinged = bay.isCabled (inTrig);
    const bool struck = trigEdge.process (bay.read (inTrig));
    const bool strike = pinged ? trigEdge.isHigh() : gate;
    if (! pinged || struck)
        modelNow = pickModel();
    MacroOscillator::Controls c;
    c.model = modelNow;
    const float tuned = choice (range) == allOctaves ? 12.0f + 48.0f * (k[frequency] + 1.0f) : 12.0f * (float) (choice (range) + 1) + 7.0f * k[frequency];
    c.note = tuned + 12.0f * bay.read (inVOct) + 2.0f * bend + 12.0f * k[oscMod] * k[oscMod] * lfo;
    c.harmonics = held01 (k[harmonics] + bay.read (inHarmonics) / 5.0f);
    c.timbre = k[timbre];
    c.morph = k[morph];
    c.fmAmount = k[fmAmount];
    c.timbreAmount = k[timbreAmount];
    c.morphAmount = k[morphAmount];
    c.fmCabled = bay.isCabled (inFm);
    c.timbreCabled = bay.isCabled (inTimbre);
    c.morphCabled = bay.isCabled (inMorph);
    c.fm = 12.0f * bay.read (inFm);
    c.timbreCv = bay.read (inTimbre) / 5.0f;
    c.morphCv = bay.read (inMorph) / 5.0f;
    c.gate = strike && gateWas == strike;
    gateWas = strike;
    c.pinged = pinged;
    c.levelCabled = bay.isCabled (inLevel);
    c.level = held01 (bay.read (inLevel) / 5.0f);
    c.accent = 0.7f + 0.3f * accent;
    c.gateDecay = k[gateDecay];
    c.gateColour = k[gateColour];
    const auto made = oscillator.next (c);
    bay.write (outOsc1, made.one * 5.0f);
    bay.write (outOsc2, made.two * 5.0f);

    // --- The filter
    const float mover = blend (lfo, env, filterFromEnvelope.next (choice (filterSource) == 0)) * blend (-1.0f, 1.0f, filterUpwards.next (choice (filterPolarity) == 0));
    filter.setCutoff ((double) k[cutoff] * std::exp2 ((double) (bay.read (inCutoff) + 6.0f * k[filterMod] * mover + accent)));
    filter.setResonance (std::min (1.2f, 1.2f * (k[resonance] + bay.read (inResonance) / 5.0f)));
    const float low = filter.process (bay.read (inFilter) / 5.0f);
    const float filtered = blend (low, filter.highPass(), highPass.next (choice (filterMode) != 0));
    bay.write (outFilter, filtered * 5.0f);

    // --- The amplifier: the envelope, or a low-pass gate, whose light dies away more slowly than its lamp and takes the
    // brightness with it, or always open
    const float opened = held01 (bay.read (inVca) / envelopeVolts);
    vactrol += (opened - vactrol) * (opened > vactrol ? vactrolRise : vactrolFall * (0.15f + 0.85f * vactrol));
    const float in = vcaInput.process (filtered);
    gateLow1 += gateOpens * (in - gateLow1);
    gateLow2 += gateOpens * (gateLow1 - gateLow2);
    const float asGate = gateMode.next (choice (vcaMode) == vcaGate), on = alwaysOn.next (choice (vcaMode) == vcaOn);
    const float shaped = blend (in * opened, gateLow2 * vactrol, asGate);
    const float voice = blend (shaped, in, on) * (1.0f + 0.35f * accent);
    bay.write (outVca, voice * 5.0f);

    // --- The voltage-controlled mixer and the ASSIGN socket
    bay.write (outMix, blend (bay.read (inMix1), bay.read (inMix2), held01 (k[vcMix] + bay.read (inMixControl) / 5.0f)));
    bay.write (outAssign, assignedVolts (choice (assign), head, pattern().length, clockHigh && isRunning(), accented, randomVolts, midiValues, sampleRate));

    const float out = softClip (voice * k[volume] * 3.2f);
    bay.write (outPhones, out * 5.0f);
    return out;
}
} // namespace omega::grind
