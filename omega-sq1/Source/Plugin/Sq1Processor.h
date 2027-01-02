#pragma once

#include "Audio/Sq1Engine.h"

#include <Plugin/SequencerProcessor.h>

namespace omega::sq1
{
namespace ids
{
inline constexpr const char* ranges[numRows] = { "rangeA", "rangeB" };
inline constexpr const char* behaviours[numRows] = { "behaviorA", "behaviorB" };
inline constexpr const char* transpose[numRows] = { "transposeA", "transposeB" };
inline constexpr const char* scales[numCustomScales] = { "scale1", "scale2", "scale3", "scale4" };
inline constexpr const char *mode = "mode", *speeds = "seqSpeed", *gatePolarity = "gatePolarity", *syncPolarity = "syncPolarity", *tempoSource = "tempoSource",
                            *sendNotes = "sendNotes", *midiTransport = "midiTransport", *channel = "midiChannel", *start = "btnStart", *jump = "stepJump";
enum StepSwitch { gate, active, slide, numStepSwitches }; // what the step keys switch
inline constexpr const char* stepSwitches[numStepSwitches][stepCount] =
{
    { "gateA1", "gateA2", "gateA3", "gateA4", "gateA5", "gateA6", "gateA7", "gateA8",
      "gateB1", "gateB2", "gateB3", "gateB4", "gateB5", "gateB6", "gateB7", "gateB8" },
    { "activeA1", "activeA2", "activeA3", "activeA4", "activeA5", "activeA6", "activeA7", "activeA8",
      "activeB1", "activeB2", "activeB3", "activeB4", "activeB5", "activeB6", "activeB7", "activeB8" },
    { "slideA1", "slideA2", "slideA3", "slideA4", "slideA5", "slideA6", "slideA7", "slideA8",
      "slideB1", "slideB2", "slideB3", "slideB4", "slideB5", "slideB6", "slideB7", "slideB8" },
};
}

// The plugin shell for the sequencer: no sound, only what its sockets carry and the notes it sends to the host. Row A is on
// the MIDI channel set, row B on the one after it; one line through both is on row A's.
class Sq1Processor : public omega::SequencerProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::sendingNotes (omega::products::sq1);

    Sq1Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree& state) const override { writeRunning (state); }
    void readExtraState (const juce::ValueTree& state) override { readRunning (state); }

    // Published by the audio thread each block, for the panel and the tests.
    unsigned litSteps() const noexcept { return stepsView.load (std::memory_order_relaxed); }
    bool isRunning() const noexcept { return runs.load (std::memory_order_relaxed); }
    juce::String tempoKnobId() const override { return "speed"; }

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    bool wantsHostTempo() const noexcept override { return tempoSource->load() > 0.5f; }
    omega::StereoSample tickEngine() noexcept override;
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;
    int channelOf (int row) const noexcept { return (channelNow - 1 + row) % 16 + 1; }

    Sq1Engine engine;
    using Value = std::atomic<float>*;
    std::array<Value, numKnobs> knobParameters {};
    std::array<std::array<Value, stepCount>, ids::numStepSwitches> stepParameters {};
    std::array<Value, numRows> rangeParameters {}, behaviourParameters {}, transposeParameters {};
    std::array<Value, numCustomScales> scaleParameters {};
    Value mode = nullptr, speeds = nullptr, gatePolarity = nullptr, syncPolarity = nullptr, tempoSource = nullptr, sendNotes = nullptr, midiTransport = nullptr,
          channel = nullptr, jump = nullptr;
    int channelNow = 1, jumpWas = -1; // -1: one already pressed when playback starts is not a new press
    bool sendsNotes = true, followsTransport = true;

    std::atomic<unsigned> stepsView { 0x101 };
    std::atomic<bool> runs { false };
};
} // namespace omega::sq1
