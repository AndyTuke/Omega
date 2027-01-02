#pragma once

#include <Audio/BassLineEngine.h>
#include <Plugin/SynthProcessor.h>

#include <juce_core/juce_core.h>

namespace omega::bassline
{
namespace ids { inline constexpr const char* start = "btnStart"; }

// The plugin shell of the bass line machines: host parameters in, the engine's sound out, and all its patterns and tracks
// kept in the project. The keys of its panel go to the sequencer through a queue, and its lights come back as one number.
class BassLineProcessor : public omega::SynthProcessor
{
public:
    BassLineProcessor (const omega::ProductInfo&, const juce::Identifier& stateType, Model);

    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;
    juce::StringArray playersOwn() const override { return { "patterns" }; }
    Model model() const noexcept { return kind; }

    // Message thread: a key of the panel goes down, or up.
    void press (int key) noexcept { send (key + 1); }
    void release (int key) noexcept { send (-key - 1); }

    // Published by the audio thread each block, for the panel and the tests.
    std::uint32_t lights (bool blink) const noexcept { return (blink ? lightsOn : lightsOff).load (std::memory_order_relaxed); }
    bool keysChoosePatterns() const noexcept { return choosing.load (std::memory_order_relaxed); }
    int playingStep() const noexcept { return stepView.load (std::memory_order_relaxed); } // -1: not playing
    bool gateIsOn() const noexcept { return gateView.load (std::memory_order_relaxed); }
    float envelope (bool accentedOnes) const noexcept { return accentedOnes == accentView.load (std::memory_order_relaxed) ? envelopeView.load (std::memory_order_relaxed) : 0.0f; }
    Memory savedMemory() const;

    // Where a waveform's choice is on this machine's switch.
    static int waveAt (Model m, int position) noexcept { return m == modded ? waveSquare - position : position == 0 ? waveSaw : waveSquare; }

protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool runs) noexcept override { engine.setHostTransport (ppq, bpm, runs); }
    omega::StereoSample tickEngine() noexcept override { const float v = engine.tick(); return { v, v }; }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    bool wantsHostTempo() const noexcept override
    {
        const auto* source = choiceParameters[clockSource];
        return source != nullptr && juce::roundToInt (source->load()) == 1; // USB (Song)
    }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout (Model);
    void send (int event) noexcept;
    void exchangeMemory();

    Model kind;
    BassLineEngine engine;
    std::array<std::atomic<float>*, numKnobs> knobParameters {}; // null for what this machine has not got
    std::array<std::atomic<float>*, numChoices> choiceParameters {};

    // From the panel to the audio thread, one writer and one reader. When it is full a key is lost, never the queue.
    std::array<std::atomic<int>, 64> events {};
    std::atomic<unsigned> eventsIn { 0 }, eventsOut { 0 };

    std::atomic<std::uint32_t> lightsOn { 0 }, lightsOff { 0 };
    std::atomic<bool> choosing { true }, gateView { false }, accentView { false };
    std::atomic<int> stepView { -1 };
    std::atomic<float> envelopeView { 0.0f };

    // The patterns cross between the audio thread and the host's save and load. Neither side ever waits: the audio thread
    // only tries the lock and skips a block's exchange if it is held.
    mutable juce::SpinLock memoryLock;
    Memory publishedMemory = startingMemory(), incomingMemory;
    bool hasIncoming = false;
    unsigned publishedEdits = ~0u;
};
} // namespace omega::bassline
