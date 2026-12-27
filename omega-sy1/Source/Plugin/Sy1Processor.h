#pragma once

#include "Audio/Sy1Engine.h"

#include <Plugin/SynthProcessor.h>

#include <array>

namespace omega::sy1
{
// The plugin shell for the two-channel percussion synthesizer: host parameters in, the engine's sound out.
class Sy1Processor : public omega::SynthProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::sy1;

    Sy1Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    // What the panel's lights show, published by the audio thread each block.
    bool isSounding (int channel) const noexcept { return soundLights[(size_t) channel].load (std::memory_order_relaxed); }
    bool isLfoHigh (int channel) const noexcept { return lfoLights[(size_t) channel].load (std::memory_order_relaxed); }

    // "ch.<n>.<name>", the channels counting from 1 as on the panel.
    static juce::String channelId (int channel, const char* name) { return "ch." + juce::String (channel + 1) + "." + name; }

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void setHostTransport (double, double, bool) noexcept override {} // nothing in it keeps time
    omega::StereoSample tickEngine() noexcept override
    {
        const float mono = engine.tick();
        return { mono, mono };
    }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;

    Sy1Engine engine;
    std::vector<std::atomic<float>*> knobParameters;
    struct SwitchParameters { std::atomic<float>*mode = nullptr, *sweep = nullptr, *lfo = nullptr, *sampleHold = nullptr; };
    std::array<SwitchParameters, numChannels> switches;
    std::atomic<float>* midiNotes = nullptr;

    std::array<std::atomic<bool>, numChannels> soundLights {}, lfoLights {};
};
} // namespace omega::sy1
