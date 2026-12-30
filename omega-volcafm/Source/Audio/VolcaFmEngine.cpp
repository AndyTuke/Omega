#include "Audio/VolcaFmEngine.h"

#include <Audio/Saturation.h>

#include <utility>

namespace omega::volcafm
{
namespace
{
constexpr float voiceLevel = 0.17f;
constexpr float unisonCents[numVoices] = { 0.0f, 9.0f, -8.0f, 4.0f, -4.5f, 13.0f };
constexpr float unisonLevel = 0.48f;
constexpr double arpGate = 0.55; // how much of its time a note is held
} // namespace

PatchBay VolcaFmEngine::makePatchBay()
{
    using K = JackKind;
    return PatchBay ({ { "syncOut", "SYNC OUT", K::clock }, { "mix", "PHONES", K::audio } }, { { "sync", "SYNC IN", K::clock } });
}

VolcaFmEngine::VolcaFmEngine() : bay (makePatchBay())
{
    for (size_t i = 0; i < settings.knobs.size(); ++i)
        settings.knobs[i] = knobSpecs[i].defaultValue;
    prepare (sampleRate);
}

void VolcaFmEngine::prepare (double engineSampleRate)
{
    sampleRate = engineSampleRate;
    bay.clear();
    sequence.prepare (sampleRate);
    lines.reset();
    held.clear();
    arp.restart();
    arpNote = -1;
    arpWaits = true;
    stepsSince = -1;
    programSeen = -1;
    voices.prepare();
    chorus.prepare (FmVoices::sampleRate);
    emptyChorus();
    chorusEntry.prepare (FmVoices::sampleRate, 0.01);
    room.prepare (FmVoices::sampleRate, FmVoices::blockSize);
    auto hall = Reverb::startingSettings (Reverb::hall);
    hall.decay = 2.2f;
    room.set (hall);
    room.reset();
    for (auto* s : { &chorusSwitch, &reverbSwitch })
        s->prepare (FmVoices::sampleRate, 0.03);
    for (const auto& [s, which] : { std::pair { &chorusAmount, chorusDepth }, { &reverbAmount, reverbDepth }, { &loudness, volume } })
    {
        s->prepare (s == &loudness ? sampleRate : FmVoices::sampleRate, 0.01);
        s->snapTo (settings.knobs[(size_t) which]);
    }
    converter.prepare (FmVoices::sampleRate, sampleRate);
}

void VolcaFmEngine::setSettings (const Settings& s) noexcept
{
    if (s.voiceMode != settings.voiceMode || s.arp != settings.arp)
        allNotesOff();
    settings = s;
    chorusAmount.setTarget (s.knobs[chorusDepth]);
    reverbAmount.setTarget (s.knobs[reverbDepth]);
    loudness.setTarget (s.knobs[volume]);
    sequencer().selectPattern (s.sequence);
    sequence.setSettings (s.steps);
    readProgram();
}

// ---- Notes

void VolcaFmEngine::strike (int note, int velocityOfNote) noexcept
{
    const auto pitch = (float) (note + transposeBy (now (transpose), settings.transposeByNotes));
    if (settings.voiceMode == unison)
    {
        voices.fadeAll();
        for (const float cents : unisonCents)
            voices.start (note, pitch + 0.01f * cents, velocityOfNote, numVoices, unisonLevel);
        return;
    }
    if (settings.voiceMode == mono)
        voices.fadeAll();
    voices.start (note, pitch, velocityOfNote, settings.voiceMode == mono ? 1 : numVoices);
}

void VolcaFmEngine::begin (int, const StepNotePlayer::Event& e, bool) noexcept
{
    const int hard = std::clamp (e.velocity + now (velocity), 1, 127);
    strength[(size_t) (e.note & 127)] = (std::uint8_t) hard;
    held.press (e.note);
    if (! settings.arp)
        strike (e.note, hard);
}

void VolcaFmEngine::end (int, int note) noexcept
{
    const bool wasLast = held.last() == note;
    held.release (note);
    if (settings.arp)
        return;
    voices.release (note);
    if (settings.voiceMode != poly && wasLast && held.size() > 0) // back to the key still down
        strike (held.last(), strength[(size_t) held.last()]);
}

void VolcaFmEngine::allNotesOff() noexcept
{
    lines.reset();
    held.clear();
    voices.releaseAll();
    arpNote = -1;
    arpWaits = true;
}

// The held notes one after another. It keeps to the sequence's beat while that plays; before that, to its own.
void VolcaFmEngine::arpeggiate (bool onStep) noexcept
{
    if (! sequence.isRunning())
        stepsSince = -1;
    else if (onStep)
        ++stepsSince;
    if (! settings.arp || held.size() == 0)
    {
        if (arpNote >= 0)
            voices.release (std::exchange (arpNote, -1));
        arpWaits = true;
        return;
    }

    const double length = arpBeats (now (arpDiv)), stepsInBeat = sequence.stepsPerBeat();
    if (arpWaits)
    {
        arp.restart();
        arpPlace = 1.0;
        arpWaits = false;
    }
    else
    {
        const double beat = sequence.isRunning() ? (double) sequence.stepSamples() * stepsInBeat : sampleRate * 60.0 / (double) settings.knobs[tempo];
        arpPlace += 1.0 / (beat * length);
        if (onStep && stepsSince >= 0)
        {
            // Where it should be, the shorter way round
            const double should = (double) stepsSince / stepsInBeat / length;
            double apart = should - arpPlace;
            apart -= std::round (apart);
            arpPlace += apart;
        }
    }

    if (arpNote >= 0 && arpPlace >= arpGate)
        voices.release (std::exchange (arpNote, -1));
    if (arpPlace >= 1.0 - 1.0e-9)
    {
        arpPlace -= 1.0;
        const int type = now (arpType);
        static constexpr Arpeggiator::Order orders[] = { Arpeggiator::Order::up, Arpeggiator::Order::down, Arpeggiator::Order::random };
        arpNote = arp.next (held, orders[arpOrder (type)], arpOctaves (type), 0, &random);
        int hard = 100;
        for (int key = arpNote; key >= 0; key -= 12) // the key itself, or the one it is some octaves above
            if (held.has (key))
            {
                hard = strength[(size_t) key];
                break;
            }
        strike (arpNote, hard);
    }
}

// ---- Sound

void VolcaFmEngine::readProgram() noexcept
{
    if (const auto version = bank.version(); version != bankSeen || settings.program != programSeen)
    {
        bankSeen = version;
        programSeen = settings.program;
        program = bank.heard (settings.program);
    }
    voices.set (program, { now (modAttack), now (modDecay), now (carAttack), now (carDecay), now (lfoRate), now (lfoDepth), now (algorithm) });
}

void VolcaFmEngine::emptyChorus() noexcept
{
    chorus.reset();
    chorus.set ({ .rate = 0.55f, .depth = 0.35f, .voices = 2, .spread = 0.7f });
}

void VolcaFmEngine::renderBlock() noexcept
{
    readProgram();
    std::array<float, FmVoices::blockSize> left, right, wetLeft {}, wetRight {};
    voices.render (left.data(), bend);
    for (size_t i = 0; i < left.size(); ++i)
        left[i] = right[i] = voiceLevel * left[i];

    // Off, it does not run; coming on it starts empty, for what it last held is long out of date.
    if (settings.chorus && chorusSwitch.isOff())
    {
        emptyChorus();
        chorusEntry.startFromOff();
    }
    if (settings.chorus || ! chorusSwitch.isOff())
        for (size_t i = 0; i < left.size(); ++i)
        {
            const float wet = chorusSwitch.next (settings.chorus) * chorusAmount.next();
            const float in = chorusEntry.next (true);
            float l = in * left[i], r = in * right[i];
            chorus.tick (l, r);
            left[i] = (1.0f - 0.35f * wet) * left[i] + 0.75f * wet * l;
            right[i] = (1.0f - 0.35f * wet) * right[i] + 0.75f * wet * r;
        }

    // Switched off, the room goes on until it is empty.
    roomBlocks = settings.reverb ? (int) (6.0 * FmVoices::sampleRate / FmVoices::blockSize) : std::max (0, roomBlocks - 1);
    if (roomBlocks > 0)
    {
        std::array<float, FmVoices::blockSize> amount;
        for (size_t i = 0; i < left.size(); ++i)
        {
            amount[i] = reverbSwitch.next (settings.reverb) * reverbAmount.next();
            wetLeft[i] = amount[i] * left[i];
            wetRight[i] = amount[i] * right[i];
        }
        room.process (wetLeft.data(), wetRight.data(), (int) left.size());
        for (size_t i = 0; i < left.size(); ++i)
        {
            left[i] = (1.0f - 0.3f * amount[i]) * left[i] + wetLeft[i];
            right[i] = (1.0f - 0.3f * amount[i]) * right[i] + wetRight[i];
        }
    }
    for (size_t i = 0; i < left.size(); ++i)
        converter.push ({ left[i], right[i] });
}

StereoSample VolcaFmEngine::tick() noexcept
{
    const bool onStep = sequence.tick ((double) settings.knobs[tempo], bay.isCabled (inSync), bay.read (inSync));
    if (onStep)
        lines.step (settings.steps.recording, [] (int) { return true; });
    lines.next (*this);
    arpeggiate (onStep);
    bay.write (outSync, sequence.syncOutVolts());

    if (converter.needsInput())
        renderBlock();
    const auto made = converter.next();
    const float v = loudness.next(), gain = 4.0f * v * v;
    const StereoSample out { softClip (gain * made[0]), softClip (gain * made[1]) };
    bay.write (outMix, 5.0f * out.mono());
    return out;
}
} // namespace omega::volcafm
