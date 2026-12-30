#include "Audio/VolcaKeysEngine.h"

#include <Audio/Pitch.h>
#include <Audio/Saturation.h>

namespace omega::volcakeys
{
namespace
{
constexpr int controlEvery = 8;                        // samples between two looks at the slow things
constexpr float sawVolts = 0.042f, ringVolts = 0.030f, bareVolts = 0.011f; // at the filter, half of peak to peak
constexpr double highestCorner = 16000.0;              // CUTOFF all the way up
constexpr float knobOctaves = 11.0f, envelopeOctaves = 10.0f, lfoOctaves = 5.0f;
constexpr float pairVolts = 0.052f;                    // where the amplifier's pair of transistors bends
constexpr double longestEcho = 1.5;
constexpr float detuneShare[numOscillators] = { 0.0f, 1.0f, -0.83f };
} // namespace

PatchBay VolcaKeysEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

VolcaKeysEngine::VolcaKeysEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    prepare (sampleRate);
}

void VolcaKeysEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    for (size_t i = 0; i < moved.size(); ++i)
    {
        moved[i].prepare (sampleRate, 0.003);
        moved[i].snapTo (settings.knobs[i]);
    }
    std::uint32_t seed = 0x4BE1u;
    for (auto& v : voices)
    {
        v.oscillator.prepare (sampleRate);
        v.drift.prepare (sampleRate / controlEvery, seed += 0x9E37u);
        v.drift.setDepthCents (2.0);
        v.heard.prepare (sampleRate, 0.004);
        v.gate = v.open = false;
        v.closeIn = 0;
    }
    lines.reset();
    held.clear();
    envelope.prepare (sampleRate);
    filter.prepare (sampleRate);
    beforeFilter.prepare (sampleRate);
    coupling.prepare (sampleRate);
    lfoCorner.prepare (sampleRate);
    ring.prepare (sampleRate);
    echoes.prepare (sampleRate, 0.02);
    delay.prepare (sampleRate, longestEcho);
    bay.clear();
    sequence.prepare (sampleRate);
    lfoPhase = 0.0;
    clickLevel = clickRise = 0.0f;
    clickFall = (float) std::exp (-1.0 / (0.012 * sampleRate));
    untilControl = 0;
}

void VolcaKeysEngine::setSettings (const Settings& s) noexcept
{
    if (playsChords (s.voicing) != playsChords (settings.voicing))
        allNotesOff();
    settings = s;
    knobs.setTargets (s.knobs);
    sequencer().selectPattern (s.sequence);
    sequence.setSettings (s.steps);
}

// ---- Notes

bool VolcaKeysEngine::anyGate() const noexcept { return voices[0].gate || voices[1].gate || voices[2].gate; }

void VolcaKeysEngine::play (Voice& v, int note) noexcept
{
    v.note = note;
    v.gate = v.open = true;
    v.closeIn = 0;
    v.age = ++age;
}

// The one envelope starts with the first key down; more keys join it, as on the original.
void VolcaKeysEngine::begin (int, const StepNotePlayer::Event& e, bool) noexcept
{
    const bool isFirst = ! anyGate();
    if (isFirst)
        for (auto& v : voices)
        {
            v.open = false; // what was only ringing on
            v.age = 0;      // and a line of single notes stays on the first, so it glides and does not click
        }

    if (playsChords (settings.voicing))
    {
        // The oscillator that has this note, a free one, or the one that has played longest
        Voice* chosen = &voices[0];
        const auto rank = [&e] (const Voice& v) { return v.gate && v.note == e.note ? 0 : ! v.gate ? 1 : 2; };
        for (auto& v : voices)
            if (rank (v) < rank (*chosen) || (rank (v) == rank (*chosen) && v.age < chosen->age))
                chosen = &v;
        play (*chosen, e.note);
    }
    else
    {
        held.press (e.note);
        for (auto& v : voices)
            play (v, e.note);
    }
    if (isFirst)
    {
        envelope.trigger();
        if (settings.lfoStartsWithNote)
            lfoPhase = 0.0;
    }
}

void VolcaKeysEngine::end (int, int note) noexcept
{
    if (playsChords (settings.voicing))
    {
        for (auto& v : voices)
            if (v.gate && v.note == note)
            {
                v.gate = false;
                v.closeIn = (int) (0.02 * sampleRate);
            }
        return;
    }
    const bool wasPlaying = held.last() == note;
    held.release (note);
    if (held.size() == 0)
        for (auto& v : voices)
            v.gate = false;
    else if (wasPlaying) // back to the key still down
        for (auto& v : voices)
            play (v, held.last());
}

void VolcaKeysEngine::allNotesOff() noexcept
{
    lines.reset();
    held.clear();
    for (auto& v : voices)
        v.gate = false;
}

// ---- Sound

