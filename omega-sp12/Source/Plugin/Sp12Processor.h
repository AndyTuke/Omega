#pragma once

#include "Audio/Sp12Engine.h"

#include <Persistence/SampleBank.h>
#include <Plugin/RecorderProcessor.h>

#include <functional>

namespace omega::sp12
{
inline constexpr const char* hostSyncId = "hostSync";

// What the window shows, as it was at the end of the last block.
struct View
{
    Lcd lcd;
    std::uint32_t lamps = 0;
    bool lit (int lamp) const noexcept { return (lamps >> lamp & 1u) != 0; }
};

// The plugin shell of the sampling drum machine: host parameters, MIDI, the window's keys and what comes in at SAMPLE IN go to the
// engine, its sound out. Segments, songs, the kit and the player's own sounds are kept in the project. What the engine asks to
// be done with recordings and files, a timer does.
class Sp12Processor : public omega::RecorderProcessor<Sp12Engine, Settings, Memory, Key>, private juce::Timer
{
public:
    // Who this product is; passed to the base instead of read from the JucePlugin_* macros (Omega Rack holds every instrument).
    static constexpr omega::ProductInfo product = omega::products::sp12;

    Sp12Processor();
    ~Sp12Processor() override;

    juce::AudioProcessorEditor* createEditor() override;
    juce::StringArray playersOwn() const override { return { "segments", "samples" }; } // a preset changes the kit alone
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;

    // ---- For the window
    View view() const noexcept;
    int playingTick() const noexcept { return place.load (std::memory_order_relaxed); } // with the segment; -1 while it stands still
    juce::Result loadSound (int sound, const juce::File&);
    juce::String soundName (int sound) const; // the player's own name for it, or the machine's
    std::function<void (int sound)> onOpenFile; // LOAD SOUND# was asked for one; the window's, on the message thread

    void workNow() { timerCallback(); } // for tests, which have no message loop

    omega::SeparateOutputs* separateSounds() noexcept override { return &engine.separateSounds(); }
protected:
    void prepareEngine (double engineSampleRate) override;
    void readPanel() override;
    void takeInput (float v) noexcept override
    {
        listens = true;
        engine.takeInput (v);
    }
    void handleMidi (const juce::MidiMessage&) override;
    Settings readSettings() const override;
    void publish() noexcept override;
    const std::vector<omega::FactoryPreset>& presetTable() const override;
    void applyPresetExtras (const omega::FactoryPreset&) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void carryOut (const Order&);
    juce::Result store (int sound, const juce::String& name, SampleBank::Values);
    juce::Result storeNew (int sound, const juce::String& name, SampleBank::Values); // nothing to do with what was there
    void edited() { updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }

    SampleBank bank;
    std::atomic<std::uint32_t> newInPlace { 0 }; // a bit for each sound that is another one altogether
    StateHandOff<Kit> kit;
    bool isMade = false, listens = false;
    std::array<std::atomic<float>*, numKnobs> knobParameters {};
    std::atomic<float>* hostSync = nullptr;
    std::uint32_t loadsSeen = 0;
    bool freshlyLoaded = true;

    std::array<std::atomic<std::uint64_t>, 4> letters {}; // the display, eight characters to a word
    std::atomic<std::uint64_t> seen { 0 };                // the lamps and the cursor
    std::atomic<int> place { -1 };
    std::atomic<unsigned> tempoByHand { 0 };
    unsigned tempoSet = 0; // the last of those that the parameter was given
};
} // namespace omega::sp12
