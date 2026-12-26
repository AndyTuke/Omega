#pragma once

#include "Audio/MiniPopsEngine.h"

#include <Plugin/SynthProcessor.h>

#include <optional>

namespace omega::minipops7
{
// The plugin shell for the rhythm box: host parameters in, the engine's sound out, and the 32 patterns kept in the
// project. The window reads and edits patterns through the functions below, at any time: the sequencer has no locks.
class MiniPopsProcessor : public omega::SynthProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::minipops7;

    MiniPopsProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    // ---- Patterns (message thread)
    int selectedPattern() const noexcept;
    omega::DrumPattern pattern (int index) const noexcept { return engine.sequencer().pattern (index); }
    void setPattern (int index, const omega::DrumPattern&);
    void toggleStep (int index, int instrument, int step);
    // "I-1" to "II-16", and the rhythm's name when it still is one of the original's.
    static juce::String patternName (int index);
    juce::String patternTitle (int index) const;

    // What the panel shows, published by the audio thread each block.
    int playingStep() const noexcept { return stepView.load (std::memory_order_relaxed); } // -1: not playing
    int playingPattern() const noexcept { return patternView.load (std::memory_order_relaxed); }

protected:
    void prepareEngine (double engineSampleRate) override { engine.prepare (engineSampleRate); }
    void readPanel() override;
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    Settings readSettings() const;

    MiniPopsEngine engine;
    std::vector<std::atomic<float>*> knobParameters;
    std::atomic<float>*instrument = nullptr, *variant = nullptr, *distortionOn = nullptr, *mode = nullptr, *patternChoice = nullptr,
        *run = nullptr, *sync = nullptr, *syncRate = nullptr;
    std::atomic<int> stepView { -1 }, patternView { 0 };
};
} // namespace omega::minipops7
