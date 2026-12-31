#include "Audio/LabyrinthEngine.h"

#include <Audio/Pitch.h>
#include <Audio/Saturation.h>
#include <Audio/Vca.h>

#include <algorithm>
#include <cmath>

namespace omega::labyrinth
{
namespace
{
constexpr float voltsPerUnit = 5.0f;     // a normalised +/-1 signal is +/-5 V on the jacks
constexpr float egFullScaleVolts = 8.0f; // an envelope at full level is +8 V
constexpr float egOctavesAtFullAmount = 4.0f;
constexpr float cutoffOctavesAtFullAmount = 5.0f;
constexpr float maxFoldGain = 15.0f;   // full FOLD drives the folder to its second fold and into saturation
constexpr float maxBias = 1.0f;
// Resonance stops short of self-oscillation: the original's is described as restrained, near but not at it.
constexpr float resonanceCeiling = 0.93f;
constexpr float filterHeadroom = 1.5f;  // saturation inside the filter, in signal units (1 is 5 V)
constexpr double driftCents = 3.0;
constexpr double triggerPulseSeconds = 0.003;
constexpr int midiPulsesPerQuarter = 24;
constexpr double midiClockTimeoutSeconds = 5.0;
} // namespace

PatchBay LabyrinthEngine::makePatchBay()
{
    using K = JackKind;
    // Order here must match the Output and Input enums.
    return PatchBay ({ { "vca", "VCA", K::audio },         { "modVco", "M VCO", K::audio },
                       { "noise", "NOISE", K::audio },     { "mixer", "MIXER", K::audio },
                       { "eg1", "EG1", K::cv },            { "eg2", "EG2", K::cv },
                       { "uMix12", "U MIX 1+2", K::audio },{ "seq1Cv", "SEQ1 CV", K::cv },
                       { "seq1Trig", "SEQ1 TRIG", K::gate },{ "seq2Cv", "SEQ2 CV", K::cv },
                       { "seq2Trig", "SEQ2 TRIG", K::gate },{ "clock", "CLOCK", K::clock },
                       { "ring", "RING MOD", K::audio, true },
                       { "triggerBus", "TRIGGER BUS", K::gate, true },
                       { "vcwFeed", "VCW FEED", K::audio, true },
                       { "vcfFeed", "VCF FEED", K::audio, true } },
                     { { "vco1VOct", "VCO 1V/OCT", K::cv },     { "modVcoSync", "M VCO SYNC", K::gate },
                       { "modVco1VOct", "M VCO 1V/OCT", K::cv },{ "blend", "BLEND", K::cv },
                       { "vcwIn", "VCW IN", K::audio },         { "fold", "FOLD", K::cv },
                       { "vcwVcaCv", "VCW VCA CV", K::cv },     { "vcfIn", "VCF IN", K::audio },
                       { "cutoff", "CUTOFF", K::cv },           { "vcfVcaCv", "VCF VCA CV", K::cv },
                       { "uMix1", "U MIX 1 (RING)", K::audio }, { "uMix2", "U MIX 2", K::audio },
                       { "eg2Trig", "EG2 TRIG", K::gate },      { "clock1", "CLOCK 1", K::clock },
                       { "bitFlip1", "BIT FLIP 1", K::gate },   { "clock2", "CLOCK 2", K::clock },
                       { "bitFlip2", "BIT FLIP 2", K::gate },   { "trigger", "TRIGGER", K::gate },
                       { "reset", "RESET", K::gate } });
}

LabyrinthEngine::LabyrinthEngine()
    : bay (makePatchBay())
{
    // What each input reads while no cable is in it (design.md, "Normalling").
    const auto source = [] (Output o) { return PatchBay::sourceOfOutput (o); };
    bay.setNormalSource (inFold, source (outEg1));
    bay.setNormalSource (inCutoff, source (outEg1));
    bay.setNormalSource (inVcwVcaCv, source (outEg2));
    bay.setNormalSource (inVcfVcaCv, source (outEg2));
    bay.setNormalSource (inUMix1, source (outRing));
    bay.setNormalSource (inVcwIn, source (outVcwFeed));
    bay.setNormalSource (inVcfIn, source (outVcfFeed));
    bay.setNormalSource (inClock1, source (outClock));
    bay.setNormalFromInput (inClock2, inClock1);
    bay.setNormalSource (inTrigger, source (outTriggerBus));
    bay.setNormalFromInput (inEg2Trig, inTrigger);

    setSettings (Settings());
}

void LabyrinthEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    vco.prepare (sampleRate);
    modVco.prepare (sampleRate);
    noise.prepare (sampleRate);
    noise.setSeed (0x1234ABCDu);
    eg1.prepare (sampleRate);
    eg2.prepare (sampleRate);
    foldSteps.prepare (sampleRate);
    filter.prepare (sampleRate);
    filter.setSaturation (filterHeadroom);
    folder.reset();
    vcwVcaInput.prepare (sampleRate);
    vcfVcaInput.prepare (sampleRate);
    orderFade.prepare (sampleRate);
    justPrepared = true;
    vcoDrift.prepare (sampleRate, 0x51A7E5u);
    modVcoDrift.prepare (sampleRate, 0x0C7A11u);
    vcoDrift.setDepthCents (driftCents);
    modVcoDrift.setDepthCents (driftCents);
    internalClock.prepare (sampleRate);
    smoothed.prepare (sampleRate, settings.knobs);
    internalClock.setRateHz ((double) settings.knobs[tempo]);

