#pragma once

#include "Plugin/SynthProcessor.h"

#include <Sequencer/MotionSequencer.h>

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
    bool doubleSequence (int index) noexcept { return machine->doublePattern (index); }
    void edited() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); } // there is something to save
    virtual int shownSequence() const noexcept; // the one the panel is about
    int playingStep() const noexcept { return stepView.load (std::memory_order_relaxed); } // -1: not playing
    void hitPad (int pad) noexcept { pads.fetch_or (1u << pad, std::memory_order_relaxed); }

protected:
    static void addSequenceParameters (juce::AudioProcessorValueTreeState::ParameterLayout&, int numSequences);
    void attach (MotionSequencer&); // the engine's, first thing in the product's constructor

    // Audio thread, in readPanel. Without the shuffle.
    MotionSequencer::Settings sequenceSettings() noexcept;
    int chosenSequence() const noexcept { return juce::jlimit (0, 31, juce::roundToInt (sequence->load())); }
    // The parameters whose turns are to be recorded, and which knob of which of the sequencer's voices each is.
    struct MotionKnob { juce::String id; int voice, knob; };
    void cacheMotionKnobs (const std::vector<MotionKnob>&);
    void recordTurns() noexcept;
    std::uint32_t takePads() noexcept { return pads.exchange (0, std::memory_order_relaxed); }

    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { machine->drums().setHostTransport (ppq, bpm, playing); }
    bool handleClock (const juce::MidiMessage&) noexcept; // true if it was a clock, a start or a stop
    void endBlock() override { stepView.store (machine->playingStep(), std::memory_order_relaxed); }

private:
    MotionSequencer* machine = nullptr;
    std::atomic<float>*sequence = nullptr, *run = nullptr, *hostSync = nullptr, *record = nullptr, *syncRate = nullptr;
    struct Watched { juce::RangedAudioParameter* parameter; int voice, knob; float seen; };
    std::vector<Watched> knobs;
    std::uint32_t loadsSeen = 0;
    bool seenAny = false;
    std::atomic<int> stepView { -1 };
    std::atomic<std::uint32_t> pads { 0 };
};
} // namespace omega
