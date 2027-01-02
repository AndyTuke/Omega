#pragma once

#include "Audio/MiniPopsEngine.h"

#include <Plugin/RhythmBoxProcessor.h>

namespace omega::minipops7
{
// The plugin shell for the rhythm box: host parameters in, the engine's sound out.
class MiniPopsProcessor : public omega::RhythmBoxProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::minipops7;

    MiniPopsProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    omega::DrumSequencer& sequencer() noexcept override { return engine.sequencer(); }
    const omega::DrumSequencer& sequencer() const noexcept override { return engine.sequencer(); }
    juce::String chosenName() const override { return instruments[(size_t) chosen()].name; }
    std::uint64_t chosenSteps (const omega::DrumPattern& p) const noexcept override { return stepsOf (p, chosen()); }
    void setChosenStep (int index, int step, bool on) noexcept override { setStep (engine.sequencer(), index, chosen(), step, on); }
    omega::DrumPattern madeUpPattern (std::uint32_t seed, int length, int stepsPerQuarter) const override { return randomPattern (seed, length, stepsPerQuarter); }
    juce::String rhythmName (const omega::DrumPattern&) const override;
    SongMode songMode() const noexcept override { const int m = choiceIn (mode, 4); return m == 2 ? SongMode::play : m == 3 ? SongMode::write : SongMode::none; }
    int chosenPlace() const noexcept override { return chosen(); }

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override { publish (engine); }
    int numVoices() const noexcept override { return minipops7::numVoices; }
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    int chosen() const noexcept { return choiceIn (instrument, numInstruments); }

    MiniPopsEngine engine;
    std::vector<std::atomic<float>*> knobParameters;
    std::atomic<float>*instrument = nullptr, *variant = nullptr, *distortionOn = nullptr, *mode = nullptr;
};
} // namespace omega::minipops7
