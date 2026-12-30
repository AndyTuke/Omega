#include "Audio/VolcaKickEngine.h"

#include <Audio/Pitch.h>
#include <Audio/Saturation.h>

#include <utility>

namespace omega::volcakick
{
namespace
{
constexpr int controlEvery = 8;              // samples between two looks at the slow things
constexpr double slideSeconds = 0.06, pulseSeconds = 0.0012;
constexpr float silent = 0.01f;              // a slide onto less than this has nothing to go on from: it strikes
} // namespace

PatchBay VolcaKickEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

VolcaKickEngine::VolcaKickEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    diodes.build ([] (double x) { return (std::tanh (1.7 * x + 0.12) - std::tanh (0.12)) / std::tanh (1.7); }, 2.0);
    overdrive.build ([] (double x) { return x < 0.0 ? 0.92 * std::tanh (x / 0.92) : std::tanh (x); }, 60.0); // one side gives way first
    prepare (sampleRate);
}

void VolcaKickEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    knobs.prepare (sampleRate, settings.knobs);
    for (size_t i = 0; i < moved.size(); ++i)
    {
        moved[i].prepare (sampleRate, 0.003);
        moved[i].snapTo (settings.knobs[i]);
    }
    envelope.prepare (sampleRate);
    diodes.reset();
    overdrive.reset();
    click.prepare (sampleRate);
    click.setResonance (0.45f);
    dull.prepare (sampleRate);
    dull.setResonance (0.0f);
    coupling.prepare (sampleRate);
    muted.prepare (sampleRate);
    accentNow.prepare (sampleRate, 0.002);
    accentNow.snapTo (0.0f);
    bay.clear();
    sequence.prepare (sampleRate);
    lines.reset();
    gate = isOpen = sliding = upwards = isRolling = false;
    accentTarget = clickLeft = 0.0f;
    phase = fall = rolled = 0.0;
    untilControl = 0;
}

void VolcaKickEngine::setSettings (const Settings& s) noexcept
{
    settings = s;
    settings.steps.shuffle = s.knobs[swing];
    settings.steps.repeat = has (loopFx) ? 4 : 0;
    knobs.setTargets (s.knobs);
    sequencer().selectPattern (s.sequence);
    sequence.setSettings (settings.steps);
}

// ---- Notes

int VolcaKickEngine::rollNow() const noexcept
{
    for (int i = numRolls - 1; i > 0; --i)
        if (has (i - 1))
            return i;
    return settings.roll;
}

// The kick is struck, or with a slide its pitch goes on to the new note's and nothing else happens.
void VolcaKickEngine::strike (bool slides) noexcept
{
    if (slides && envelope.get() > silent)
    {
        sliding = true;
        return;
    }
    if (envelope.get() < 1.0e-4f)
    {
        phase = 0.0; // from silence every kick is the same; over another the wave goes on, or it would click
        startsAfresh = true;
        untilControl = 0;
    }
    sliding = false;
    glide = played;
    isOpen = true;
    envelope.trigger();
    fall = 1.0;
    clickLeft = (float) (pulseSeconds * sampleRate);
    for (auto& c : chance)
        c = random.nextUnit();
}

void VolcaKickEngine::begin (int, const StepNotePlayer::Event& e, bool byHand) noexcept
{
    played = e.note;
    gate = true;
    accentTarget = e.accent || has (accentFx) ? 1.0f : 0.0f;
    upwards = has (reverseFx) || (! byHand && sequence.hits().has (reverseRow));
    if (rollNow() == 0) // else the roll strikes it
        strike (e.slides || has (slideFx));
    else if (byHand && ! sequence.isRunning())
    {
        strike (false); // and goes on from here
        rolled = 0.0;
        rollSeen = 0;
        isRolling = true;
    }
}

void VolcaKickEngine::end (int, int note) noexcept { gate = gate && note != played; }

void VolcaKickEngine::allNotesOff() noexcept
{
    lines.reset();
    gate = false;
}

