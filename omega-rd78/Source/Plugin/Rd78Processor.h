#pragma once

#include "Audio/Rd78Engine.h"

#include <Plugin/RhythmBoxProcessor.h>

namespace omega::rd78
{
// The plugin shell for the RD-78: host parameters in, the engine's sound out.
class Rd78Processor : public omega::RhythmBoxProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::rd78;

    Rd78Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    omega::DrumSequencer& sequencer() noexcept override { return engine.sequencer(); }
    const omega::DrumSequencer& sequencer() const noexcept override { return engine.sequencer(); }
    juce::String chosenName() const override { return voiceName (chosen()); }
    SongMode songMode() const noexcept override { const int m = choiceIn (mode, numModes + 2); return m == numModes ? SongMode::play : m == numModes + 1 ? SongMode::write : SongMode::none; }
    int chosenPlace() const noexcept override { return choiceIn (instrument, numPlaces); }
    std::uint64_t chosenSteps (const omega::DrumPattern& p) const noexcept override { return stepsOf (p, chosen()); }
    void setChosenStep (int index, int step, bool on) noexcept override { setStep (engine.sequencer(), index, chosen(), step, on); }
    omega::DrumPattern madeUpPattern (std::uint32_t seed, int length, int stepsPerQuarter) const override { return randomPattern (seed, length, stepsPerQuarter); }

    int chosen() const noexcept; // the INSTRUMENT knob's Voice, by its switch, or accentRow
    static juce::String muteId (int key) { return "mute" + juce::String (key + 1); }
    bool isVarying() const noexcept { return varyingView.load (std::memory_order_relaxed); }

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    int numVoices() const noexcept override { return rd78::numVoices; }
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    Rd78Engine engine;
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, numInstrumentSwitches> instrumentSwitches {};
    std::array<std::atomic<float>*, numMutes> mutes {};
    std::atomic<float>*rhythm = nullptr, *mode = nullptr, *instrument = nullptr, *variation = nullptr, *variationAuto = nullptr, *every = nullptr,
        *fadeIn = nullptr, *fadeOut = nullptr;
    std::atomic<bool> varyingView { false };
};
} // namespace omega::rd78
