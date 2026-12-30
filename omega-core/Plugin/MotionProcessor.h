#pragma once

#include "Plugin/SynthProcessor.h"

#include <Sequencer/MotionSequencer.h>

#include <bit>
#include <utility>

namespace omega
{
// The plugin shell of an instrument played by a MotionSequencer, which its engine owns: the host's transport and MIDI clock,
// the parameters every such machine has, and what its window reads and changes.
class MotionProcessor : public SynthProcessor
{
public:
    using SynthProcessor::SynthProcessor;

    // ---- For the window. The patterns and the motion can be read and written at any time.
    DrumSequencer& sequencer() noexcept { return machine->patterns(); }
    const DrumSequencer& sequencer() const noexcept { return machine->patterns(); }
    MotionMemory& motion() noexcept { return machine->motion(); }
    const MotionMemory& motion() const noexcept { return machine->motion(); }
    int endLaneOf (int knob) const noexcept { return machine->motions().endLaneOf (knob); }
    void copySequence (int from, int to) noexcept { machine->copyPattern (from, to); }
    void shiftSequence (int index, int way) noexcept { machine->shiftPattern (index, way); }
    bool doubleSequence (int index) noexcept { return machine->doublePattern (index); }
    void edited() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); } // there is something to save
    virtual int shownSequence() const noexcept; // the one the panel is about
    int playingStep() const noexcept { return stepView.load (std::memory_order_relaxed); } // -1: not playing
    void hitPad (int pad) noexcept { pads.fetch_or (1u << pad, std::memory_order_relaxed); }
    // The window's keyboard holds one note at a time.
    void holdKey (int note) noexcept { keyDown.store (note, std::memory_order_relaxed); keyPresses.fetch_add (1, std::memory_order_release); }
    void latchKey (int note) noexcept { latched[(size_t) (note / 64 & 1)].fetch_xor (std::uint64_t { 1 } << note % 64, std::memory_order_relaxed); } // held until it is latched again: chords
    void letGoOfLatched() noexcept { latched[0].store (0, std::memory_order_relaxed); latched[1].store (0, std::memory_order_relaxed); }
    bool isLatched (int note) const noexcept { return (latched[(size_t) (note / 64 & 1)].load (std::memory_order_relaxed) >> note % 64 & 1) != 0; }
    void setErasing (bool on) noexcept { erasing.store (on, std::memory_order_relaxed); } // while it plays, every step it comes to is emptied
    bool isErasing() const noexcept { return erasing.load (std::memory_order_relaxed); }
    void letGoOfKeys() noexcept { keyDown.store (-1, std::memory_order_relaxed); }
    bool isSounding (int note) const noexcept { return (soundingNotes[(size_t) (note / 64 & 1)].load (std::memory_order_relaxed) >> note % 64 & 1) != 0; }

protected:
    static void addSequenceParameters (juce::AudioProcessorValueTreeState::ParameterLayout&, int numSequences, bool startsWithSteps = true); // on the keys, or as a keyboard
    // For one that writes notes down as they were played, and can play its sequence at half or a quarter of the tempo.
    static void addFluxParameters (juce::AudioProcessorValueTreeState::ParameterLayout&);
    static void addWarpParameter (juce::AudioProcessorValueTreeState::ParameterLayout&); // steps left out make the others longer
    // For one that plays several sequences after another: from the chosen one to this one, round and round.
    static void addChainParameter (juce::AudioProcessorValueTreeState::ParameterLayout&, int numSequences);
    void attach (MotionSequencer&); // the engine's, first thing in the product's constructor

    // Audio thread, in readPanel. Without the shuffle.
    MotionSequencer::Settings sequenceSettings() noexcept;
    int chosenSequence() const noexcept { return juce::jlimit (0, 31, juce::roundToInt (sequence->load())); }
    // The parameters whose turns are to be recorded, and which knob of which of the sequencer's voices each is.
    struct MotionKnob { juce::String id; int voice, knob; };
    void cacheMotionKnobs (const std::vector<MotionKnob>&);
    void recordTurns() noexcept;
    std::uint32_t takePads() noexcept { return pads.exchange (0, std::memory_order_relaxed); }
    // What the window's keyboard has done since the last block: play (note, true) and play (note, false).
    template <typename Play>
    void takeKeys (Play&& play) noexcept
    {
        const auto presses = keyPresses.load (std::memory_order_acquire);
        const int now = keyDown.load (std::memory_order_relaxed);
        if (keyHeld >= 0 && (now != keyHeld || presses != pressesSeen))
            play (std::exchange (keyHeld, -1), false);
        if (presses != std::exchange (pressesSeen, presses) && now >= 0)
            play (keyHeld = now, true);
        for (size_t half = 0; half < latched.size(); ++half)
        {
            const auto wanted = latched[half].load (std::memory_order_relaxed);
            for (auto changed = wanted ^ std::exchange (latchedSeen[half], wanted); changed != 0; changed &= changed - 1)
            {
                const int bit = std::countr_zero (changed);
                play ((int) half * 64 + bit, (wanted >> bit & 1) != 0);
            }
        }
    }
    void showSounding (std::uint64_t low, std::uint64_t high) noexcept // a bit for each MIDI note
    {
        soundingNotes[0].store (low, std::memory_order_relaxed);
        soundingNotes[1].store (high, std::memory_order_relaxed);
    }

    void rejoinHost() noexcept override { machine->drums().rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { machine->drums().setHostTransport (ppq, bpm, playing); }
    bool handleClock (const juce::MidiMessage&) noexcept; // true if it was a clock, a start or a stop
    void endBlock() override { stepView.store (machine->playingStep(), std::memory_order_relaxed); }

private:
    MotionSequencer* machine = nullptr;
    std::atomic<float>*sequence = nullptr, *run = nullptr, *hostSync = nullptr, *record = nullptr, *syncRate = nullptr, *chainTo = nullptr, *flux = nullptr, *smooth = nullptr, *divide = nullptr, *warp = nullptr;
    int chainFrom = -1, chainEnd = -1;
    struct Watched { juce::RangedAudioParameter* parameter; int voice, knob; float seen; };
    std::vector<Watched> knobs;
    std::uint32_t loadsSeen = 0;
    bool seenAny = false;
    std::atomic<int> stepView { -1 };
    std::atomic<std::uint32_t> pads { 0 }, keyPresses { 0 };
    std::atomic<int> keyDown { -1 };
    std::array<std::atomic<std::uint64_t>, 2> soundingNotes {};
    std::array<std::atomic<std::uint64_t>, 2> latched {};
    std::array<std::uint64_t, 2> latchedSeen {}; // audio thread
    std::atomic<bool> erasing { false };
    int keyHeld = -1;               // audio thread
    std::uint32_t pressesSeen = 0;
};
} // namespace omega
