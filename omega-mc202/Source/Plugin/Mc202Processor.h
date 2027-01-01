#pragma once

#include "Audio/Mc202Engine.h"

#include <Plugin/RecorderProcessor.h>

#include <juce_core/juce_core.h>

namespace omega::mc202
{
inline constexpr const char* hostSyncId = "hostSync";

// The plugin shell of the MicroComposer: host parameters and the window's keys in, its voice out, and the channel the voice
// does not play as notes to the host. What it remembers is kept in the project.
class Mc202Processor : public omega::RecorderProcessor<Mc202Engine, Settings, Memory, Key>
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::sendingNotes (omega::products::mc202);
    static constexpr int notesOutChannel = 2; // the MIDI channel of those notes

    Mc202Processor();

    juce::AudioProcessorEditor* createEditor() override;

    // What there is to see.
    Display5 display() const noexcept;
    bool startLampIsLit() const noexcept { return (view.load (std::memory_order_relaxed) >> 46 & 1) != 0; }
    int playingNote() const noexcept { return (int) (view.load (std::memory_order_relaxed) >> 48 & 0xfff) - 1; }
    bool lfoLampIsLit() const noexcept { return (view.load (std::memory_order_relaxed) >> 47 & 1) != 0; }

protected:
    void prepareEngine (double engineSampleRate) override;
    omega::StereoSample tickEngine() noexcept override;
    void handleMidi (const juce::MidiMessage&) override;
    Settings readSettings() const override;
    void publish() noexcept override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, numChoices> choiceParameters {};
    std::atomic<float>* hostSync = nullptr;

    std::atomic<std::uint64_t> view { 0 }; // the display's five characters, a byte each, then its marks, the two lamps and the note playing
    int noteOut = -1;
};
} // namespace omega::mc202