    pulseLength = std::max (1, (int) (triggerPulseSeconds * sampleRate));
    midiPulseSamples = 0;
    midiClockActive = false;
    midiStopped = false;
    midiPulseCount = 0;
    samplesSinceMidiPulse = 0;
    midiClockVolts = 0.0f;
    triggerSamplesLeft = { 0, 0 };
    flipPending = { false, false };
    for (auto& edge : clockEdge) edge.reset();
    for (auto& edge : flipEdge) edge.reset();
    triggerEdge.reset();
    eg2Edge.reset();
    syncEdge.reset();
    resetEdge.reset();
    bay.clear();
}

void LabyrinthEngine::setSettings (const Settings& newSettings)
{
    if (newSettings.run && ! settings.run)
    {
        timeline.relock(); // following the host, it joins on the song's step
        midiStopped = false;
    }
    // BIT FLIP pressed: at once while stopped, else on the next step, even when it has been let go by then.
    for (int k = 0; k < numSequencers; ++k)
        if (newSettings.bitFlipHeld[(size_t) k] && ! settings.bitFlipHeld[(size_t) k])
        {
            if (isRunning())
                flipPending[(size_t) k] = true;
            else
                sequencers.flipNow (k);
        }
    settings = newSettings;
    smoothed.setTargets (settings.knobs);
    eg1.setRounded (settings.smooth);
    eg2.setRounded (settings.smooth);
    foldSteps.setOn (settings.smooth);

    internalClock.setRateHz ((double) settings.knobs[tempo]);
    hostClock.setPulsesPerQuarter ((double) settings.hostPulsesPerQuarter);
    quantizer.setScale ((Scale) std::clamp (settings.scale, 0, (int) Scale::count - 1));
    sequencers.setChained (settings.chained);
}

void LabyrinthEngine::press (Button button) noexcept
{
    switch (button)
    {
        case Button::length1:      sequencers.shortenLength (0); break;
        case Button::length2:      sequencers.shortenLength (1); break;
        case Button::bitShift1:    sequencers.rotate (0); break;
        case Button::bitShift2:
            if (sequencers.isChained())
                sequencers.offsetSecondPlayHead(); // chained, BIT SHIFT 2 moves SEQ2's play head
            else
                sequencers.rotate (1);
            break;
        case Button::reset:        sequencers.resetPlayHeads(); break;
        case Button::advance:      if (! isRunning()) sequencers.advance(); break;
        case Button::bufferSave:   sequencers.saveBuffer(); break;
        case Button::bufferRecall: sequencers.recallBuffer(); break;
        case Button::clear:        sequencers.clear(); break;
        case Button::writeHead1:   sequencers.shiftWriteHead (0); break;
        case Button::writeHead2:   sequencers.shiftWriteHead (1); break;
    }
}

