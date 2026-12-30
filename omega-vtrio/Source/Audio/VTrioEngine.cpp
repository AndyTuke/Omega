#include "Audio/VTrioEngine.h"

#include <Audio/Pitch.h>
#include <Audio/Saturation.h>

namespace omega::vtrio
{
namespace
{
constexpr int controlEvery = 8;                       // samples between two looks at the slow things
constexpr float sawVolts = 0.042f, squareVolts = 0.026f; // at the filter, half of peak to peak
constexpr double highestCorner = 16000.0;             // CUTOFF all the way up
constexpr float knobOctaves = 12.0f, envelopeOctaves = 10.0f, lfoOctaves = 5.0f;
constexpr float pairVolts = 0.052f;                   // where the amplifier's pair of transistors bends
} // namespace

PatchBay VTrioEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

VTrioEngine::VTrioEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    sequence.attachNotes (stepNotes);
    prepare (sampleRate);
}

void VTrioEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    for (size_t i = 0; i < moved.size(); ++i)
    {
        moved[i].prepare (sampleRate, 0.003);
        moved[i].snapTo (settings.knobs[i]);
    }
    std::uint32_t seed = 0x51u;
    for (auto& v : voices)
    {
        v.oscillator.prepare (sampleRate);
        v.drift.prepare (sampleRate / controlEvery, seed += 0x9E37u);
        v.drift.setDepthCents (2.5);
        v.heard.prepare (sampleRate, 0.004);
        v.shape.prepare (sampleRate);
        v.tuning.prepare (sampleRate / controlEvery, 0.002);
        v.tuning.snapTo (0.0f);
        v.gate = v.open = v.sliding = false;
    }
    for (auto& p : players)
        p.reset();
    for (auto& h : held)
        h.clear();
    envelope.prepare (sampleRate);
    gateEnvelope.prepare (sampleRate);
    gateEnvelope.setTimes (0.0015, 0.01, 0.012);
    gateEnvelope.setSustain (1.0f);
    filter.prepare (sampleRate);
    coupling.prepare (sampleRate);
    lfoCorner.prepare (sampleRate);
    byEnvelope.prepare (sampleRate);
    bay.clear();
    sequence.prepare (sampleRate);
    lfoPhase = 0.0;
    untilControl = 0;
}

void VTrioEngine::setSettings (const Settings& s) noexcept
{
    if (s.group != settings.group)
        allNotesOff();
    settings = s;
    knobs.setTargets (s.knobs);
    sequencer().selectPattern (s.sequence);
    sequence.setSettings (s.steps);
}

// ---- Notes

void VTrioEngine::begin (int line, int note, bool slides) noexcept
{
    bool isAny = false;
    for (int i = 0; i < numOscillators; ++i)
    {
        auto& v = voices[(size_t) i];
        if (lineOf (i, settings.group) != line)
        {
            v.open = v.open && v.gate; // it was only ringing on
            continue;
        }
        v.sliding = slides;
        v.note = note;
        if (! slides)
            v.glide = note;
        v.gate = v.open = true;
        isAny = isAny || ! settings.muted[(size_t) i];
    }
    if (slides || ! isAny)
        return;
    envelope.trigger();
    if (settings.lfoSquare)
        lfoPhase = 0.0;
}

void VTrioEngine::end (int line, int note) noexcept
{
    for (int i = 0; i < numOscillators; ++i)
        if (auto& v = voices[(size_t) i]; lineOf (i, settings.group) == line && v.note == note)
            v.gate = false;
}

// From the sequence. A key held down on the line plays instead of it.
void VTrioEngine::play (int line, const StepNotePlayer::Event& e) noexcept
{
    if (held[(size_t) line].size() > 0)
        return;
    if (e.begins)
        begin (line, e.note, e.slides);
    else
        end (line, e.note);
}

void VTrioEngine::noteOn (int note, int velocity) noexcept
{
    const int line = lineOf (settings.chosen, settings.group);
    held[(size_t) line].press (note);
    begin (line, note, false);
    if (const int step = sequence.record (line); step >= 0)
        players[(size_t) line].press (stepNotes, sequencer().playingPattern(), line, step, note, velocity);
}

void VTrioEngine::noteOff (int note) noexcept
{
    for (int line = 0; line < numOscillators; ++line)
        if (auto& keys = held[(size_t) line]; keys.has (note))
        {
            const bool wasLast = keys.last() == note;
            keys.release (note);
            players[(size_t) line].release (stepNotes, line, note, sequence.stepSamples());
            if (keys.size() == 0)
                end (line, note);
            else if (wasLast)
                begin (line, keys.last(), true); // back to the one still down, without a new start
        }
}

void VTrioEngine::allNotesOff() noexcept
{
    for (auto& h : held)
        h.clear();
    for (auto& p : players)
        p.reset();
    for (auto& v : voices)
        v.gate = false;
}

