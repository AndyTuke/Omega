#pragma once

#include "Audio/SubharmoniconEngine.h"

#include <Plugin/SynthProcessor.h>

namespace omega::subharmonicon
{
// The plugin shell for the polyrhythmic synth: host parameters in, the engine's sound out.
class SubharmoniconProcessor : public omega::SynthProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::subharmonicon;

    SubharmoniconProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree& state) const override { writeRunning (state); }
    void readExtraState (const juce::ValueTree& state) override { readRunning (state); }

    // What the panel's lights show, published by the audio thread each block: bits 0-3 are
    // sequencer 1's step, bits 4-7 sequencer 2's.
    std::uint32_t stepLights() const noexcept { return stepView.load (std::memory_order_relaxed); }
    bool isPlaying() const noexcept { return playingView.load (std::memory_order_relaxed); }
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

    SubharmoniconEngine engine;
    std::vector<std::atomic<float>*> knobParameters;
    std::atomic<float>*wave1 = nullptr, *wave2 = nullptr, *quantize = nullptr, *seqOct = nullptr, *egMode = nullptr,
        *triggerButton = nullptr, *resetButton = nullptr, *xorLogic = nullptr, *drift = nullptr, *hostSync = nullptr, *smooth = nullptr,
        *hostSteps = nullptr;
    std::atomic<float>* assignParameters[numSequencers][numAssigns] {};
    std::atomic<float>* rhythmParameters[numRhythms][numSequencers] {};

    std::atomic<std::uint32_t> stepView { 0 };
    std::atomic<bool> playingView { false }, midiClockView { false };
};
} // namespace omega::subharmonicon
