#pragma once

#include "Audio/DrumtraksEngine.h"

#include <Persistence/StateHandOff.h>
#include <Plugin/SynthProcessor.h>
#include <Sequencer/ActionQueue.h>
#include <Sequencer/KeyMove.h>

#include <juce_core/juce_core.h>

namespace omega::drumtraks
{
inline constexpr const char* hostSyncId = "hostSync";

// What the window shows, as it was at the end of the last block.
struct View
{
    Display4 display {};
    std::uint32_t lamps = 0;
    bool plays = false, blinks = false, setsSongTempo = false; // blinks: the whole panel, for a moment at the start of a pattern
    int chosenDrum = 0;
};

// The plugin shell of the drum machine: host parameters, MIDI and the window's keys in, its sound out. Its patterns and songs are
// kept in the project.
class DrumtraksProcessor : public omega::SynthProcessor
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::drumtraks;

    DrumtraksProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;
    juce::StringArray playersOwn() const override { return { "patterns" }; }

    // ---- The window: a key goes down or up, and what there is to see
    void keyMoved (Key key, bool down, bool together) noexcept { keysMoved.push ({ (std::uint8_t) key, down, together }); }
    View view() const noexcept;
    int playingTick() const noexcept { return place.load (std::memory_order_relaxed); } // with the pattern; -1 while it stands still

protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    void rejoinHost() noexcept override { engine.rejoinHost(); }
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { const float v = engine.tick(); return { v, v }; }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;
    void publish() noexcept;

    DrumtraksEngine engine;
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::atomic<float>* hostSync = nullptr;

    ActionQueue<KeyMove> keysMoved;
    std::atomic<std::uint64_t> seen { 0 }; // the View, packed
    std::atomic<int> place { -1 };
    StateHandOff<Memory> patterns;
};
} // namespace omega::drumtraks
