#pragma once

#include "Audio/LabyrinthEngine.h"

#include <Plugin/SynthProcessor.h>

#include <array>
#include <vector>

namespace omega::labyrinth
{
// The plugin shell: host parameters in, the engine's sound out. The shared SynthProcessor runs the
// engine at twice the host rate, splits the block at MIDI events and feeds the cables; this class
// supplies the engine, its parameters, its sequencer pattern and its factory presets.
class LabyrinthProcessor : public omega::SynthProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::labyrinth;

    LabyrinthProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    // What the panel's LEDs show, published by the audio thread and read by the editor. One word per
    // bank (a row of eight LEDs): bits 0-7 step on, 8-15 a play head is here, 16-23 a write head is
    // here, 24-27 the bank's length. Plain atomics: neither thread ever waits for the other.
    std::uint32_t bankView (int bank) const noexcept { return bankViews[(size_t) bank].load (std::memory_order_relaxed); }

    // Whether the sequencers are stepping (RUN / STOP, or MIDI stop) and whether MIDI clock is driving
    // them, published each block for the panel's lights.
    bool isRunning() const noexcept { return runningView.load (std::memory_order_relaxed); }
    bool isMidiClockActive() const noexcept { return midiClockView.load (std::memory_order_relaxed); }

    // The manual's example patches (LabyrinthFactoryPresets.h). They carry a pattern and knob travel
    // rather than the shared table's parameter values, so the Labyrinth applies them itself.
    juce::StringArray getFactoryPresetNames() const override;
    void applyFactoryPreset (int index) override;

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;
    void exchangeSequencerState (bool takeLoaded);
    void loadSequencerState (const SequencerState&);

    LabyrinthEngine engine;

    // Parameter pointers, cached once at construction (never looked up per block).
    std::vector<std::atomic<float>*> knobParameters;
    std::atomic<float>*orderParameter = nullptr, *scaleParameter = nullptr, *runParameter = nullptr,
        *chainParameter = nullptr, *triggerParameter = nullptr, *unipolarParameter = nullptr,
        *hostSyncParameter = nullptr, *hostStepsParameter = nullptr, *resetRecallsParameter = nullptr, *driftParameter = nullptr, *smoothParameter = nullptr;
    std::array<std::atomic<float>*, 2> bitFlipParameters {};

    void publishPanelView() noexcept;
    std::array<std::atomic<std::uint32_t>, 2> bankViews {};
    std::atomic<bool> runningView { true }, midiClockView { false };

    // The sequencers' pattern crosses between the audio thread and the host's save and load. Neither
    // side ever waits: the audio thread only tries the lock and skips a block's exchange if it is held.
    mutable juce::SpinLock stateLock;
    SequencerState publishedState;
    SequencerState incomingState;
    bool hasIncomingState = false;
};
} // namespace omega::labyrinth
