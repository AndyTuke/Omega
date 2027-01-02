#pragma once

#include "Audio/BmxEngine.h"

#include <Plugin/DrumMachineProcessor.h>

namespace omega::bmx
{
// The plugin shell for the BMX: host parameters in, the engine's stereo sound out.
class BmxProcessor : public omega::DrumMachineProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::bmx;

    BmxProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    DrumSequencer& sequencer() noexcept override { return engine.sequencer(); }
    const DrumSequencer& sequencer() const noexcept override { return engine.sequencer(); }
    void setStep (int pattern, int voice, int step, Loudness l) noexcept override { bmx::setStep (sequencer(), pattern, voice, step, l); }
    void randomise (int pattern, int voice, std::uint32_t& dice) noexcept override { randomiseVoice (sequencer(), pattern, voice, dice); }
    int channelOf (int voice) const noexcept override { return cardOf (voice); }
    juce::String beatName (const DrumPattern&) const override;

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override { readPanelInto (engine, Settings()); }
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage& m) override { sendMidiTo (engine, m); }
    void endBlock() override { publish (engine); }
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    BmxEngine engine;
};
} // namespace omega::bmx
