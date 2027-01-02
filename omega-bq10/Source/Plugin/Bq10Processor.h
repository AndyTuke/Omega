#pragma once

#include "Audio/Bq10Engine.h"

#include <Plugin/SequencerProcessor.h>

namespace omega::bq10
{
namespace ids
{
inline constexpr const char* ranges[numRows] = { "rangeA", "rangeB", "rangeC" };
inline constexpr const char* processors[2] = { "processor1", "processor2" };
inline constexpr const char *mode = "mode", *source = "syncSource", *divider = "syncDivider", *triggerLevel = "triggerLevel", *step = "btnStep", *start = "btnStart";
}

// The plugin shell for the sequencer: no sound, only what its sockets carry and the notes it sends to the host. Rows A and
// B go out on channels 1 and 2 when they run apart, and both on channel 1 when they take turns.
class Bq10Processor : public omega::SequencerProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::sendingNotes (omega::products::bq10);

    Bq10Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree& state) const override { writeRunning (state); }
    void readExtraState (const juce::ValueTree& state) override { readRunning (state); }

    // Published by the audio thread each block, for the panel and the tests.
    int column() const noexcept { return columnView.load (std::memory_order_relaxed); }
    bool rowIsOn (int row) const noexcept { return ((rowsView.load (std::memory_order_relaxed) >> row) & 1) != 0; }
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

    Bq10Engine engine;
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, numRows> rangeParameters {};
    std::array<std::atomic<float>*, 2> processorParameters {};
    std::atomic<float>*mode = nullptr, *source = nullptr, *divider = nullptr, *triggerLevel = nullptr, *stepButton = nullptr;

    std::atomic<int> columnView { 0 }, rowsView { 5 };
    std::atomic<bool> runs { false }, clockView { false };
};
} // namespace omega::bq10
