#pragma once

#include "Audio/LabyrinthEngine.h"

#include <Plugin/ProcessorBase.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <memory>
#include <vector>

namespace omega::labyrinth
{
// The plugin shell: host parameters in, the engine's sound out. The engine runs at twice the
// host rate (folding, saturation and audio-rate patching all make aliasing), then is decimated.
class LabyrinthProcessor : public omega::ProcessorBase
{
public:
    LabyrinthProcessor();

    void prepareToPlay (double sampleRate, int maxBlockSize) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;

    // What the panel's LEDs show, published by the audio thread and read by the editor. One word per
    // bank (a row of eight LEDs): bits 0-7 step on, 8-15 a play head is here, 16-23 a write head is
    // here, 24-27 the bank's length. Plain atomics: neither thread ever waits for the other.
    std::uint32_t bankView (int bank) const noexcept { return bankViews[(size_t) bank].load (std::memory_order_relaxed); }

    // Whether the sequencers are stepping (RUN / STOP, or MIDI stop) and whether MIDI clock is driving
    // them, published each block for the panel's lights.
    bool isRunning() const noexcept { return runningView.load (std::memory_order_relaxed); }
    bool isMidiClockActive() const noexcept { return midiClockView.load (std::memory_order_relaxed); }

    // The manual's example patches (LabyrinthFactoryPresets.h).
    juce::StringArray getFactoryPresetNames() const override;
    void applyFactoryPreset (int index) override;

protected:
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;
    void pressButtonsThatWerePushed();
    void exchangeSequencerState();
    void loadSequencerState (const SequencerState&);

    LabyrinthEngine engine;

    // Parameter pointers, cached once at construction (never looked up per block).
    std::vector<std::atomic<float>*> knobParameters, cableParameters;
    std::atomic<float>*orderParameter = nullptr, *scaleParameter = nullptr, *runParameter = nullptr,
        *chainParameter = nullptr, *triggerParameter = nullptr, *unipolarParameter = nullptr,
        *hostSyncParameter = nullptr, *hostStepsParameter = nullptr, *resetRecallsParameter = nullptr, *driftParameter = nullptr;
    std::array<std::atomic<float>*, 2> bitFlipParameters {};

    // Momentary buttons: a press is a parameter going from off to on.
    static constexpr int numButtons = 9;
    std::array<std::atomic<float>*, numButtons> buttonParameters {};
    std::array<bool, numButtons> buttonWasOn {};

    void publishPanelView() noexcept;
    std::array<std::atomic<std::uint32_t>, 2> bankViews {};
    std::atomic<bool> runningView { true }, midiClockView { false };

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::AudioBuffer<float> silence, mono;

    // The sequencers' pattern crosses between the audio thread and the host's save and load. Neither
    // side ever waits: the audio thread only tries the lock and skips a block's exchange if it is held.
    mutable juce::SpinLock stateLock;
    SequencerState publishedState;
    SequencerState incomingState;
    bool hasIncomingState = false;
};
} // namespace omega::labyrinth