void VolcaKeysEngine::readControls() noexcept
{
    lfoIncrement = lfoHertz (knob (lfoRate)) / sampleRate;
    envelope.setTimes (attackSeconds (knob (attack)), decaySeconds (knob (decay)), decaySeconds (knob (decay)));
    envelope.setSustain (knob (sustain));

    const double glideTime = glideSeconds (knob (portamento));
    const double share = glideTime > 0.0 ? 1.0 - std::exp (-controlEvery / (0.3 * glideTime * sampleRate)) : 1.0;
    const double apart = detuneCents (knob (detune)) / 1200.0;
    const float lfoDepth = knob (lfoPitch);
    for (int i = 0; i < numOscillators; ++i)
    {
        auto& v = voices[(size_t) i];
        v.glide += share * (v.note - v.glide);
        const int above = i == 2 ? (settings.voicing == octaves ? 12 : settings.voicing == fifth ? 7 : 0) : 0;
        const double wander = apart * detuneShare[i] + 2.0 * (double) (lfoNow * lfoDepth * lfoDepth) + (double) (bentBy + bend / 12.0f) + v.drift.next();
        v.oscillator.setFrequency (std::min (frequencyFromOctaves (440.0, octavesFromMidiNote (v.glide + above) + settings.footage - plainFootage + wander), 14000.0));
    }

    const double beat = (double) sequence.stepSamples() * std::max (1, 4 / settings.steps.divide) / sampleRate;
    double time = settings.delayFollowsTempo ? delayBeats (knob (delayTime)) * beat : delaySeconds (knob (delayTime));
    while (time > longestEcho)
        time *= 0.5;
    delay.set ({ .timeMs = (float) (1000.0 * time), .feedback = 0.96f * knob (feedback), .dirt = 0.12f, .toneHz = 5200.0f });
}

// FEEDBACK is how loud the echoes are too. The metronome takes the echo's place, as on the original.
float VolcaKeysEngine::echo (float in) noexcept
{
    const float send = echoes.next (! settings.metronome);
    float left = in * send, right = left;
    delay.tick (left, right);
    return left * send * std::min (1.0f, 1.6f * knob (feedback));
}

float VolcaKeysEngine::click() noexcept
{
    clickRise += 0.02f * (clickLevel - clickRise);
    clickLevel *= clickFall;
    clickPhase += clickHertz / sampleRate;
    clickPhase -= std::floor (clickPhase);
    return clickRise < 1.0e-5f ? 0.0f : clickRise * (float) std::sin (6.283185307179586 * clickPhase);
}

float VolcaKeysEngine::tick() noexcept
{
    const auto& k = knobs.next();
    if (sequence.tick ((double) k[tempo], bay.isCabled (inSync), bay.read (inSync)))
    {
        lines.step (settings.steps.recording, [] (int) { return true; });
        const int step = sequence.hits().step;
        if (settings.metronome && step % 4 == 0)
        {
            clickLevel = 0.35f;
            clickHertz = step % 16 == 0 ? 2100.0 : 1400.0;
        }
        if (settings.stepTrigger && ! settings.steps.asPlayed && anyGate())
            envelope.trigger();
    }
    lines.next (*this);
    bay.write (outSync, sequence.syncOutVolts());
    for (int i = 0; i < numMotionKnobs; ++i)
    {
        moved[(size_t) i].setTarget (sequence.knob (0, i, k[(size_t) i]));
        moved[(size_t) i].next();
    }

    const float raw = settings.lfoWave == lfoSquare ? (lfoPhase < 0.5 ? 1.0f : -1.0f)
                    : settings.lfoWave == lfoSaw    ? 1.0f - 2.0f * (float) lfoPhase
                                                    : 1.0f - 4.0f * (float) std::fabs (lfoPhase - 0.5);
    const float lfo = lfoNow = lfoCorner.process (raw);
    if (--untilControl <= 0)
    {
        untilControl = controlEvery;
        readControls();
    }
    lfoPhase += lfoIncrement;
    lfoPhase -= std::floor (lfoPhase);

    // Each oscillator, and as a ring modulator each one's square times the next one's
    const float ringing = ring.next (isRing (settings.voicing));
    float saws[numOscillators], squares[numOscillators], sum = 0.0f;
    for (size_t i = 0; i < voices.size(); ++i)
    {
        saws[i] = voices[i].oscillator.peek (Waveform::saw);
        squares[i] = voices[i].oscillator.next (Waveform::pulse);
    }
    const bool anyKey = anyGate();
    for (size_t i = 0; i < voices.size(); ++i)
    {
        auto& v = voices[i];
        if (v.closeIn > 0 && --v.closeIn == 0 && anyKey)
            v.open = false;
        const float rung = ringVolts * squares[i] * squares[(i + 1) % voices.size()] + bareVolts * squares[i];
        sum += (-sawVolts * saws[i] * (1.0f - ringing) + rung * ringing) * v.heard.next (v.open);
    }

    envelope.setGate (anyKey);
    const float shape = envelope.next();
    bentBy = 2.0f * knob (pitchEg) * knob (pitchEg) * shape;
    const float up = knobOctaves * (knob (cutoff) - 1.0f) + envelopeOctaves * knob (cutoffEg) * shape + lfoOctaves * knob (lfoCutoff) * lfo;
    const double corner = highestCorner * std::exp2 ((double) std::min (up, 0.2f));
    const float filtered = coupling.process (filter.process (beforeFilter.process (sum), corner, k[peak]));
    const float dry = shape * std::tanh (filtered / (11.0f * pairVolts));

    const float out = softClip (2.4f * k[volume] * k[volume] * (dry + echo (dry) + click()));
    bay.write (outMix, 5.0f * out);
    return out;
}
} // namespace omega::volcakeys
