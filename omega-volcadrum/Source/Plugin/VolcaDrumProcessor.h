#pragma once

#include "Audio/VolcaDrumEngine.h"

#include <Plugin/MotionProcessor.h>

namespace omega::volcadrum
{
// Whose is it, and what: "p1l2Pitch", "p1Bit".
juce::String layerId (int layer, const char* what);
juce::String partId (int part, const char* what);
juce::String amountText (float from0to1); // one that goes either way from the middle, "+25%"

// The plugin shell, with the sixteen kits a player can save. A sequence knows which kit goes with it: loading it loads that too.
class VolcaDrumProcessor : public omega::MotionProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::volcadrum;

    VolcaDrumProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    bool isStereo() const noexcept override { return true; }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    // ---- For the window, on its thread
    void loadKit (int);
    void saveKit (int);                      // what is on the panel now
    int kitNow() const noexcept { return kitOnPanel.load (std::memory_order_relaxed); } // the one last loaded or saved
    void loadProgram (int);
    void saveProgram (int);
    int kitOfProgram (int program) const noexcept { return kitOf[(size_t) program].load (std::memory_order_relaxed); }
    void copyPart (int from, int to);        // its sound, steps and recorded knobs
    void showKit (const Kit&);               // puts it on the panel
    Kit kitOnThePanel() const;
    int placeOf (int part) const noexcept { return placesView[(size_t) part].load (std::memory_order_relaxed); } // the step the part is on; -1: not playing
    std::uint32_t takeStruck() noexcept { return struckView.exchange (0, std::memory_order_relaxed); } // the parts struck since

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void applyPresetExtras (const omega::FactoryPreset&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    VolcaDrumEngine engine;
    std::array<std::atomic<float>*, (size_t) kitSize> kitValues {};             // in the order of a Kit
    std::array<juce::RangedAudioParameter*, (size_t) kitSize> kitParameters {};
    std::array<std::atomic<float>*, numParts> mutes {};
    std::atomic<float>*tempo = nullptr, *swing = nullptr, *volume = nullptr;

    juce::CriticalSection kitsLock; // never taken by the audio thread
    std::array<Kit, numKits> kits;
    std::atomic<int> kitOnPanel { 0 };
    std::array<std::atomic<int>, numSequences> kitOf {};
    std::array<std::atomic<int>, numParts> placesView {};
    std::atomic<std::uint32_t> struckView { 0 };
};
} // namespace omega::volcadrum
