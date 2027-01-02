#pragma once

#include "Persistence/PresetManager.h"
#include "Plugin/ProductInfo.h"
#include <OmegaProductNames.h>

#include <juce_audio_utils/juce_audio_utils.h>

#include <atomic>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>

namespace omega
{
// Shared base for every Omega plugin: owns the APVTS and saves and restores it.
// A product supplies its parameter layout, its audio processing and its editor.
class ProcessorBase : public juce::AudioProcessor
{
public:
    ProcessorBase (const ProductInfo& product,
                   const BusesProperties& buses,
                   const juce::Identifier& stateType,
                   juce::AudioProcessorValueTreeState::ParameterLayout layout);
    ~ProcessorBase() override = default;

    bool hasEditor() const override { return true; }
    const ProductInfo& getProductInfo() const noexcept { return productInfo; }
    const juce::String getName() const override { return productInfo.name; }
    bool acceptsMidi() const override { return productInfo.acceptsMidi; }
    bool producesMidi() const override { return productInfo.producesMidi; }
    bool isMidiEffect() const override { return productInfo.isMidiEffect; }
    // Infinite: these instruments run their own clock from the host transport, so a host must never put
    // them to sleep for being silent between steps (Bitwig did, until the track was selected).
    double getTailLengthSeconds() const override { return std::numeric_limits<double>::infinity(); }

    // The Standalone app has no host transport, so HOST SYNC (on by default) would leave the sequencer
    // waiting forever; there it always runs from the instrument's own clock. Set from this instance's
    // wrapper at construction; Omega Rack sets it on the instruments it holds from its own wrapper.
    bool canSyncToHost() const noexcept { return hostSyncAllowed.load (std::memory_order_relaxed); }
    void setCanSyncToHost (bool allowed) noexcept { hostSyncAllowed.store (allowed, std::memory_order_relaxed); }

    // The host's bypass: the sound fades out over the first bypassed blocks, then silence, and fades back
    // in afterwards. Held notes are let go, as their note-offs would be missed.
    using juce::AudioProcessor::processBlockBypassed;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getState() noexcept { return apvts; }

    // Guards the live state tree (apvts.state) between a host's save or load on its own thread and
    // the message thread's reads and writes of the tree's own properties (cable looks, the preset
    // name). Held only around copyState and replaceState here, never around writeExtraState or
    // readExtraState. Two rules keep it free of deadlocks: nothing done while holding it may take a
    // product's own lock (the rack's contentsLock), and no read or write that takes it may run inside
    // a callback of the tree itself (APVTS holds its own lock there, the other way round).
    const juce::CriticalSection& stateTreeLock() const noexcept { return treeLock; }

    // The whole state (parameters, cables and anything a product adds) as XML, and back. Message
    // thread only. A preset file and the host's project both hold exactly this.
    std::unique_ptr<juce::XmlElement> stateAsXml();
    bool restoreStateFromXml (const juce::XmlElement&);

    // The state a new instance starts in, for "Init". A product calls captureDefaultState() at the
    // end of its constructor, once its own extra state exists.
    void restoreDefaultState();
    // The same for a factory sound, but for what the player has written and no sound brings with it.
    void restoreDefaultSound();
    // Where that is kept in the saved state (attributes or elements): patterns, songs, sequences. Empty for a product whose
    // factory presets have patterns of their own.
    virtual juce::StringArray playersOwn() const { return {}; }

    // As restoreStateFromXml, for a preset: the sequencer goes on playing, or stays stopped, as it was.
    bool restorePreset (const juce::XmlElement&);

    // The parameter, and for a product that keeps it in its engine the extra property, that say a sequencer plays.
    static constexpr const char *runParameterId = "run", *runningProperty = "running";

    PresetManager& getPresets() noexcept { return presets; }

    // For an instrument of several sounds: whether each goes to an output of its own instead of into the mix. The DAW has
    // those outputs off until they are wanted, and a sound whose output is off stays in the mix. Kept in the project; a
    // preset leaves it alone.
    virtual int numSeparateOutputs() const noexcept { return 0; }
    bool usesSeparateOutputs() const noexcept { return separateOutputs.load (std::memory_order_relaxed); }
    void setSeparateOutputs (bool);
    static constexpr const char* separateOutputsProperty = "separateOutputs";

    // The tempo of the DAW (or of the rack) while the instrument goes by it, in beats a minute; 0 while it keeps its own.
    virtual double followedTempo() const noexcept { return 0.0; }
    virtual juce::String tempoKnobId() const { return "tempo"; } // the knob that shows it

    // Marks a preset or project load from its first change to its last, so the audio thread can fade
    // the sound out first and then take the whole of it at once. Loads may nest.
    class ScopedLoad
    {
    public:
        explicit ScopedLoad (ProcessorBase& p) noexcept : processor (p) { ++processor.loadsUnderWay; }
        ~ScopedLoad() { ++processor.loadsFinished; --processor.loadsUnderWay; }

    private:
        ProcessorBase& processor;
        JUCE_DECLARE_NON_COPYABLE (ScopedLoad)
    };

    // Presets a product ships with, listed read-only before the user's own. Each is applied on top
    // of the default state, so a product only names what differs from Init. Message thread only.
    virtual juce::StringArray getFactoryPresetNames() const { return {}; }
    virtual void applyFactoryPreset (int /*index*/) {}

protected:
    // Hooks for a product's state that is not a parameter (a sequencer's pattern). Both run on the
    // message thread: write into the tree being saved, read back from the tree being loaded.
    virtual void writeExtraState (juce::ValueTree&) const {}
    virtual void readExtraState (const juce::ValueTree&) {}

    void captureDefaultState();

    // A product calls the first from prepareToPlay and the second at the end of processBlock.
    void prepareBypass (double sampleRate) noexcept;
    void fadeAfterBypass (juce::AudioBuffer<float>&) noexcept;
    virtual void releaseHeldNotes() noexcept {} // audio thread
    virtual void endSentNotes (juce::MidiBuffer&) noexcept {} // the same for notes it has sent out to the host

    // Cached once for the audio thread; never look a parameter up per block.
    std::atomic<float>* parameterPointer (const juce::String& id) const;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> loadsUnderWay { 0 };
    std::atomic<std::uint32_t> loadsFinished { 0 };

private:
    void fade (juce::AudioBuffer<float>&, float direction) noexcept;
    float bypassGain = 1.0f, bypassStep = 0.0f; // audio thread
    bool inBypassedBlock = false, playedSincePrepare = false;

    // Each parameter's value as last loaded: see stateAsXml.
    std::map<juce::String, juce::var> loadedValues; // guarded by treeLock

    const ProductInfo productInfo;
    const juce::Identifier savedStateType; // apvts.state's type, kept so a load need not read the live tree
    std::atomic<bool> hostSyncAllowed { true }, separateOutputs { false };
    std::unique_ptr<juce::XmlElement> defaultState;
    juce::CriticalSection treeLock;
    PresetManager presets { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ProcessorBase)
};
} // namespace omega
