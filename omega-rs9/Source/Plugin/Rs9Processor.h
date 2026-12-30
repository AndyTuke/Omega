#pragma once

#include "Audio/Rs9Engine.h"
#include "Sequencer/Rs9Patterns.h"

#include <Plugin/DrumMachineProcessor.h>

#include <array>

namespace omega::rs9
{
// The plugin shell for the RS-9: host parameters in; pulses from its sockets and notes to the host out. No sound of its own.
class Rs9Processor : public omega::DrumMachineProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::sendingNotes (omega::products::rs9);

    Rs9Processor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }

    DrumSequencer& sequencer() noexcept override { return engine.sequencer(); }
    const DrumSequencer& sequencer() const noexcept override { return engine.sequencer(); }
    // Loudness::soft here is a hit with an accent, loud a plain one, as on the RD-9.
    void setStep (int pattern, int track, int step, Loudness l) noexcept override { sequencer().setHit (pattern, track, step, l != Loudness::off, l == Loudness::soft); }
    void randomise (int pattern, int track, std::uint32_t& dice) noexcept override { randomiseTrack (sequencer(), pattern, track, dice); }
    int channelOf (int track) const noexcept override { return track; }
    juce::String beatName (const DrumPattern&) const override;
    bool isOnTrigger() const noexcept override { return triggerView.load (std::memory_order_relaxed); }

protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool runs) noexcept override { engine.setHostTransport (ppq, bpm, runs); }
    omega::StereoSample tickEngine() noexcept override;
    void handleMidi (const juce::MidiMessage& m) override { sendMidiTo (engine, m); }
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    Rs9Engine engine;
    std::atomic<float>*fillChoice = nullptr, *syncRate = nullptr, *triggerTime = nullptr, *cvPlay = nullptr, *midiChannel = nullptr;
    std::atomic<bool> triggerView { false };
    struct Playing { int note = -1, channel = 10; unsigned strike = 0; }; // what each track has sent and not yet ended
    std::array<Playing, numTracks> playing {};
    int channel = 10; // read once a block
};
} // namespace omega::rs9
