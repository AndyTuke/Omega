#include "Audio/Rs9Engine.h"

#include <Sequencer/SyncSource.h>

#include <algorithm>
#include <string>

namespace omega::rs9
{
namespace
{
constexpr float triggerVolts = 5.0f, cvVolts = 5.0f, clockVolts = 5.0f;
constexpr double gapSeconds = 0.0005; // between a trigger and one that begins before it has ended

// No drums, so nothing for the mixer or the filter; the tracks have no accent row, each step has its own.
constexpr DesignerSpec<numTracks> tenTracks { .accent = -1, .level = {}, .squaredLevels = false, .volume = 0, .tempo = tempo, .swing = swing, .chance = chance, .flam = flam,
                                         .attack = 0, .sustain = 0, .cutoff = 0, .resonance = 0, .stepAccent = 1.0f, .fullScale = 1.0f };
} // namespace

PatchBay Rs9Engine::makePatchBay()
{
    using K = JackKind;
    std::vector<JackDef> outputs;
    for (const auto& [id, name] : { std::pair { "trig", "TRIG " }, { "acc", "ACC " } })
        for (int t = 1; t <= numTracks; ++t)
            outputs.push_back ({ id + std::to_string (t), name + std::to_string (t), K::gate });
    outputs.push_back ({ "syncOut", "SYNC OUT", K::clock });
    outputs.push_back ({ "cv", "CV", K::cv });
    return PatchBay (std::move (outputs), { { "sync", "SYNC IN", K::clock }, { "reset", "RESET", K::gate } });
}

Rs9Engine::Rs9Engine() : DesignerEngine (tenTracks, makePatchBay())
{
    for (std::size_t i = 0; i < numKnobs; ++i)
        settings.knobs[i] = more.knobs[i] = knobSpecs[i].defaultValue;
}

void Rs9Engine::prepare (double engineSampleRate)
{
    prepareShared (engineSampleRate);
    patchBay().clear();
    syncSteps.prepare (engineSampleRate);
    syncEdge.reset();
    resetEdge.reset();
    notes.fill ({});
    pulses.fill ({});
    cvMove.prepare (engineSampleRate);
    cvTarget = settings.knobs[level];
    cvMove.snapTo (cvTarget);
    cvStep = -1;
    knobIsKnown = false;
    fromMidi = 0;
    external = false;
}

void Rs9Engine::setSettings (const Settings& s) noexcept
{
    more = s;
    setShared (s);
    const float knob = s.knobs[level];
    if (! knobIsKnown || knob != knobWas) // the hand on LEVEL wins, until the next step with a level of its own
    {
        cvTarget = knob;
        if (knobIsKnown && s.recording && player.isRunning() && playingStep() >= 0)
            sequencer().setLevel (sequencer().playingPattern(), playingStep(), knob);
    }
    knobWas = knob;
    knobIsKnown = true;
}

void Rs9Engine::noteOn (int midiNote, float velocity01) noexcept
{
    for (int t = 0; t < numTracks; ++t)
        if ((int) (settings.knobs[(std::size_t) (note1 + t)] + 0.5f) == midiNote)
        {
            play (t, strengthOf (velocity01));
            fromMidi |= 1u << t;
        }
}

void Rs9Engine::strike (int track, float, float hardness) noexcept
{
    const auto t = (std::size_t) track;
    const auto& time = triggerTimes[(std::size_t) more.triggerTime];
    const int length = std::max (1, (int) (time.ofStep > 0.0f ? time.ofStep * (float) player.currentStepSamples() : 0.001f * time.milliseconds * (float) sampleRate));
    auto& p = pulses[t];
    p = { length + (p.left > 0 ? (int) (gapSeconds * sampleRate) : 0), length, hardness > 0.5f };
    auto& n = notes[t];
    n.note = (fromMidi >> t & 1u) != 0 ? -1 : (int) (settings.knobs[(std::size_t) note1 + t] + 0.5f);
    n.accented = p.accented;
    ++n.strike;
}

void Rs9Engine::tick() noexcept
{
    auto& sockets = patchBay();
    external = sockets.isCabled (inSync);
    const int rate = syncRates[(std::size_t) more.syncRate];
    syncVolts = syncSteps.next (syncEdge.process (sockets.read (inSync)), rate == 0 ? 1.0 : (double) sequencer().stepsPerQuarter() / rate, clockVolts);
    if (resetEdge.process (sockets.read (inReset)))
    {
        player.backToFirst();
        syncSteps.reset();
        cvStep = -1;
    }

    beginTick();
    fromMidi = 0;

    if (const int step = playingStep(); step != cvStep)
    {
        cvStep = step;
        if (more.playsCv && step >= 0 && player.isRunning())
            if (const float recorded = sequencer().levelOn (sequencer().playingPattern(), step); recorded >= 0.0f)
                cvTarget = recorded;
    }
    cvMove.setTarget (cvTarget);

    for (std::size_t t = 0; t < numTracks; ++t)
    {
        auto& p = pulses[t];
        const bool high = p.left > 0 && p.left <= p.length;
        p.left = std::max (0, p.left - 1);
        sockets.write (firstTrigger + (int) t, high ? triggerVolts : 0.0f);
        sockets.write (firstAccent + (int) t, high && p.accented ? triggerVolts : 0.0f);
    }
    sockets.write (outSync, player.isRunning() && player.isClockHigh() ? clockVolts : 0.0f);
    sockets.write (outCv, cvMove.next() * cvVolts);
}
} // namespace omega::rs9
