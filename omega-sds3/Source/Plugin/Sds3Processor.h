#pragma once

#include "Audio/Sds3Engine.h"

#include <Plugin/SynthProcessor.h>

#include <array>

namespace omega::sds3
{
// The plugin shell for the four-channel drum synth: host parameters in, the engine's sound out.
class Sds3Processor : public omega::SynthProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::sds3;

    Sds3Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    // What the panel's lights show, published by the audio thread each block.
    bool isDrumSounding (int drum) const noexcept { return drumLights[(size_t) drum].load (std::memory_order_relaxed); }
    bool isLfoHigh() const noexcept { return lfoLight.load (std::memory_order_relaxed); }

    // "drum.<n>.<name>", the channels counting from 1 as on the panel.
    static juce::String drumId (int drum, const char* name) { return "drum." + juce::String (drum + 1) + "." + name; }

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void setHostTransport (double, double, bool) noexcept override {} // nothing in it keeps time
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;

    Sds3Engine engine;
    std::vector<std::atomic<float>*> knobParameters;
    struct DrumParameters { std::atomic<float>*mic = nullptr, *bendDirection = nullptr, *lfo = nullptr, *run = nullptr; };
    std::array<DrumParameters, numDrums> drums;
    std::atomic<float>*lfoRange = nullptr, *lfoShape = nullptr, *lfoOn = nullptr, *runOn = nullptr;

    std::array<std::atomic<bool>, numDrums> drumLights {};
    std::atomic<bool> lfoLight { false };
};
} // namespace omega::sds3
