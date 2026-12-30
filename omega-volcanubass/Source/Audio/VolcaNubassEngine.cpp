#include "Audio/VolcaNubassEngine.h"

#include <Audio/Pitch.h>
#include <Audio/Saturation.h>

namespace omega::volcanubass
{
namespace
{
constexpr int controlEvery = 8;            // samples between two looks at the slow things
constexpr float envelopeOctaves = 5.5f, lfoOctaves = 3.0f;
} // namespace

PatchBay VolcaNubassEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

VolcaNubassEngine::VolcaNubassEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    prepare (sampleRate);
}

void VolcaNubassEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    for (size_t i = 0; i < moved.size(); ++i)
    {
        moved[i].prepare (sampleRate, 0.003);
        moved[i].snapTo (settings.knobs[i]);
    }
    oscillator.prepare (sampleRate);
    sub.prepare (sampleRate);
    valve.prepare (sampleRate);
    subValve.prepare (sampleRate);
    drift.prepare (sampleRate / controlEvery, 0x6D1Au);
    drift.setDepthCents (4.0);
    shape.prepare (sampleRate);
    envelope.prepare (sampleRate);
    gateEnvelope.prepare (sampleRate);
    gateEnvelope.setTimes (0.0015, 0.01, 0.015);
    gateEnvelope.setSustain (1.0f);
    filter.prepare (sampleRate);
    overdrive.prepare (sampleRate);
    coupling.prepare (sampleRate);
    lfoCorner.prepare (sampleRate);
    accentNow.prepare (sampleRate, 0.002);
    accentNow.snapTo (0.0f);
    bay.clear();
    sequence.prepare (sampleRate);
    lines.reset();
    gate = sliding = slideNext = false;
    accentTarget = glow = 0.0f;
    lfoPhase = 0.0;
    untilControl = 0;
}

void VolcaNubassEngine::setSettings (const Settings& s) noexcept
{
    settings = s;
    settings.steps.shuffle = s.knobs[swing];
    knobs.setTargets (s.knobs);
    sequencer().selectPattern (s.sequence);
    sequence.setSettings (settings.steps);
}

// ---- Notes

void VolcaNubassEngine::begin (int, const StepNotePlayer::Event& e, bool byHand) noexcept
{
    const auto& hits = sequence.hits();
    const auto has = [&] (int row) { return ! byHand && hits.has (row); };
    played = e.note;
    target = e.note + (has (octaveRow) ? 12.0 : has (twoOctavesRow) ? 24.0 : 0.0);
    sliding = e.slides;
    if (! sliding)
        glide = target;
    accentTarget = has (fullAccentRow) ? 1.0f : has (halfAccentRow) ? 0.5f : 0.0f;
    gate = true;
    if (sliding)
        return;
    envelope.trigger();
    if (settings.lfoSync)
        lfoPhase = 0.0;
}

void VolcaNubassEngine::end (int, int note) noexcept { gate = gate && note != played; }

void VolcaNubassEngine::allNotesOff() noexcept
{
    lines.reset();
    gate = false;
}

// ---- Sound

float VolcaNubassEngine::tick() noexcept
{
    const auto& k = knobs.next();
    if (sequence.tick ((double) k[tempo], bay.isCabled (inSync), bay.read (inSync)))
    {
        lines.step (settings.steps.recording, [] (int) { return true; });
        slide = slideSeconds[slideNext ? 1 : 0]; // the slide of the step before leads here
        slideNext = sequence.hits().has (longSlideRow);
    }
    lines.next (*this);
    bay.write (outSync, sequence.syncOutVolts());
    for (int i = 0; i < numMotionKnobs; ++i)
    {
        moved[(size_t) i].setTarget (sequence.knob (0, i, k[(size_t) i]));
        moved[(size_t) i].next();
    }

    const float raw = settings.lfoSquare ? (lfoPhase < 0.5 ? 1.0f : -1.0f) : 1.0f - 4.0f * (float) std::fabs (lfoPhase - 0.5);
    const float lfo = lfoCorner.process (raw) * knob (lfoInt);
    if (--untilControl <= 0)
    {
        untilControl = controlEvery;
        lfoIncrement = lfoHertz (knob (lfoRate)) / sampleRate;
        envelope.setTimes (attackSeconds (knob (attack)), decaySeconds (knob (decay)), decaySeconds (knob (decay)));
        envelope.setSustain (settings.sustain ? 1.0f : 0.0f);
        glide = sliding ? glide + (1.0 - std::exp (-controlEvery / (0.4 * slide * sampleRate))) * (target - glide) : target;
        const double wander = (settings.lfoToPitch ? lfo * std::fabs (knob (lfoInt)) : 0.0f) + bend / 12.0f + drift.next();
        const double hz = std::min (frequencyFromOctaves (440.0, octavesFromMidiNote (glide + semitonesOf (sequence.knob (0, pitch, settings.knobs[pitch]))) + wander), 12000.0);
        oscillator.setFrequency (hz);
        sub.setFrequency (0.5 * hz);
    }
    lfoPhase += lfoIncrement;
    lfoPhase -= std::floor (lfoPhase);

    // The valves: the oscillator works its own gently; SATURATION is how hard the sub drives the other.
    const float square = shape.next (settings.square);
    const float wave = 0.55f * oscillator.peek (Waveform::saw) * (1.0f - square) + 0.4f * oscillator.next (Waveform::pulse) * square;
    const float push = 0.25f + 5.0f * knob (saturation) * knob (saturation);
    const float low = subValve.process (push * sub.next (Waveform::triangle)) / (0.35f + 0.30f * push);
    const float mixed = valve.process (wave) + 0.75f * knob (level) * low;

    // The envelope opens the filter only; the key opens the amplifier.
    envelope.setGate (gate || ! settings.sustain);
    const float shaped = envelope.next();
    gateEnvelope.setGate (gate);
    accentNow.setTarget (accentTarget);
    const float stress = accentNow.next() * knob (accent);
    float loud = gateEnvelope.next() * (1.0f + 1.2f * stress);
    if (settings.lfoToAmp)
        loud *= 1.0f - 0.5f * (knob (lfoInt) - lfo);

    const float up = envelopeOctaves * std::min (1.2f, knob (egInt) + 0.5f * stress) * shaped + (settings.lfoToCutoff ? lfoOctaves * lfo : 0.0f);
    const double corner = std::min (cornerHertz (knob (cutoff)) * std::exp2 ((double) up), 14000.0);
    const float resonance = 0.97f * knob (peak);
    const float filtered = coupling.process (filter.process (0.9f * mixed, corner, resonance)) * (1.0f + 0.8f * resonance);
    const float amplified = std::tanh (1.1f * filtered * loud);
    glow = std::max (glow, 0.7f * std::fabs (mixed) * std::min (loud, 1.0f));

    const float driven = overdrive.process (0.8f * amplified, 0.72f * k[drive], toneHertz (k[tone])) * (1.0f - 0.45f * k[drive]);
    const float out = softClip (2.0f * k[volume] * k[volume] * driven);
    bay.write (outMix, 5.0f * out);
    return out;
}
} // namespace omega::volcanubass