void LabyrinthEngine::noteOn (int midiNote) noexcept
{
    quantizer.setRootSemitones ((float) (midiNote - 60));
    if (! isRunning())
        midiPulseSamples = pulseLength;
}

void LabyrinthEngine::midiClockPulse() noexcept
{
    if (! midiClockActive)
        midiStopped = false; // it comes back after a silence: it plays without a start
    midiClockActive = true;
    samplesSinceMidiPulse = 0;

    // One sequencer step every 24 / steps-per-beat pulses; the step's clock is high for its first half.
    const int pulsesPerStep = std::max (1, midiPulsesPerQuarter / std::max (1, settings.hostPulsesPerQuarter));
    midiClockVolts = (midiPulseCount % pulsesPerStep) < std::max (1, pulsesPerStep / 2) ? clockHighVolts : 0.0f;
    ++midiPulseCount;
}

void LabyrinthEngine::midiStart() noexcept
{
    midiPulseCount = 0;
    midiStopped = false;
    sequencers.resetPlayHeads();
}

void LabyrinthEngine::midiContinue() noexcept { midiStopped = false; }
void LabyrinthEngine::midiStop() noexcept { midiStopped = true; }

void LabyrinthEngine::setHostTransport (double quarterNotePosition, double beatsPerMinute, bool playing) noexcept
{
    timeline.observe (quarterNotePosition, beatsPerMinute, playing, settings.hostSync && ! midiClockActive,
                      (double) settings.hostPulsesPerQuarter, hostPpq);
    hostPpq = quarterNotePosition;
    hostPpqPerSample = beatsPerMinute / 60.0 / sampleRate;
    hostPlaying = playing;
    if (playing && ! midiClockActive)
        midiStopped = false; // the sender is gone and the song plays
}

float LabyrinthEngine::sequencerCv (int k) const noexcept
{
    const float range = smoothed[(size_t) (k == 0 ? seq1CvRange : seq2CvRange)];
    float volts = heldVolts[(size_t) k];
    if (settings.unipolarCv)
        volts = (volts + voltsPerUnit) * 0.5f; // -5..+5 becomes 0..+5
    return quantizer.process (volts * range);
}

void LabyrinthEngine::stepSequencer (int k) noexcept
{
    const auto index = (size_t) k;
    const bool flip = flipPending[index] || settings.bitFlipHeld[index] || flipEdge[index].isHigh();
    flipPending[index] = false;

    const float corruptAmount = smoothed[(size_t) (k == 0 ? corrupt1 : corrupt2)];
    const auto step = sequencers.tick (k, corruptAmount, flip);

    if (step.trigger)
    {
        heldVolts[index] = step.volts; // a silent step leaves the CV where it was
        triggerSamplesLeft[index] = pulseLength;
    }
}

