#pragma once

#include "Audio/Seq1601Engine.h"

#include <Plugin/SequencerProcessor.h>

namespace omega::seq1601
{
namespace ids
{
inline constexpr const char* gates[numSteps] = { "gate1", "gate2", "gate3", "gate4", "gate5", "gate6", "gate7", "gate8",
                                                 "gate9", "gate10", "gate11", "gate12", "gate13", "gate14", "gate15", "gate16" };
inline constexpr const char *rows = "rows", *order = "order", *busThree = "busThree", *source = "syncSource", *divider = "syncDivider", *startMode = "startMode",
                            *step = "btnStep", *reset = "btnReset", *start = "btnStart";
}

// The plugin shell for the sequencer: no sound, only what its sockets carry and the notes it sends to the host, row A on
// channel 1 and row B on channel 2.
class Seq1601Processor : public omega::SequencerProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::sendingNotes (omega::products::seq1601);

    Seq1601Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree& state) const override { writeRunning (state); }
    void readExtraState (const juce::ValueTree& state) override { readRunning (state); }

    // Published by the audio thread each block, for the panel and the tests.
    int position (int row) const noexcept { return places[(size_t) row].load (std::memory_order_relaxed); }
    bool isRunning() const noexcept { return runs.load (std::memory_order_relaxed); }
    bool clockIsHigh() const noexcept { return clockView.load (std::memory_order_relaxed); }
    juce::String tempoKnobId() const override { return "clockRate"; }

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    bool wantsHostTempo() const noexcept override { return source->load() == (float) StepClock::fromSong; }
    omega::StereoSample tickEngine() noexcept override;
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;

    Seq1601Engine engine;
    std::array<std::atomic<float>*, numSliders> sliderParameters {};
    std::array<std::atomic<float>*, numSteps> gateParameters {};
    std::atomic<float>*rows = nullptr, *order = nullptr, *busThree = nullptr, *source = nullptr, *divider = nullptr, *startMode = nullptr,
        *stepButton = nullptr, *startButton = nullptr;

    std::array<std::atomic<int>, 2> places { 0, 0 };
    std::atomic<bool> runs { false }, clockView { false };
};
} // namespace omega::seq1601
