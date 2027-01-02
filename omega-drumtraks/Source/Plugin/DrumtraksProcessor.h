#pragma once

#include "Audio/DrumtraksEngine.h"

#include <Plugin/RecorderProcessor.h>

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
class DrumtraksProcessor : public omega::RecorderProcessor<DrumtraksEngine, Settings, Memory, Key>
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::drumtraks;

    DrumtraksProcessor();

    juce::AudioProcessorEditor* createEditor() override;

    // What there is to see.
    View view() const noexcept;
    int playingTick() const noexcept { return place.load (std::memory_order_relaxed); } // with the pattern; -1 while it stands still

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    Settings readSettings() const override;
    void publish() noexcept override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::atomic<float>* hostSync = nullptr;

    std::atomic<std::uint64_t> seen { 0 }; // the View, packed
    std::atomic<int> place { -1 };
};
} // namespace omega::drumtraks