float LabyrinthEngine::tick() noexcept
{
    smoothed.next();

    // --- Clock: free-running TEMPO, or the host's musical position.
    float clockVolts = 0.0f;
    if (midiClockActive)
    {
        clockVolts = midiClockVolts;
        if (++samplesSinceMidiPulse > (int) (midiClockTimeoutSeconds * sampleRate))
        {
            midiClockActive = false; // the clock went quiet: back to the host or internal clock
            midiClockVolts = 0.0f;      // a stop still holds, or it would go on at its own tempo
        }
    }
    else if (settings.hostSync)
    {
        clockVolts = hostClock.at (hostPpq, hostPlaying);
        if (hostPlaying)
            hostPpq += hostPpqPerSample;
    }
    else
    {
        clockVolts = internalClock.next();
    }
    bay.write (outClock, clockVolts);

    // --- Sequencers: each steps on its own clock jack; bit flips and reset come in on their jacks.
    if (resetEdge.process (bay.read (inReset)))
    {
        sequencers.resetPlayHeads();
        if (settings.resetRecallsBuffer)
            sequencers.recallBuffer();
    }

    for (int k = 0; k < numSequencers; ++k)
        if (flipEdge[(size_t) k].process (bay.read (k == 0 ? inBitFlip1 : inBitFlip2)))
            flipPending[(size_t) k] = true;

    // --- Timeline lock: after a transport start, loop or jump, each sequencer clocked by the host
    //     plays the step the host position implies. The bits keep whatever they have become. ---
    std::int64_t lastPulse = 0;
    if (timeline.take (lastPulse))
        for (int k = 0; k < numSequencers; ++k)
        {
            const bool fromHost = ! bay.isCabled (inClock1) && (k == 0 || ! bay.isCabled (inClock2));
            if (! fromHost)
                continue;
            sequencers.placeOnPulse (k, lastPulse);
            clockEdge[(size_t) k].reset(); // a pulse already high at the new position still counts as this pulse
        }

    for (int k = 0; k < numSequencers; ++k)
        if (clockEdge[(size_t) k].process (bay.read (k == 0 ? inClock1 : inClock2)) && isRunning())
            stepSequencer (k);

    for (int k = 0; k < numSequencers; ++k)
    {
        const auto index = (size_t) k;
        const bool pulsing = triggerSamplesLeft[index] > 0;
        if (pulsing)
            --triggerSamplesLeft[index];

        bay.write (k == 0 ? outSeq1Trig : outSeq2Trig, pulsing ? clockHighVolts : 0.0f);
        bay.write (k == 0 ? outSeq1Cv : outSeq2Cv, sequencerCv (k));
    }

    // --- Trigger bus: the TRIGGER button plus the two sequencers' triggers blended by EG TRIG MIX.
    const float mix = knob (egTrigMix);
    const float seq1Gain = std::min (1.0f, 2.0f * (1.0f - mix));
    const float seq2Gain = std::min (1.0f, 2.0f * mix);

    float bus = settings.triggerButton ? clockHighVolts : 0.0f;
    bus += seq1Gain * bay.readOutput (outSeq1Trig) + seq2Gain * bay.readOutput (outSeq2Trig);
    if (midiPulseSamples > 0)
    {
        --midiPulseSamples;
        bus += clockHighVolts;
    }
    bay.write (outTriggerBus, bus);

    // --- Envelopes: EG1 and EG2 follow the trigger jacks; EG2 may have its own cable.
    eg1.setDecaySeconds ((double) knob (eg1Decay));
    eg2.setDecaySeconds ((double) knob (eg2Decay));

    const float triggerVolts = bay.read (inTrigger);
    if (triggerEdge.process (triggerVolts))
        eg1.trigger (std::clamp (triggerVolts / 5.0f, 0.0f, 1.0f));

    const float eg2TriggerVolts = bay.read (inEg2Trig);
    if (eg2Edge.process (eg2TriggerVolts))
        eg2.trigger (std::clamp (eg2TriggerVolts / 5.0f, 0.0f, 1.0f));

    const float eg1Volts = eg1.next() * egFullScaleVolts;
    const float eg2Volts = eg2.next() * egFullScaleVolts;
    bay.write (outEg1, eg1Volts);
    bay.write (outEg2, eg2Volts);

    // --- Oscillators: pitch is the knob plus every pitch source, in octaves.
    const float seq1Cv = bay.readOutput (outSeq1Cv);
    const float seq2Cv = bay.readOutput (outSeq2Cv);

    if (syncEdge.process (bay.read (inModVcoSync)))
        modVco.syncReset();

    // Analogue tuning drift: each oscillator wanders a few cents on its own, so the two beat slowly.
    // Both always advance, so switching drift on or off never jumps them to a different point.
    const float vcoWander = vcoDrift.next(), modWander = modVcoDrift.next();
    const double driftOn = settings.drift ? 1.0 : 0.0;

    const double modOctaves = (double) bay.read (inModVco1VOct) + driftOn * modWander
                              + knob (modVcoSeq2Amt) * seq2Cv
                              + knob (modVcoEg1Amt) * eg1Volts / egFullScaleVolts * egOctavesAtFullAmount;
    modVco.setFrequency (frequencyFromOctaves ((double) knob (modVcoFreq), modOctaves));
    const float mod = modVco.next (Waveform::triangle);
    bay.write (outModVco, mod * voltsPerUnit);

    const double vcoOctaves = (double) bay.read (inVco1VOct) + driftOn * vcoWander
                              + knob (vcoSeq1Amt) * seq1Cv
                              + knob (vcoEg1Amt) * eg1Volts / egFullScaleVolts * egOctavesAtFullAmount;
    vco.setFrequency (frequencyFromOctaves ((double) knob (vcoFreq), vcoOctaves));

    // MOD VCO frequency-modulates the VCO as phase modulation, so the VCO's pitch centre never drifts.
    const float fm = knob (modVcoFmAmt);
    const float sine = vco.next (Waveform::sine, fm * fm * 1.5f * mod);

    const float ring = sine * mod;
    bay.write (outRing, ring * voltsPerUnit);

    noise.setTone (knob (noiseTone));
    const float white = noise.next();
    bay.write (outNoise, white * voltsPerUnit);

    // --- Mixer: clean up to halfway, saturating above (each knob's top half is gain).
    const auto channel = [] (float signal, float level) { return softClip (signal * level * 2.0f); };
    const float mix4 = softClip (0.7f * (channel (sine, knob (vcoLvl)) + channel (ring, knob (ringModLvl))
                                         + channel (mod, knob (modVcoLvl)) + channel (white, knob (noiseLvl))));
    bay.write (outMixer, mix4 * voltsPerUnit);

    // --- The two paths. Each stage writes what the ORDER switch feeds it, then reads its input jack.
    const auto runFolder = [&] (float feed)
    {
        bay.write (outVcwFeed, feed * voltsPerUnit);
        const float input = bay.read (inVcwIn) / voltsPerUnit;

        const float amount = knob (vcwFold)
                             + knob (vcwEg1Amt) * bay.read (inFold) / egFullScaleVolts
                             + knob (vcwSeq1Amt) * foldSteps.process (seq1Cv) / voltsPerUnit;
        folder.setGain (1.0f + maxFoldGain * std::clamp (amount, 0.0f, 1.0f));
        folder.setBias (knob (vcwBias) * maxBias);
        return folder.process (input);
    };

    const auto runFilter = [&] (float feed)
    {
        bay.write (outVcfFeed, feed * voltsPerUnit);
        const float input = bay.read (inVcfIn) / voltsPerUnit;

        const double octaves = (double) (knob (vcfEg1Amt) * bay.read (inCutoff) / egFullScaleVolts) * cutoffOctavesAtFullAmount
                               + (double) (knob (vcfSeq2Amt) * seq2Cv);
        filter.setCutoff (frequencyFromOctaves ((double) knob (vcfCutoff), octaves));
        filter.setResonance (knob (resonance) * resonanceCeiling);
        const auto out = filter.process (input);
        return out.low + (out.band - out.low) * knob (filterMode);
    };

    const float orderLevel = orderFade.next (justPrepared || settings.order == orderInUse);
    if (justPrepared || orderFade.isOff())
        orderInUse = settings.order;
    justPrepared = false;

    float vcwPath = 0.0f, vcfPath = 0.0f;
    switch (orderInUse)
    {
        case Order::parallel:
            vcwPath = runFolder (mix4);
            vcfPath = runFilter (mix4);
            break;
        case Order::vcwToVcf:
            vcwPath = runFolder (mix4);
            vcfPath = runFilter (vcwPath);
            break;
        case Order::vcfToVcw:
            vcfPath = runFilter (mix4);
            vcwPath = runFolder (vcfPath);
            break;
    }

    // --- Output: each path's VCA, the blend between them, then volume.
    const float vcwOut = vca (vcwVcaInput.process (vcwPath), bay.read (inVcwVcaCv));
    const float vcfOut = vca (vcfVcaInput.process (vcfPath), bay.read (inVcfVcaCv));
    const float blendAmount = std::clamp (knob (blend) + bay.read (inBlend) / (2.0f * voltsPerUnit), 0.0f, 1.0f);
    const float out = softClip ((vcwOut * (1.0f - blendAmount) + vcfOut * blendAmount) * knob (volume) * 2.0f) * orderLevel;
    bay.write (outVca, out * voltsPerUnit);

    // --- Utility mixer: not connected to anything inside, only to the jacks.
    bay.write (outUMix12, knob (uMix1Lvl) * bay.read (inUMix1) + bay.read (inUMix2));

    return out;
}
} // namespace omega::labyrinth
