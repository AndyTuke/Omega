#pragma once

#include "Audio/Mother32Engine.h"

#include <Plugin/SynthProcessor.h>

#include <juce_core/juce_core.h>

namespace omega::mother32
{
// The id of the host parameter behind each panel button; a press is the parameter going on.
const char* buttonId (PanelButton) noexcept;

// The plugin shell for the semi-modular mono synth: host parameters in, the engine's sound out, and
// the sequencer's patterns kept in the project.
class Mother32Processor : public omega::SynthProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::mother32;

    Mother32Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    // What the panel shows, published by the audio thread each block (see the engine's view words).
    std::uint32_t viewWord0() const noexcept { return view0.load (std::memory_order_relaxed); }
    std::uint32_t viewWord1() const noexcept { return view1.load (std::memory_order_relaxed); }
    bool lfoIsPositive() const noexcept { return lfoView.load (std::memory_order_relaxed); }
    bool isMidiClockActive() const noexcept { return midiClockView.load (std::memory_order_relaxed); }

protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;
    void exchangeSequencerState();

    Mother32Engine engine;
    std::vector<std::atomic<float>*> knobParameters;
    std::atomic<float>*vcoWave = nullptr, *vcoModSource = nullptr, *vcoModDest = nullptr, *vcfMode = nullptr,
        *vcfModSource = nullptr, *vcfModPolarity = nullptr, *lfoWave = nullptr, *sustain = nullptr, *vcaMode = nullptr,
        *tempoInput = nullptr, *assign = nullptr, *hostSync = nullptr, *smooth = nullptr, *hostSteps = nullptr, *shift = nullptr, *holdButton = nullptr;

    std::atomic<std::uint32_t> view0 { 0 }, view1 { 0 };
    std::atomic<bool> lfoView { false }, midiClockView { false };

    // The patterns cross between the audio thread and the host's save and load. Neither side ever
    // waits: the audio thread only tries the lock and skips a block's exchange if it is held.
    mutable juce::SpinLock stateLock;
    SequencerState publishedState;
    SequencerState incomingState;
    bool hasIncomingState = false;
    unsigned publishedEdits = ~0u;
};
} // namespace omega::mother32
