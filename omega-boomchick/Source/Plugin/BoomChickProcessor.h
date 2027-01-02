#pragma once

#include "Audio/BoomChickEngine.h"

#include <Plugin/SynthProcessor.h>

namespace omega::boomchick
{
inline constexpr const char* trackIds[numTracks] = { "kick", "snare", "drum1", "drum2", "closed", "open" };
inline constexpr const char* trackNames[numTracks] = { "Kick", "Snare", "Drum 1", "Drum 2", "Closed Hat", "Open Hat" };
juce::String muteId (int track); // "kickMute"

// The plugin shell. The sequence being played and edited is a copy: "sequence" says which save it was taken from, and choosing
// another takes that one when the longest track comes round.
class BoomChickProcessor : public omega::SynthProcessor
{
public:
    static constexpr omega::ProductInfo product = omega::sendingNotes (omega::products::boomchick);

    BoomChickProcessor();

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    // ---- For the window. The sequences and the memory can be read and written at any time.
    Tracks& sequences() noexcept { return engine.sequences(); }
    BoomChickMemory& memory() noexcept { return engine.memory(); }
    void edited() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); } // there is something to save
    void hitDrum (int track) noexcept { drumKeys.fetch_or (1u << track, std::memory_order_relaxed); }
    void load (int save) noexcept { engine.sequencer().load (save); } // also the one last loaded, again
    // Puts a made-up rhythm in the spare slot for these tracks, and plays it once round, or with keep takes it over.
    void fill (std::uint32_t tracks, bool keep) noexcept { engine.sequencer().fill (tracks, keep); }

    void playPressed(); // starts it; while it plays, goes back to the first step; dropped out, comes back in
    void stopPressed(); // drops out, counting on; pressed again, stops
    bool isDroppedOut() const noexcept { return droppedView.load (std::memory_order_relaxed); }
    int playingStep (int track) const noexcept { return stepViews[(size_t) track].load (std::memory_order_relaxed); } // -1: not playing
    int playingSongPart() const noexcept { return songPartView.load (std::memory_order_relaxed); }                    // -1: no song
    std::uint32_t takeStruck() noexcept { return struckView.exchange (0, std::memory_order_relaxed); }                // since last asked

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    void setHostTransport (double ppq, double bpm, bool playing) noexcept override { engine.setHostTransport (ppq, bpm, playing); }
    omega::StereoSample tickEngine() noexcept override;
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void applyPresetExtras (const omega::FactoryPreset&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setSwitch (const char* id, bool on);

    BoomChickEngine engine;
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, numTracks> mutes {};
    std::array<std::atomic<float>*, 2> waves {};
    std::atomic<float>*sequence = nullptr, *song = nullptr, *run = nullptr, *hostSync = nullptr, *record = nullptr, *dropOut = nullptr, *roll = nullptr, *chance = nullptr;

    // Audio thread
    int sequenceSeen = -1, noteLength = 960;
    std::uint32_t loadsSeen = 0;
    struct Sent { int left = 0, channel = 0; };
    std::array<Sent, numTracks> notes {};

    std::atomic<std::uint32_t> drumKeys { 0 }, struckView { 0 };
    std::atomic<bool> restartAsked { false }, dropInAsked { false }, droppedView { false };
    std::array<std::atomic<int>, numTracks> stepViews {};
    std::atomic<int> songPartView { -1 };
};
} // namespace omega::boomchick
