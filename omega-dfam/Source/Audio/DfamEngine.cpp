#include "Audio/DfamEngine.h"

#include <Audio/ControlMaps.h>
#include <Audio/Saturation.h>

#include <algorithm>
#include <cmath>

namespace omega::dfam
{
namespace
{
constexpr int controlInterval = 8;     // envelope times are refreshed this often (samples)
constexpr float egFullScale = 8.0f;    // an envelope's output at its peak, in volts

float clamp01 (float v) noexcept { return std::clamp (v, 0.0f, 1.0f); }
} // namespace

PatchBay DfamEngine::makePatchBay()
{
    using K = JackKind;
    // Hidden outputs last: the clock the trigger is normalled to, the noise that feeds the mixer and
    // the filter's modulation, and the sequencer's velocity the VELOCITY input is normalled to.
    PatchBay layout (
        { { "vca", "VCA", K::audio }, { "vcaEg", "VCA EG", K::cv }, { "vcfEg", "VCF EG", K::cv }, { "vcoEg", "VCO EG", K::cv },
          { "vco1", "VCO 1", K::audio }, { "vco2", "VCO 2", K::audio }, { "trigger", "TRIGGER", K::gate },
          { "velocity", "VELOCITY", K::cv }, { "pitch", "PITCH", K::cv },
          { "clock", "CLOCK", K::clock, true }, { "noise", "NOISE", K::audio, true }, { "seqVelocity", "SEQ VELOCITY", K::cv, true } },
        { { "trigger", "TRIGGER", K::gate }, { "vcaCv", "VCA CV", K::cv }, { "velocity", "VELOCITY", K::cv },
          { "vcaDecay", "VCA DECAY", K::cv }, { "extAudio", "EXT AUDIO", K::audio }, { "vcfDecay", "VCF DECAY", K::cv },
          { "noiseLevel", "NOISE LEVEL", K::cv }, { "vcoDecay", "VCO DECAY", K::cv }, { "vcfMod", "VCF MOD", K::cv },
          { "vco1Cv", "VCO 1 CV", K::cv }, { "fmAmt", "1>2 FM AMT", K::cv }, { "vco2Cv", "VCO 2 CV", K::cv },
          { "tempo", "TEMPO", K::cv }, { "runStop", "RUN/STOP", K::gate }, { "advClock", "ADV/CLOCK", K::clock } });

    layout.setNormalSource (inTrigger, PatchBay::sourceOfOutput (outClock));
    layout.setNormalSource (inVelocity, PatchBay::sourceOfOutput (outSeqVelocity));
    layout.setNormalSource (inExtAudio, PatchBay::sourceOfOutput (outNoise));
    layout.setNormalSource (inVcfMod, PatchBay::sourceOfOutput (outNoise));
    return layout;
}

DfamEngine::DfamEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    noise.setSeed (0x1234abcdu);
}

void DfamEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    noise.prepare (sampleRate);
    smoothedKnobs.prepare (sampleRate, settings.knobs);
    osc1.prepare (sampleRate);
    osc2.prepare (sampleRate);
    filter.prepare (sampleRate);
    vcaInput.prepare (sampleRate);
    for (auto* fade : { &vco1Square, &vco2Square, &highPass })
        fade->prepare (sampleRate);
    for (auto* eg : { &vcoEg, &vcfEg, &vcaEg })
    {
        eg->prepare (sampleRate);
        eg->setAttackSeconds (0.001);
    }
    clock.prepare (sampleRate);
    clockEdge.reset();
    triggerEdge.reset();
    runEdge.reset();
    bay.clear();
    resetSequence();
    stepPitch = 0.0f;
    stepVelocity = 0.0f;
    controlCounter = 0;
}

void DfamEngine::setSettings (const Settings& s)
{
    if (s.run && ! settings.run)
        clock.relock(); // following the host, it joins on the song's step
    settings = s;
    smoothedKnobs.setTargets (settings.knobs);
    clock.setHostSync (s.hostSync, (double) s.hostPulsesPerQuarter);
    for (auto* envelope : { &vcoEg, &vcfEg, &vcaEg })
        envelope->setRounded (s.smooth);
}

