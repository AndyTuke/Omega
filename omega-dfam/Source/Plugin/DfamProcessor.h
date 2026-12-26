#pragma once

#include "Audio/DfamEngine.h"

#include <Plugin/SynthProcessor.h>

namespace omega::dfam
{
// The plugin shell for the percussion synth: host parameters in, the engine's sound out.
class DfamProcessor : public omega::SynthProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::dfam;

    DfamProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    // What the panel's lights show, published by the audio thread each block.
    int currentStep() const noexcept { return stepView.load (std::memory_order_relaxed); }
    bool isRunning() const noexcept { return runningView.load (std::memory_order_relaxed); }
    bool isMidiClockActive() const noexcept { return midiClockView.load (std::memory_order_relaxed); }

protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;

    DfamEngine engine;
    std::vector<std::atomic<float>*> knobParameters;
    std::atomic<float>*vco1Wave = nullptr, *vco2Wave = nullptr, *hardSync = nullptr, *vcfMode = nullptr, *vcaAttack = nullptr,
        *seqPitchMod = nullptr, *run = nullptr, *hostSync = nullptr, *smooth = nullptr, *hostSteps = nullptr;

    std::atomic<int> stepView { 0 };
    std::atomic<bool> runningView { true }, midiClockView { false };
};
} // namespace omega::dfam