void VTrioEngine::startStep() noexcept
{
    const auto& hits = sequence.hits();
    const int pattern = sequencer().playingPattern();
    for (int line = 0; line < numOscillators; ++line)
    {
        auto& p = players[(size_t) line];
        bool sounds = hits.has (line) && lineOf (line, settings.group) == line;
        if (settings.steps.recording && p.anyDown() && ! p.isWriting (hits.step))
        {
            sequencer().setHit (pattern, line, hits.step, false); // the key held down goes on over it
            sounds = false;
        }
        p.step (stepNotes, pattern, line, hits.step, sounds, sequence.stepSamples());
    }
}

// ---- Sound

float VTrioEngine::tick() noexcept
{
    const auto& k = knobs.next();
    if (sequence.tick ((double) k[tempo], bay.isCabled (inSync), bay.read (inSync)))
        startStep();
    for (int line = 0; line < numOscillators; ++line)
    {
        const auto heard = [this, line] (const StepNotePlayer::Event& e) { play (line, e); };
        if (sequence.hasStopped())
            players[(size_t) line].stop (heard);
        players[(size_t) line].next (heard);
    }
    bay.write (outSync, sequence.syncOutVolts());
    for (int i = 0; i < numMotionKnobs; ++i)
    {
        moved[(size_t) i].setTarget (sequence.knob (0, i, k[(size_t) i]));
        moved[(size_t) i].next();
    }

    // The LFO: a triangle that runs freely, or a square that starts with every note
    const float raw = settings.lfoSquare ? (lfoPhase < 0.5 ? 1.0f : -1.0f) : 1.0f - 4.0f * (float) std::fabs (lfoPhase - 0.5);
    const float lfo = lfoCorner.process (raw) * knob (lfoInt);

    if (--untilControl <= 0)
    {
        untilControl = controlEvery;
        lfoIncrement = lfoHertz (knob (lfoRate)) / sampleRate;
        envelope.setTimes (attackSeconds (knob (attack)), decaySeconds (knob (decay)), decaySeconds (knob (decay)));
        envelope.setSustain (settings.sustain ? 1.0f : 0.0f);
        // The octave and the notes of PITCH jump: they are read as they stand, not on their way.
        const int octaves = octaveOf (sequence.knob (0, octave, settings.knobs[octave])) - 1;
        const float slideShare = (float) (1.0 - std::exp (-controlEvery / (0.4 * slideSeconds (k[slideTime]) * sampleRate)));
        for (int i = 0; i < numOscillators; ++i)
        {
            auto& v = voices[(size_t) i];
            v.glide = v.sliding ? v.glide + slideShare * (v.note - v.glide) : v.note;
            const int which = pitch1 + i;
            v.tuning.setTarget ((float) octaves + semitonesOf (sequence.knob (0, which, settings.knobs[(size_t) which])) / 12.0f);
            const double wander = (settings.lfoToPitch ? lfo * std::fabs (knob (lfoInt)) : 0.0f) + bend / 12.0f + v.drift.next();
            v.oscillator.setFrequency (std::min (frequencyFromOctaves (440.0, octavesFromMidiNote (v.glide) + v.tuning.next() + wander), 12000.0));
        }
    }
    lfoPhase += lfoIncrement;
    lfoPhase -= std::floor (lfoPhase);

    // The oscillators whose switches are closed
    float sum = 0.0f;
    bool anyKey = false;
    for (int i = 0; i < numOscillators; ++i)
    {
        auto& v = voices[(size_t) i];
        const float square = v.shape.next (settings.square[(size_t) i]);
        const float wave = v.oscillator.peek (Waveform::saw) * -sawVolts * (1.0f - square) + v.oscillator.next (Waveform::pulse) * squareVolts * square;
        sum += wave * v.heard.next (v.open && ! settings.muted[(size_t) i]);
        anyKey = anyKey || (v.gate && ! settings.muted[(size_t) i]);
    }

    // One envelope for all: it holds while a key is down with SUSTAIN on, and falls by itself without.
    envelope.setGate (anyKey || ! settings.sustain);
    const float shape = envelope.next();
    gateEnvelope.setGate (anyKey);
    const float gate = gateEnvelope.next();

    const float up = knobOctaves * (knob (cutoff) - 1.0f) + envelopeOctaves * knob (egInt) * shape + (settings.lfoToCutoff ? lfoOctaves * lfo : 0.0f);
    const double corner = highestCorner * std::exp2 ((double) std::min (up, 0.2f));
    const float filtered = coupling.process (filter.process (sum, corner, knob (peak)));

    const float useEnvelope = byEnvelope.next (settings.ampEnvelope);
    float level = gate + useEnvelope * (shape - gate);
    if (settings.lfoToAmp)
        level *= 1.0f - 0.5f * (knob (lfoInt) - lfo);
    const float amplified = level * std::tanh (filtered / (11.0f * pairVolts));
    const float out = softClip (2.4f * k[volume] * k[volume] * amplified);
    bay.write (outMix, 5.0f * out);
    return out;
}
} // namespace omega::vtrio