void DfamEngine::press (Button button)
{
    if (button == Button::advance)
        pendingAdvance = true;
    else
        pendingTrigger = true;
}

void DfamEngine::noteOn (int midiNote) noexcept
{
    transpose = (float) (midiNote - 60) / 12.0f;
    pendingTrigger = true;
}

void DfamEngine::startEnvelopes (float velocity01) noexcept
{
    if (velocity01 <= 0.002f)
        return; // the lowest velocity is silent: the hit is skipped
    velocityScale = 1.0f + 0.3f * velocity01;
    updateControlRate();
    vcoEg.trigger (velocity01);
    vcfEg.trigger (velocity01);
    vcaEg.trigger (velocity01);
}

// Envelope times follow their knobs and CV jacks; the CV scales the time by 2 per 2 volts.
void DfamEngine::updateControlRate() noexcept
{
    const auto& k = settings.knobs;
    const auto time = [&] (int knob, int input, double cap)
    {
        const double seconds = (double) k[(size_t) knob] * std::exp2 ((double) bay.read (input) * 0.5);
        return std::clamp (seconds * (double) velocityScale, 0.001, cap);
    };
    vcoEg.setDecaySeconds (time (vcoDecay, inVcoDecay, 20.0));
    vcfEg.setDecaySeconds (time (vcfDecay, inVcfDecay, 20.0));
    vcaEg.setDecaySeconds (time (vcaDecay, inVcaDecay, 20.0));
    vcaEg.setAttackSeconds (settings.slowVcaAttack ? 0.1 : 0.001);
}

