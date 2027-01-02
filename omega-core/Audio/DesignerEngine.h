#pragma once

#include <Audio/DcBlocker.h>
#include <Audio/Saturation.h>
#include <Audio/SendSection.h>
#include <Audio/SeparateOutputs.h>
#include <Audio/SmoothedKnobs.h>
#include <Audio/Smoother.h>
#include <Modulation/PatchBay.h>
#include <Sequencer/DesignerBeats.h>
#include <Sequencer/DrumPerformance.h>
#include <Sequencer/DrumPlayer.h>

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega
{
// Which of an instrument's knobs do what DesignerEngine needs, and what its drums are.
template <std::size_t numVoices>
struct DesignerSpec
{
    int accent;                       // -1 for none, or the row of the pattern that makes the others harder; it has no sound of its own
    std::array<int, numVoices> level; // each voice's LEVEL knob; two may share one
    bool squaredLevels;               // the LEVELs are logarithmic controls, nearly
    int volume, tempo, swing, chance, flam, attack, sustain, cutoff, resonance;
    float stepAccent;                 // how far up the ACCENT knob a hit marked by itself is, wherever the knob stands; 0: a machine without those
    float fullScale;                  // the mixer's volts to the family's loudness (docs/design-plugin-family.md)
};

template <std::size_t numKnobs>
struct DesignerSettings
{
    std::array<float, numKnobs> knobs {};
    bool run = true, hostSync = true;
    bool recording = false; // drums played by hand go into the pattern
    bool click = false;     // not on these machines
    std::uint32_t muted = 0, soloed = 0, sent = 0; // bit v = voice v; sent: through the wave designer and filter
    bool filterOn = false, highPass = false;
    int chosen = 1;         // the strip the panel is working on, which TRIGGER plays
    bool trigger = false;   // held: plays the repeats, or the chosen drum once when neither is set
    int stepRepeat = 0, noteRepeat = 0;
    int fill = 0;           // which of the bank's four fills AUTO FILL plays; the first bank's where the bank has none written there
};

// All of Behringer's bigger analogue drum machines (the RD-8, the RD-9) but their drums: the family's shared sequencer with
// its accents, fills and repeats, playing by hand and recording, and a mixer with a wave designer and a filter for the drums
// sent there. An instrument adds strike() and, in its tick(), its voices between beginTick() and endTick(). No JUCE here.
template <std::size_t numKnobs, std::size_t numVoices>
class DesignerEngine
{
public:
    using Settings = DesignerSettings<numKnobs>;
    using Spec = DesignerSpec<numVoices>;

    explicit DesignerEngine (const Spec& s, PatchBay sockets = { {}, {} }) : spec (s), bay (std::move (sockets)) {}
    virtual ~DesignerEngine() = default;

    void rejoinHost() noexcept { player.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept { player.setHostTransport (ppq, bpm, playing); }
    SeparateOutputs& separateSounds() noexcept { return apart; }
    PatchBay& patchBay() noexcept { return bay; } // most of the panels have no sockets
    DrumSequencer& sequencer() noexcept { return player.patterns(); }
    const DrumSequencer& sequencer() const noexcept { return player.patterns(); }
    TransportClock& transport() noexcept { return player.transport(); }
    void midiStart() noexcept { player.midiStart(); }

    // At the next tick. 1 is a plain hit, 2 one as hard as the ACCENT knob is set to.
    // marked: with an accent of its own.
    void hit (int voice, float strength, bool marked = false) noexcept
    {
        pending[(std::size_t) voice] = std::clamp (strength, 0.0f, 2.0f);
        pendingMarks = (pendingMarks & ~(1u << voice)) | (marked ? 1u : 0u) << voice;
    }

    // By hand: a hit, and into the pattern when recording.
    void play (int voice, float strength) noexcept
    {
        if (voice == spec.accent)
            return;
        hit (voice, strength);
        if (! settings.recording)
            return;
        if (const int step = player.stepForHit (voice); step >= 0)
        {
            auto& s = sequencer();
            const int now = s.playingPattern();
            const bool isHard = strength > 1.3f; // velocity 110, as on the originals
            const auto round = std::max<std::int64_t> (0, s.timesRound()) + (step < s.playingStep() ? 1 : 0); // an early hit for the next time round
            s.setHit (now, voice, s.placeOf (now, voice, step, round), true, isHard && spec.stepAccent > 0.0f);
            if (isHard && spec.stepAccent == 0.0f)
                s.setHit (now, spec.accent, s.placeOf (now, spec.accent, step, round), true);
        }
    }
    void fill() noexcept { autofill.want(); } // from the next step to the end of the bar

    // Up to 100 a hit goes from soft to plain, over it from plain to accented.
    static float strengthOf (float velocity01) noexcept
    {
        const float v = 127.0f * std::clamp (velocity01, 0.0f, 1.0f);
        return v <= 100.0f ? v / 100.0f : 1.0f + (v - 100.0f) / 27.0f;
    }

    int playingStep() const noexcept { return player.playingStep(); }
    bool isFilling() const noexcept { return autofill.isActive(); }
    float sentLevel() const noexcept { return sendSection.level(); }
    float voiceValue (int voice) const noexcept { return voiceNow[(std::size_t) voice]; } // volts, before its LEVEL

protected:
    // A hit now, never of a silenced voice. strength: 0 to 1, a plain hit; hardness: 0 to 1, how much of an accent it has.
    virtual void strike (int voice, float strength, float hardness) noexcept = 0;

    void prepareShared (double engineSampleRate)
    {
        sampleRate = engineSampleRate;
        player.prepare (sampleRate);
        knobs.prepare (sampleRate, settings.knobs);
        setShared (settings);
        knobs.prepare (sampleRate, knobs.next()); // begins at the levels' gains, and takes the next settings at once
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            sends[v].prepare (sampleRate);
            sends[v].snapTo ((settings.sent >> v & 1u) != 0 ? 1.0f : 0.0f);
        }
        sendSection.prepare (sampleRate, settings.filterOn, settings.highPass);
        centre.prepare (sampleRate);
        apart.prepare (sampleRate);
        pending.fill (0.0f);
        voiceNow.fill (0.0f);
        autofill.stop();
        repeats.reset();
        extras.reset();
        accented = false;
        marks = pendingMarks = 0;
    }

    void setShared (const Settings& s) noexcept
    {
        settings = s;
        auto targets = settings.knobs;
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            if (spec.squaredLevels && (int) v != spec.accent)
                targets[(std::size_t) spec.level[v]] = settings.knobs[(std::size_t) spec.level[v]] * settings.knobs[(std::size_t) spec.level[v]];
            sends[v].setTarget ((settings.sent >> v & 1u) != 0 ? 1.0f : 0.0f);
        }
        knobs.setTargets (targets);
        sendSection.set (settings.filterOn, settings.highPass);
        player.setSettings ({ settings.run, settings.hostSync, 2.0f * settings.knobs[(std::size_t) spec.swing] - 1.0f, settings.trigger ? settings.stepRepeat : 0 });
    }

    bool isSilenced (int voice) const noexcept
    {
        return (settings.muted >> voice & 1u) != 0 || (settings.soloed != 0 && (settings.soloed >> voice & 1u) == 0);
    }
    float accentKnob() const noexcept { return spec.accent < 0 ? 1.0f : isSilenced (spec.accent) ? 0.0f : knobs[(std::size_t) spec.level[(std::size_t) spec.accent]]; }

    // The knobs, the sequencer and what is struck.
    const std::array<float, numKnobs>& beginTick() noexcept
    {
        const auto& k = knobs.next();
        const double bpm = k[(std::size_t) spec.tempo];
        extras.tick ([this] (int v) { if (v != spec.accent) hit (v, accented ? 2.0f : 1.0f, isMarked (v)); });
        if (player.next (bpm, external, syncVolts))
            playStep();
        if (! player.isRunning())
        {
            autofill.stop();
            extras.reset();
        }
        repeats.tick (settings.trigger, settings.noteRepeat, settings.stepRepeat, player,
                      settings.trigger ? sampleRate * 60.0 / (bpm * sequencer().stepsPerQuarter()) : 0.0,
                      [this] { play (settings.chosen, 1.0f); }, [this] { if (settings.chosen != spec.accent) hit (settings.chosen, 1.0f); });
        for (std::size_t v = 0; v < numVoices; ++v)
            if (pending[v] > 0.0f)
            {
                if ((int) v != spec.accent && ! isSilenced ((int) v))
                    strike ((int) v, std::min (1.0f, pending[v]), std::max (accentKnob() * std::max (0.0f, pending[v] - 1.0f), (pendingMarks >> v & 1u) != 0 ? spec.stepAccent : 0.0f));
                pending[v] = 0.0f;
            }
        return k;
    }

    // The mixer, and what is sent through the wave designer and the filter: voiceNow in, a sample out.
    float endTick() noexcept
    {
        const auto at = [this] (int knob) { return knobs[(std::size_t) knob]; };
        float mixed = 0.0f, sent = 0.0f;
        for (std::size_t v = 0; v < numVoices; ++v)
        {
            const float away = sends[v].next();
            if ((int) v == spec.accent)
                continue;
            const float sound = apart.split ((int) v - (spec.accent == 0 ? 1 : 0), voiceNow[v] * at (spec.level[v]) * spec.fullScale);
            mixed += (1.0f - away) * sound;
            sent += away * sound;
        }
        apart.finish (at (spec.volume));
        mixed += sendSection.process ({ sent, sent }, at (spec.attack), at (spec.sustain), (double) at (spec.cutoff), at (spec.resonance)).left;
        return softClip (centre.process (mixed) * at (spec.volume));
    }

    const Spec spec;
    Settings settings;
    double sampleRate = 96000.0;
    std::array<float, numVoices> voiceNow {};
    DrumPlayer player;
    bool external = false;  // the steps come from syncVolts, a clean clock from a socket
    float syncVolts = 0.0f;

private:
    bool isMarked (int voice) const noexcept { return (marks >> voice & 1u) != 0; }

    // One step of the pattern, or of a fill in its place.
    void playStep() noexcept
    {
        auto& s = sequencer();
        const int now = player.playingStep();
        const auto hits = autofill.process (player.hits(), now, s, 0u, [&] (const auto&, int, int)
        {
            const int inFirstBank = firstDesignerFill + settings.fill, own = s.playingPattern() / 16 * 16 + inFirstBank;
            const int from = s.isEmpty (own) ? inFirstBank : own, bar = 4 * s.stepsPerQuarter();
            return s.hitsOf (from, now % bar % s.lengthOf (from), 0);
        });
        accented = false;
        marks = spec.stepAccent > 0.0f ? hits.soft : 0u;
        extras.play (hits, settings.knobs[(std::size_t) spec.chance], (int) (settings.knobs[(std::size_t) spec.flam] * 0.002f * (float) sampleRate), player.currentStepSamples(), dice,
                     [this] (int v, bool grace)
        {
            if (v == spec.accent) // the first of the rows, so the others know
                accented = true;
            else
                hit (v, grace ? 0.55f : accented ? 2.0f : 1.0f, ! grace && isMarked (v)); // the light hit before a flam
        });
    }

    PatchBay bay;
    SmoothedKnobs<numKnobs> knobs; // what tick() plays from; the LEVELs here are gains
    std::array<float, numVoices> pending {};
    std::uint32_t pendingMarks = 0, marks = 0; // a bit for each voice whose hit has an accent of its own; marks: on the step now playing
    std::array<Smoother, numVoices> sends;
    SendSectionOf<TwoPoleFilter> sendSection;
    DcBlocker centre;
    SeparateOutputs apart; // the accent has none

    DrumFill autofill;
    HeldRepeats repeats;
    StepExtras extras;
    bool accented = false; // the step now playing
    std::uint32_t dice = 0x80880808u;
};
} // namespace omega
