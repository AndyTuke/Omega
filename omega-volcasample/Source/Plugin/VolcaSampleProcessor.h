#pragma once

#include "Audio/VolcaSampleEngine.h"

#include <Persistence/SampleBank.h>
#include <Plugin/MotionProcessor.h>

namespace omega::volcasample
{
juce::String partId (int part, const char* what); // "p1Level"

// The plugin shell. A part's parameters are the panel for the sequence now heard: turned, they go into its memory; when another
// sequence takes over, a timer sets them to what that one has. Until they match, the audio thread takes no notice of them, and
// plays from the memory all the while. shown says which sequence they stand for, -1 while they are being set.
class VolcaSampleProcessor : public omega::MotionProcessor, private juce::Timer
{
public:
    static constexpr omega::ProductInfo product = omega::products::volcasample;

    VolcaSampleProcessor();
    ~VolcaSampleProcessor() override;

    juce::AudioProcessorEditor* createEditor() override;
    omega::PatchBay& patchBay() noexcept override { return engine.patchBay(); }
    bool isStereo() const noexcept override { return true; }
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    // ---- For the window. The patterns and the memory can be read and written at any time.
    VolcaSampleMemory& memory() noexcept { return engine.memory(); }
    int shownSequence() const noexcept override { return std::max (0, shown.load()); }
    int playingSongPart() const noexcept { return songPartView.load (std::memory_order_relaxed); } // -1: no song
    std::uint32_t soundingParts() const noexcept { return soundingView.load (std::memory_order_relaxed); }

    juce::String sampleName (int place) const; // the player's own, or the machine's
    juce::Result loadSample (int place, const juce::File&);
    void clearSample (int place);
    bool hasOwnSample (int place) const { return bank.nameOf (place).isNotEmpty(); }

    void showNow() { timerCallback(); } // for tests, which have no message loop

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    omega::StereoSample tickEngine() noexcept override { return engine.tick(); }
    void handleMidi (const juce::MidiMessage&) override;
    void endBlock() override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void applyPresetExtras (const omega::FactoryPreset&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static constexpr int numPartValues = 1 + numPartKnobs + numPartSwitches; // the sample, the knobs, the switches
    using PanelValues = std::array<float, (size_t) (numParts * numPartValues)>;

    void timerCallback() override;
    void makeSamplesReady();
    void showSequence (int sequence);
    void takeIntoMemory (int sequence); // the parameters as they are, all of them
    void write (int sequence, int part, int which, float value) noexcept;
    float inMemory (int sequence, int part, int which) const noexcept;

    VolcaSampleEngine engine;
    SampleBank bank;
    bool isMade = false;
    std::array<std::atomic<bool>, numPlaces> samplesAsked {};
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::array<std::atomic<float>*, (size_t) (numParts * numPartValues)> partValues {};
    std::array<juce::RangedAudioParameter*, (size_t) (numParts * numPartValues)> partParameters {};
    std::array<std::atomic<float>*, numParts> mutes {};
    std::atomic<float>*sequence = nullptr, *song = nullptr;

    std::atomic<int> shown { 0 };
    PanelValues valuesSeen {};           // the audio thread's: what it last read, of this sequence
    int sequenceSeen = -1;
    std::uint32_t loadsSeen = 0;

    std::atomic<std::uint32_t> soundingView { 0 };
    std::atomic<int> sequenceView { 0 }, songPartView { -1 };
};
} // namespace omega::volcasample
