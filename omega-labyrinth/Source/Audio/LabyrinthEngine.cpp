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
constexpr float maxFoldGain = 9.0f;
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
    for (int i = 0; i < numKnobs; ++i)
        smoothers[(size_t) i].snapTo (settings.knobs[(size_t) i]);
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
    filter.prepare (sampleRate);
    clock.prepare (sampleRate);
    for (int i = 0; i < numKnobs; ++i)
    {
        smoothers[(size_t) i].prepare (sampleRate, 0.005);
        smoothers[(size_t) i].snapTo (settings.knobs[(size_t) i]);
        smoothed[(size_t) i] = settings.knobs[(size_t) i];
    }
    midiPulseLength = (int) (0.002 * sampleRate);
    midiPulseSamples = 0;
    triggerEdge.reset();
    eg2Edge.reset();
    syncEdge.reset();
    bay.clear();
}

void LabyrinthEngine::setSettings (const Settings& newSettings)
{
    settings = newSettings;
    for (int i = 0; i < numKnobs; ++i)
        smoothers[(size_t) i].setTarget (settings.knobs[(size_t) i]);
    clock.setRateHz ((double) settings.knobs[autoRate]);
}

void LabyrinthEngine::noteOn (int midiNote) noexcept
{
    keyboardOctaves = (float) (midiNote - 60) / 12.0f;
    midiPulseSamples = midiPulseLength;
}

float LabyrinthEngine::tick() noexcept
{
    for (int i = 0; i < numKnobs; ++i)
        smoothed[(size_t) i] = smoothers[(size_t) i].next();

    // --- Clock and triggers: the trigger bus is the button, MIDI and (for now) the automatic clock.
    const float clockVolts = clock.next();
    bay.write (outClock, clockVolts);

    float bus = 0.0f;
    if (midiPulseSamples > 0)
    {
        --midiPulseSamples;
        bus = clockHighVolts;
    }
    if (settings.autoTrigger)
        bus = std::max (bus, clockVolts);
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

    const double modOctaves = (double) bay.read (inModVco1VOct)
                              + knob (modVcoSeq2Amt) * seq2Cv
                              + knob (modVcoEg1Amt) * eg1Volts / egFullScaleVolts * egOctavesAtFullAmount;
    modVco.setFrequency (frequencyFromOctaves ((double) knob (modVcoFreq), modOctaves));
    const float mod = modVco.next (Waveform::triangle);
    bay.write (outModVco, mod * voltsPerUnit);

    const double vcoOctaves = (double) bay.read (inVco1VOct) + keyboardOctaves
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
    const float mix = softClip (0.7f * (channel (sine, knob (vcoLvl)) + channel (ring, knob (ringModLvl))
                                        + channel (mod, knob (modVcoLvl)) + channel (white, knob (noiseLvl))));
    bay.write (outMixer, mix * voltsPerUnit);

    // --- The two paths. Each stage writes what the ORDER switch feeds it, then reads its input jack.
    const auto runFolder = [&] (float feed)
    {
        bay.write (outVcwFeed, feed * voltsPerUnit);
        const float input = bay.read (inVcwIn) / voltsPerUnit;

        const float amount = knob (vcwFold)
                             + knob (vcwEg1Amt) * bay.read (inFold) / egFullScaleVolts
                             + knob (vcwSeq1Amt) * seq1Cv / voltsPerUnit;
        folder.setGain (1.0f + maxFoldGain * std::clamp (amount, 0.0f, 1.0f));
        folder.setBias (knob (vcwBias) * 0.5f);
        return folder.process (input);
    };

    const auto runFilter = [&] (float feed)
    {
        bay.write (outVcfFeed, feed * voltsPerUnit);
        const float input = bay.read (inVcfIn) / voltsPerUnit;

        const double octaves = (double) (knob (vcfEg1Amt) * bay.read (inCutoff) / egFullScaleVolts) * cutoffOctavesAtFullAmount
                               + (double) (knob (vcfSeq2Amt) * seq2Cv);
        filter.setCutoff (frequencyFromOctaves ((double) knob (vcfCutoff), octaves));
        filter.setResonance (knob (resonance));
        const auto out = filter.process (input);
        return out.low + (out.band - out.low) * knob (filterMode);
    };

    float vcwPath = 0.0f, vcfPath = 0.0f;
    switch (settings.order)
    {
        case Order::parallel:
            vcwPath = runFolder (mix);
            vcfPath = runFilter (mix);
            break;
        case Order::vcwToVcf:
            vcwPath = runFolder (mix);
            vcfPath = runFilter (vcwPath);
            break;
        case Order::vcfToVcw:
            vcfPath = runFilter (mix);
            vcwPath = runFolder (vcfPath);
            break;
    }

    // --- Output: each path's VCA, the blend between them, then volume.
    const float vcwOut = vca (vcwPath, bay.read (inVcwVcaCv));
    const float vcfOut = vca (vcfPath, bay.read (inVcfVcaCv));
    const float blendAmount = std::clamp (knob (blend) + bay.read (inBlend) / (2.0f * voltsPerUnit), 0.0f, 1.0f);
    const float out = softClip ((vcwOut * (1.0f - blendAmount) + vcfOut * blendAmount) * knob (volume));
    bay.write (outVca, out * voltsPerUnit);

    // --- Utility mixer: not connected to anything inside, only to the jacks.
    bay.write (outUMix12, knob (uMix1Lvl) * bay.read (inUMix1) + bay.read (inUMix2));

    return out;
}
} // namespace omega::labyrinth
