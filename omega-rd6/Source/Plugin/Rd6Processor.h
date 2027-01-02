#pragma once

#include "Audio/Rd6Engine.h"

#include <Plugin/RhythmBoxProcessor.h>

namespace omega::rd6
{
// The plugin shell for the RD-6: host parameters in, the engine's sound out.
class Rd6Processor : public omega::RhythmBoxProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::rd6;

    Rd6Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    omega::DrumSequencer& sequencer() noexcept override { return engine.sequencer(); }
    const omega::DrumSequencer& sequencer() const noexcept override { return engine.sequencer(); }
    juce::String chosenName() const override { return voiceName (chosen()); }
    std::uint64_t chosenSteps (const omega::DrumPattern& p) const noexcept override { return stepsOf (p, chosen()); }
    void setChosenStep (int index, int step, bool on) noexcept override { setStep (engine.sequencer(), index, chosen(), step, on); }
    omega::DrumPattern madeUpPattern (std::uint32_t seed, int length, int stepsPerQuarter) const override { return randomPattern (seed, length, stepsPerQuarter); }
    juce::String rhythmName (const omega::DrumPattern&) const override;
    SongMode songMode() const noexcept override { const int m = choiceIn (mode, 4); return m == 2 ? SongMode::play : m == 3 ? SongMode::write : SongMode::none; }
    int chosenPlace() const noexcept override { return choiceIn (instrument, numPlaces); }

    int chosen() const noexcept; // the INSTRUMENT knob's Voice, with SELECT, or accentRow

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override { publish (engine); }
    int numVoices() const noexcept override { return rd6::numVoices; }
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    Rd6Engine engine;
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::atomic<float>*mode = nullptr, *instrument = nullptr, *clapOnKeys = nullptr, *distortionOn = nullptr;
};
} // namespace omega::rd6