// The roll: in time with the steps while the sequence plays, and by its tempo under a key held down while it does not.
void VolcaKickEngine::rollOn() noexcept
{
    const double rolls = strikesPerStep[rollNow()];
    const bool plays = sequence.isRunning() && sequence.playingStep() >= 0;
    if (rolls <= 0.0 || (! plays && ! gate))
    {
        isRolling = false;
        return;
    }
    if (plays)
        rolled = ((double) sequence.hits().step + (double) sequence.throughStep()) * rolls;
    else
        rolled += rolls * 4.0 * (double) settings.knobs[tempo] / (60.0 * sampleRate);
    const auto now = (std::int64_t) std::floor (rolled + 1.0e-6);
    // Beginning between two of its strikes, it waits for the next one.
    if (isRolling ? now != rollSeen : plays && rolled - (double) now < 0.1)
        strike (has (slideFx));
    rollSeen = now;
    isRolling = true;
}

// ---- Sound

float VolcaKickEngine::tick() noexcept
{
    const auto& k = knobs.next();
    if (sequence.tick ((double) k[tempo], bay.isCabled (inSync), bay.read (inSync)))
        lines.step (settings.steps.recording, [] (int) { return true; });
    lines.next (*this);
    rollOn();
    bay.write (outSync, sequence.syncOutVolts());
    for (int i = 0; i < numMotionKnobs; ++i)
    {
        float to = has (noMotionFx) ? k[(size_t) i] : sequence.knob (0, i, k[(size_t) i]);
        if (has (randomFx) && (i == pitch || i == bend || i == bendTime))
            to = i == pitch ? std::clamp (to + (chance[0] - 0.5f) / 1.5f, 0.0f, 1.0f) : chance[(size_t) (i - pitch)]; // an octave either way
        moved[(size_t) i].setTarget (to);
        moved[(size_t) i].next();
    }

    const bool holds = sustains();
    isOpen = isOpen && (gate || ! holds);
    if (--untilControl <= 0)
    {
        untilControl = controlEvery;
        envelope.setTimes (attackSeconds (knob (attack)), decaySeconds (knob (decay)), decaySeconds (knob (decay)));
        envelope.setSustain (holds ? 1.0f : 0.0f);
        fallShare = 1.0 - std::exp (-1.0 / (0.35 * fallSeconds (knob (bendTime)) * sampleRate));
        const double target = (double) played;
        glide = sliding ? glide + (1.0 - std::exp (-controlEvery / (0.4 * slideSeconds * sampleRate))) * (target - glide) : target;
        const float lifted = (settings.octave || has (octaveFx) ? 12.0f : 0.0f) + (settings.twoOctaves || has (twoOctavesFx) ? 24.0f : 0.0f);
        // At the first setting of PITCH the keys sound as MIDI has them, an octave above where the knob begins.
        const double wanted = octavesFromMidiNote (glide - 12.0 + (double) (semitonesOf (knob (pitch)) + lifted + wheel));
        octaves += (std::exchange (startsAfresh, false) ? 1.0 : 1.0 - std::exp (-controlEvery / (0.0015 * sampleRate))) * (wanted - octaves);
        click.setCutoff (colourHertz (knob (colour)));
        dull.setCutoff (toneHertz (knob (tone)));
        const float d = knob (drive);
        driveGain = std::exp (4.0f * d); // to 35 dB
        driveLevel = 0.8f / std::tanh (0.8f * driveGain);
    }

    // The filter that sings: a sine wave its diodes hold in bounds, from high up down to the note, or from below up to it.
    const double depth = bendOctaves (knob (bend)) * fall;
    fall -= fallShare * fall;
    const double hz = std::clamp (frequencyFromOctaves (440.0, octaves + (upwards ? -std::min (depth, 3.0 * fall) : depth)), 8.0, 9000.0);
    phase += hz / sampleRate;
    phase -= std::floor (phase);
    const float body = diodes.process ((float) std::sin (6.283185307179586 * phase));

    envelope.setGate (isOpen);
    accentNow.setTarget (accentTarget);
    const float stress = 1.0f + 1.3f * accentNow.next() * knob (accent);
    const float struck = click.process (clickLeft > 0.0f ? 1.0f : 0.0f).low * knob (pulse) * knob (pulse);
    clickLeft = std::max (0.0f, clickLeft - 1.0f);

    const float raw = 0.8f * stress * (envelope.next() * body + 1.3f * struck);
    const float driven = coupling.process (overdrive.process (driveGain * raw)) * driveLevel;
    const float out = softClip (2.0f * k[volume] * k[volume] * dull.process (driven).low * muted.next (! has (muteFx)));
    bay.write (outMix, 5.0f * out);
    return out;
}
} // namespace omega::volcakick
