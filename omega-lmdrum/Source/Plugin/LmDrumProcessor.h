#pragma once

#include "Audio/LmDrumEngine.h"

#include <Plugin/SynthProcessor.h>

namespace omega::lmdrum
{
// The plugin shell for the sampled drum machine: host parameters in, the engine's stereo sound out, and the 32 patterns
// kept in the project. The window reads patterns through sequencer() at any time: it has no locks.
class LmDrumProcessor : public omega::SynthProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::products::lmdrum;

    LmDrumProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    bool isStereo() const noexcept override { return true; }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    // ---- Patterns and pads (message thread)
    DrumSequencer& sequencer() noexcept { return engine.sequencer(); }
    int selectedPattern() const noexcept;
    void setPattern (int index, const DrumPattern&);
    void patternChanged(); // after an edit through sequencer(): the project has something new to save
    enum Strength { faint, soft, loud, numStrengths }; // faint: the snare's lowest level on the original
    void hitPad (int which, Strength s) noexcept { pads[(size_t) s].fetch_or (1u << which, std::memory_order_relaxed); }
    // "A-1" to "B-16", and the beat's name when it still is one of ours.
    static juce::String patternName (int index);
    juce::String patternTitle (int index) const;

    // What the panel shows, published by the audio thread each block.
    int playingStep() const noexcept { return stepView.load (std::memory_order_relaxed); } // -1: not playing
    int playingPattern() const noexcept { return patternView.load (std::memory_order_relaxed); }
    bool isSending() const noexcept { return sendView.load (std::memory_order_relaxed); }
    bool isFilling() const noexcept { return fillView.load (std::memory_order_relaxed); }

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

    LmDrumEngine engine;
    std::vector<std::atomic<float>*> knobParameters;
    struct ChannelSwitches { std::atomic<float>*mute, *solo, *send; };
    std::vector<ChannelSwitches> channelSwitches;
    std::atomic<float>*patternChoice = nullptr, *run = nullptr, *hostSync = nullptr, *record = nullptr, *click = nullptr, *voice = nullptr,
        *filterOn = nullptr, *highPass = nullptr, *trigger = nullptr, *stepRepeat = nullptr, *noteRepeat = nullptr;
    std::array<std::atomic<std::uint32_t>, numStrengths> pads {}; // clicked since the last block, a bit for each voice
    std::atomic<int> stepView { -1 }, patternView { 0 };
    std::atomic<bool> sendView { false }, fillView { false };
};
} // namespace omega::lmdrum
