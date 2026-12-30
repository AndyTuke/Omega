#pragma once

#include <optional>
#include "Audio/RackMixer.h"
#include "Modulation/RackCables.h"
#include "Sequencer/RackTransport.h"

#include <Modulation/PatchBay.h>
#include <Plugin/ProcessorBase.h>
#include <Plugin/SynthProcessor.h>

#include <juce_dsp/juce_dsp.h>

#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace omega::rack
{
// Omega Rack: eight slots for sound sources, each with a mixer channel, and more for sequencers, which have none, all
// patched together with cables (docs/rack/design.md).
//
// Each slot holds that product's own SynthProcessor, not connected to a host: the rack uses its
// parameters, state and editor, and drives its engine through the engine interface. Every engine
// sample it first copies each cable between instruments into its destination's external input (the
// value its source had at the end of the previous sample, so slot order never matters and feedback
// works), then ticks every slot, then reads the rack's own jacks OUT 1 to 8, which are normalled to
// each sound source's main output. Each OUT is decimated to the host rate and goes to the mixer: channel n
// plays in the main stereo out, or with its OWN OUT on, on aux output n instead.
//
// Slots and cables are changed on the message thread. Each change builds a new Snapshot (which
// instrument is in each slot, the cables, the MIDI channels) and hands it to the audio thread
// through one atomic pointer; nothing on the audio thread locks or allocates. A snapshot, or an
// instrument no longer in any snapshot, is destroyed on the message thread once the audio thread
// has moved on to a newer one. A host that loads, saves or prepares from another thread is kept in
// step with the message thread by contentsLock.
class RackProcessor : public omega::ProcessorBase, private juce::Timer
{
public:
    static constexpr omega::ProductInfo product = omega::products::rack;
    static constexpr int midiAllChannels = 0;

    RackProcessor();
    ~RackProcessor() override;

    void prepareToPlay (double sampleRate, int maxBlockSize) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;

    // --- Message thread: what is in the rack ---
    // Put an instrument (by type id) in a slot, or empty it with "". The new instrument starts from its
    // Init state. Cables to and from the slot are removed. A sequencer goes only in a sequencer slot (isSequencerSlot),
    // and nothing else does.
    void setInstrument (int slot, const juce::String& typeId);
    // Readers take contentsLock like the writers, because a host may load a state on its own thread
    // while the window reads. A pointer handed out stays valid on the message thread: instruments are
    // freed only there (freeWhatAudioHasLeft). Off the message thread, hold contentsLock for as long as
    // the pointer is used. Never called on the audio thread.
    omega::SynthProcessor* instrument (int slot) const
    {
        const juce::ScopedLock sl (contentsLock);
        return slots[(size_t) slot].instance.get();
    }
    juce::String instrumentType (int slot) const;
    // The lowest empty slot for a sequencer or for a sound source, or -1 if they are all taken.
    int freeSlotFor (bool sequencer) const;
    // What the window calls a slot: a sound source by its channel's number, a sequencer by a letter.
    static juce::String slotName (int slot);

    // 0 for every channel, else 1 to 16.
    void setMidiChannel (int slot, int channel);
    int midiChannel (int slot) const
    {
        const juce::ScopedLock sl (contentsLock);
        return slots[(size_t) slot].midiChannel;
    }

    // A cable between instruments, or from an instrument to one of the rack's OUT jacks. Replaces any
    // rack cable already in that input, and unplugs the instrument's own cable there (one jack, one
    // cable). False if either jack does not exist.
    bool addCable (const RackCable&);
    void removeCable (int toSlot, const juce::String& toJack);
    // Copies, taken under contentsLock: a host thread's load may rebuild the lists at any moment.
    std::vector<RackCable> getCables() const
    {
        const juce::ScopedLock sl (contentsLock);
        return cables;
    }
    std::optional<RackCable> findCable (int toSlot, const juce::String& toJack) const;
    // Changes only how a cable is drawn (colour, stack link, order): nothing reaches the audio thread.
    void setCableLook (int toSlot, const juce::String& toJack, juce::Colour, int stackSlot, const juce::String& stackJack, int order);

    // Same-slot cables stacked on another slot's input. An empty onJack removes the link.
    std::optional<RackStackLink> findStackLink (int toSlot, const juce::String& toJack) const;
    void setStackLink (int toSlot, const juce::String& toJack, int onSlot, const juce::String& onJack);

    // The rack's own jacks: OUT 1 to 8 (inputs, ids "out1".."out8"), each normalled to its slot's main output.
    const omega::PatchBay& rackJackLayout() const noexcept { return jackLayout; }

    // Channel OWN OUT buttons are for a plugin, which has an aux output per channel; the Standalone
    // has only the main out.
    bool hasOwnOutputs() const noexcept { return wrapperType != wrapperType_Standalone; }
    // The rack bar's PLAY, STOP and tempo. Its own tempo is the parameter tempoId; the play state is never saved.
    static constexpr const char* tempoId = "tempo";
    RackTransport& transport() noexcept { return rackTransport; }
    static juce::String insertPrefix (int insert);
    static juce::String insertName (int insert);
    // For the mixer page's meters; it is their one reader.
    RackMixer& mixerForMeters() noexcept { return mixer; }
    // Whether the host has aux output `slot + 1` on (message thread; a host changes its layout there).
    bool ownOutputOn (int slot) const
    {
        const auto* bus = getBus (false, slot + 1);
        return bus != nullptr && bus->isEnabled();
    }

    // Something in the rack changed (slots, cables, a loaded state): the editor rebuilds from here.
    juce::ChangeBroadcaster contentsChanged;
    // The window's side of freeing instruments. Before it rebuilds, the window reads
    // contentsGenerationNow(); after, it says windowCaughtUp (that number). An instrument taken out
    // later (a host thread's load in the middle of the rebuild) waits for the next rebuild. While the
    // window is open (windowOpened() to windowClosed(), which also covers its constructor, before JUCE
    // calls it the active editor), nothing it may hold is freed until it has caught up.
    std::uint64_t contentsGenerationNow() const;
    void windowCaughtUp (std::uint64_t seen);
    void windowCaughtUp() { windowCaughtUp (contentsGenerationNow()); } // single-threaded callers (tests)
    void windowOpened();
    void windowClosed();

    // How the rack's window was left (zoom, folds, scroll, size): saved with the rack, not parameters.
    // Read as a copy; written one property at a time (a host may save from another thread).
    juce::ValueTree getWindowSettings() const;
    void setWindowSetting (const juce::Identifier&, const juce::var&);

protected:
    void writeExtraState (juce::ValueTree&) const override;
    void readExtraState (const juce::ValueTree&) override;
    void releaseHeldNotes() noexcept override;

private:
    struct Slot
    {
        std::unique_ptr<omega::SynthProcessor> instance;
        int midiChannel = midiAllChannels;
    };

    // What the audio thread plays from: immutable once published.
    struct Snapshot
    {
        std::uint64_t sequence = 0;
        std::array<omega::SynthProcessor*, numSlots> slots {};
        std::array<int, numSlots> midiChannel {};
        CableTable cables;
    };

    // An instrument taken out of the rack, kept until the audio thread can no longer be using it.
    struct Retired
    {
        std::unique_ptr<omega::SynthProcessor> instance;
        std::uint64_t safeAfter; // freed once the audio thread has taken this snapshot or a later one
        std::uint64_t generation; // and once the rack's window has caught up with this change
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static omega::PatchBay makeRackJacks();
    void prepareInstance (omega::SynthProcessor&) const;
    void retire (std::unique_ptr<omega::SynthProcessor>);
    bool resolve (const RackCable&, ResolvedCable&) const;
    bool removeCableLocked (int toSlot, const juce::String& toJack); // true if a cable came out
    void publish();
    void freeWhatAudioHasLeft();
    void timerCallback() override;

    // --- Audio thread ---
    void takeNewSnapshot() noexcept;            // at once: no audio is running
    void takeNewSnapshotWhenSilent() noexcept;  // while playing: once what it takes out has faded
    void playSnapshot (Snapshot&) noexcept;
    void tickAll (int highIndex) noexcept;
    void sendMidi (const juce::MidiMessage&) noexcept;
    void sendLongMidi (const juce::uint8*, int length) noexcept;
    void sendToAll (const juce::MidiMessage&) noexcept;
    void readMixer() noexcept;
    void processChunk (juce::AudioBuffer<float>&, int start, int numSamples, const juce::MidiBuffer&) noexcept;

    // Guards the message-thread state below. Hosts may load a project, save one, or prepare from a
    // thread other than the message thread, so every change to the rack's contents takes this lock.
    // The audio thread never takes it: it sees the contents only through the snapshot hand-over.
    mutable juce::CriticalSection contentsLock;

    // Message thread state.
    std::array<Slot, numSlots> slots;
    std::vector<RackCable> cables;
    std::vector<RackStackLink> stackLinks;
    std::vector<std::unique_ptr<Snapshot>> snapshots; // published, oldest first; the last is the newest
    std::vector<Retired> retired;
    std::uint64_t contentsGeneration = 0, windowSeenGeneration = 0;
    bool windowOpen = false; // guarded by contentsLock
    juce::ValueTree windowSettings { "Window" };
    std::uint64_t nextSequence = 1;

    // The hand-over: the newest snapshot not yet taken, and the sequence the audio thread plays from.
    std::atomic<Snapshot*> pending { nullptr };
    std::atomic<std::uint64_t> inUse { 0 };
    std::atomic<bool> audioActive { false };
    double hostRate = 48000.0;
    int maxBlock = 512;

    // Audio thread state.
    Snapshot* current = nullptr;
    const omega::PatchBay jackLayout = makeRackJacks();
    omega::PatchBay outJacks = makeRackJacks(); // OUT 1 to 8, written by the audio thread
    using Decimator = std::unique_ptr<juce::dsp::Oversampling<float>>;
    std::array<Decimator, numChannels> decimators, rightDecimators; // the right side's run only for a stereo channel
    std::array<float*, numChannels> highRate {}, highRateRight {};
    std::array<bool, numChannels> stereoChannel {};
    juce::AudioBuffer<float> silence, outs, rightOuts;
    RackMixer mixer;

    struct MixerParameters { std::atomic<float>*level, *pan, *mute, *solo, *ownOut; std::array<std::atomic<float>*, RackReturns::numReturns> sends; };
    struct ReturnParameters { std::atomic<float>*level, *pan, *mute; };
    std::array<MixerParameters, numChannels> mixerParameters {};
    struct InsertParameters { std::atomic<float>*type, *on; std::array<std::atomic<float>*, omega::InsertEffect::numKnobs> knobs; };
    std::array<ReturnParameters, RackReturns::numReturns> returnStrips {};
    std::array<InsertParameters, numChannels + RackMixer::numMasterInserts> insertParameters {}; // the channels', then the master's
    std::array<std::atomic<float>*, 10> modParameters {}; // in the order they are filled in the constructor
    std::array<std::atomic<float>*, 9> delayParameters {};
    std::array<std::atomic<float>*, 8> reverbParameters {};
    std::atomic<float>* masterLevel = nullptr;
    std::atomic<float>* masterCeiling = nullptr;
    std::atomic<float>* ownTempo = nullptr;
    RackTransport rackTransport;
};
} // namespace omega::rack