float DfamEngine::tick() noexcept
{
    const auto& k = smoothedKnobs.next();

    // --- The clock and the transport ---
    const bool externalClock = bay.isCabled (inAdvClock);
    if (bay.isCabled (inRunStop))
    {
        runEdge.process (bay.read (inRunStop));
        running = runEdge.isHigh();
    }
    else
        running = settings.run && ! clock.isMidiStopped();

    if (running && ! wasRunning)
        resetSequence(); // starting from stopped always begins on step 1
    wasRunning = running;

    float clockVolts;
    if (externalClock)
        clockVolts = bay.read (inAdvClock);
    else
    {
        const double rate = (double) k[tempo] * std::exp2 ((double) bay.read (inTempo));
        clock.setInternalRateHz (rate);
        const float generated = clock.next();
        clockVolts = running ? generated : 0.0f;
    }
    bay.write (outClock, clockVolts);

    // --- Timeline lock: after a transport start, loop or jump, sit on the step the host position implies ---
    std::int64_t lastPulse = 0;
    if (clock.takeTimelineLock (lastPulse) && ! externalClock)
    {
        step = TimelineLock::wrap (lastPulse, numSteps);
        clockEdge.reset(); // a pulse already high at the new position still counts as this pulse
    }

    // --- The sequencer: a clock pulse (or the ADVANCE button) moves to the next step ---
    const bool advance = clockEdge.process (clockVolts) || pendingAdvance;
    if (advance)
    {
        step = (step + 1) % numSteps;
        manualTriggerSamples = pendingAdvance ? (int) (0.004 * sampleRate) : manualTriggerSamples;
    }
    if (pendingTrigger)
        manualTriggerSamples = (int) (0.004 * sampleRate);
    pendingAdvance = pendingTrigger = false;

    // Straight from the panel, not gliding: a hit takes its step's velocity at one instant.
    stepPitch = settings.knobs[(size_t) (pitch1 + step)];
    stepVelocity = settings.knobs[(size_t) (velocity1 + step)];
    bay.write (outPitch, stepPitch + transpose);
    bay.write (outVelocity, stepVelocity);
    bay.write (outSeqVelocity, stepVelocity);

    // --- Triggers: the TRIGGER jack (normalled to the clock) or a button press starts all three envelopes ---
    float triggerVolts = bay.read (inTrigger);
    if (manualTriggerSamples > 0)
    {
        --manualTriggerSamples;
        triggerVolts = std::max (triggerVolts, clockHighVolts);
    }
    if (triggerEdge.process (triggerVolts))
    {
        startEnvelopes (clamp01 (bay.read (inVelocity) / 5.0f));
        triggerOutSamples = (int) (0.001 * sampleRate);
    }
    bay.write (outTrigger, triggerOutSamples > 0 ? clockHighVolts : 0.0f);
    triggerOutSamples = std::max (0, triggerOutSamples - 1);

    if (++controlCounter >= controlInterval)
    {
        controlCounter = 0;
        updateControlRate();
    }

    const float vcoLevel = vcoEg.next(), vcfLevel = vcfEg.next(), vcaLevel = vcaEg.next();
    bay.write (outVcoEg, vcoLevel * egFullScale);
    bay.write (outVcfEg, vcfLevel * egFullScale);
    bay.write (outVcaEg, vcaLevel * egFullScale);

    // --- Noise and the oscillators ---
    const float white = noise.next();
    bay.write (outNoise, white * 5.0f);

    const bool seqToVco1 = settings.seqPitchMod == SeqPitchMod::both;
    const bool seqToVco2 = settings.seqPitchMod != SeqPitchMod::off;
    const double oct1 = (seqToVco1 ? stepPitch : 0.0f) + transpose + bay.read (inVco1Cv) + k[vco1EgAmt] * vcoEg.getLevel() * 5.0f;
    const double oct2 = (seqToVco2 ? stepPitch : 0.0f) + transpose + bay.read (inVco2Cv) + k[vco2EgAmt] * vcoEg.getLevel() * 5.0f;
    osc1.setFrequency ((double) k[vco1Freq] * std::exp2 (oct1));
    osc2.setFrequency ((double) k[vco2Freq] * std::exp2 (oct2));

    const double phaseBefore = osc1.getPhase();
    const float wave1 = osc1.nextBlend (Waveform::triangle, Waveform::pulse, vco1Square.next (settings.vco1Square));
    if (settings.hardSync && osc1.getPhase() < phaseBefore)
        osc2.syncReset();

    // Linear FM from oscillator 1: the amount knob and the jack add.
    const float fmIndex = clamp01 (k[fmAmt] + bay.read (inFmAmt) / 8.0f);
    const float wave2 = osc2.nextBlend (Waveform::triangle, Waveform::pulse, vco2Square.next (settings.vco2Square),
                                        fmIndex * fmIndex * 1.5f * wave1);
    bay.write (outVco1, wave1 * 5.0f);
    bay.write (outVco2, wave2 * 5.0f);

    // --- The mixer: it saturates warmly when the levels are high ---
    const float noiseGain = clamp01 (k[noiseLevel] + bay.read (inNoiseLevel) / 8.0f);
    const float external = bay.read (inExtAudio) / 5.0f;
    const float mixed = softClip (wave1 * k[vco1Level] + external * noiseGain + wave2 * k[vco2Level]);

    // --- The ladder filter: the VCF EG and the VCF MOD source (noise unless patched) move the cutoff ---
    const float modulation = bay.read (inVcfMod) / 5.0f;
    const double cutoffOctaves = (double) k[vcfEgAmt] * vcfLevel * 6.0 + (double) k[noiseVcfMod] * (double) modulation * 3.0;
    filter.setCutoff ((double) k[cutoff] * std::exp2 (cutoffOctaves));
    filter.setResonance (std::min (k[resonance] * 1.35f, 1.2f));
    const float lowPass = filter.process (mixed);
    const float filtered = lowPass + (filter.highPass() - lowPass) * highPass.next (settings.highPass);

    // --- The amplifier: the VCA EG (0 to 8 V) plus the VCA CV jack ---
    const float gain = std::clamp ((vcaLevel * egFullScale + bay.read (inVcaCv)) / egFullScale, 0.0f, 1.0f);
    const float voice = vcaInput.process (filtered) * gain;
    bay.write (outVca, voice * 5.0f);

    return softClip (voice * k[volume] * 2.8f);
}
} // namespace omega::dfam
