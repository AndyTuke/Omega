#pragma once

#include "Audio/Pro1Engine.h"

#include <Plugin/SynthProcessor.h>

#include <juce_core/juce_core.h>

namespace omega::pro1
{
// The ids of the host parameters that are neither knobs nor in the tables of switches.
namespace ids
{
inline constexpr const char *oscAOctave = "oscAOctave", *oscBOctave = "oscBOctave", *bank = "sequencer", *arpeggio = "arpeggio",
                            *hostSync = "hostSync", *hostSteps = "hostSteps";
}

// The plugin shell for the one-voice synth: host parameters in, the engine's sound out, and the sequencer's two banks kept
// in the project.
class Pro1Processor : public omega::SynthProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::pro1;

    Pro1Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;
    juce::StringArray playersOwn() const override { return { "notes" }; }

    // Published by the audio thread each block, for the panel and the tests.
    bool gateIsOn() const noexcept { return gateView.load (std::memory_order_relaxed); }
    int playingStep() const noexcept { return stepView.load (std::memory_order_relaxed); }
    NoteMemory savedNotes() const;

protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { const float v = engine.tick(); return { v, v }; }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;
    void exchangeNotes();

    Pro1Engine engine;
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, numSwitches> switchParameters {};
    std::array<std::atomic<float>*, numDestinations> destinationParameters {};
    std::atomic<float>*oscAOctave = nullptr, *oscBOctave = nullptr, *bank = nullptr, *arpeggio = nullptr, *hostSync = nullptr, *hostSteps = nullptr;

    std::atomic<bool> gateView { false };
    std::atomic<int> stepView { -1 };

    // The notes cross between the audio thread and the host's save and load. Neither side ever
    // waits: the audio thread only tries the lock and skips a block's exchange if it is held.
    mutable juce::SpinLock notesLock;
    NoteMemory publishedNotes = startingNotes(), incomingNotes;
    bool hasIncomingNotes = false;
    unsigned publishedEdits = ~0u;
};
} // namespace omega::pro1
