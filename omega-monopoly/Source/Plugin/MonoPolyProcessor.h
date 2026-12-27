#pragma once

#include "Audio/MonoPolyEngine.h"

#include <Plugin/SynthProcessor.h>

#include <juce_core/juce_core.h>

namespace omega::monopoly
{
// The ids of the host parameters that are not in the tables of knobs and choices.
namespace ids
{
inline constexpr const char *hostSync = "hostSync", *hostSteps = "hostSteps";
}

// The plugin shell for the four-oscillator synth: host parameters in, the engine's sound out, and the remembered chord kept
// in the project.
class MonoPolyProcessor : public omega::SynthProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::monopoly;

    MonoPolyProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return bay; }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    // Published by the audio thread each block, for the panel and the tests: bits 0 to 3 are the oscillators that sound,
    // then the two modulation generators' lights.
    std::uint32_t lights() const noexcept { return lightsView.load (std::memory_order_relaxed); }
    static constexpr std::uint32_t mg1Light = 16, mg2Light = 32;
    Chord chord() const noexcept { return Chord::unpacked (chordView.load (std::memory_order_relaxed)); }

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool runs) noexcept override { engine.setHostTransport (ppq, bpm, runs); }
    omega::StereoSample tickEngine() noexcept override { const float v = engine.tick(); return { v, v }; }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void applyPresetExtras (const omega::FactoryPreset&) override { offer (Chord()); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void offer (const Chord&) noexcept;

    MonoPolyEngine engine;
    omega::PatchBay bay { {}, {} }; // the original has no sockets on its front
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, numChoices> choiceParameters {};
    std::atomic<float>*hostSync = nullptr, *hostSteps = nullptr;

    // The chord crosses between threads as one number; no chord packs to 0, which stands for none waiting.
    std::atomic<std::uint32_t> lightsView { 0 }, chordView { Chord().packed() }, chordWaiting { 0 };
};
} // namespace omega::monopoly
