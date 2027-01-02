#pragma once

#include "Audio/Rd9Engine.h"

#include <Plugin/DrumMachineProcessor.h>

namespace omega::rd9
{
// The plugin shell for the RD-9: host parameters in, the engine's sound out.
class Rd9Processor : public omega::DrumMachineProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::rd9;

    Rd9Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    DrumSequencer& sequencer() noexcept override { return engine.sequencer(); }
    const DrumSequencer& sequencer() const noexcept override { return engine.sequencer(); }
    // Loudness::soft here is a hit with an accent of its own, loud a plain one.
    void setStep (int pattern, int voice, int step, Loudness l) noexcept override { sequencer().setHit (pattern, voice, step, l != Loudness::off, l == Loudness::soft && voice != accent); }
    void randomise (int pattern, int voice, std::uint32_t& dice) noexcept override { randomiseVoice (sequencer(), pattern, voice, dice); }
    int channelOf (int voice) const noexcept override { return voice; }
    juce::String beatName (const DrumPattern&) const override;

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override
    {
        const float m = engine.tick();
        return { m, m };
    }
    void handleMidi (const juce::MidiMessage& m) override { sendMidiTo (engine, m); }
    void endBlock() override { publish (engine); }
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    Rd9Engine engine;
    std::atomic<float>* fillChoice = nullptr;
};
} // namespace omega::rd9
