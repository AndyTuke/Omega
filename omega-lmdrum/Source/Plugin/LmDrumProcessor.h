#pragma once

#include "Audio/LmDrumEngine.h"

#include <Plugin/DrumMachineProcessor.h>

namespace omega::lmdrum
{
// The plugin shell for the sampled drum machine: host parameters in, the engine's stereo sound out.
class LmDrumProcessor : public omega::DrumMachineProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::lmdrum;

    LmDrumProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    DrumSequencer& sequencer() noexcept override { return engine.sequencer(); }
    const DrumSequencer& sequencer() const noexcept override { return engine.sequencer(); }
    void setStep (int pattern, int voice, int step, Loudness l) noexcept override { lmdrum::setStep (sequencer(), pattern, voice, step, l); }
    void randomise (int pattern, int voice, std::uint32_t& dice) noexcept override { randomiseVoice (sequencer(), pattern, voice, dice); }
    int channelOf (int voice) const noexcept override { return lmdrum::channelOf (voice); }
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

    LmDrumEngine engine;
};
} // namespace omega::lmdrum
