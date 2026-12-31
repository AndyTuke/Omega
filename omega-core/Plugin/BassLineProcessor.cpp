#include "Plugin/BassLineProcessor.h"

#include <cstring>
#include <type_traits>

namespace omega::bassline
{
namespace
{
const juce::Identifier memoryProperty { "patterns" };
static_assert (std::is_trivially_copyable_v<Memory> && sizeof (Memory) == 4 + 64 * sizeof (Pattern) + numTracks * sizeof (Track) + numTracks, "saved as it is: raise its version when it changes");
constexpr size_t firstVersionSize = 4 + 64 * sizeof (Pattern) + numTracks * sizeof (Track) + 3; // with no signs, and three empty bytes
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout BassLineProcessor::createLayout (Model m)
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < numKnobs; ++i)
        if (has (m, knobSpecs[i].where))
        {
            const auto spec = specOf (m, i);
            addKnobParameters (layout, &spec, 1);
        }
    for (const auto& c : choiceSpecs)
        if (has (m, c.where))
        {
            if (c.id == choiceSpecs[waveform].id)
                addChoice (layout, c.id, c.name, m == modded ? juce::StringArray { "Square", "Off", "Saw" } : juce::StringArray { "Saw", "Square" }, m == modded ? 2 : 0);
            else
                addChoice (layout, c.id, c.name, juce::StringArray (c.labels, c.count), c.initially);
        }
    addToggle (layout, ids::start, "Start/Stop (press)", false);
    addCableParameters (layout, BassLineEngine::makePatchBay (m));
    return layout;
}

BassLineProcessor::BassLineProcessor (const omega::ProductInfo& info, const juce::Identifier& stateType, Model m)
    : SynthProcessor (info, stateType, createLayout (m)), kind (m), engine (m)
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        if (has (m, knobSpecs[i].where))
            knobParameters[i] = parameterPointer (knobSpecs[i].spec.id);
    for (size_t i = 0; i < choiceParameters.size(); ++i)
        if (has (m, choiceSpecs[i].where))
            choiceParameters[i] = parameterPointer (choiceSpecs[i].id);
    cacheButton (ids::start);
    cacheCableParameters (engine.patchBay());
    engine.setRunning (false, true);
}

void BassLineProcessor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
    publishedEdits = ~0u;
}

void BassLineProcessor::send (int event) noexcept
{
    const auto in = eventsIn.load (std::memory_order_relaxed);
    if (in - eventsOut.load (std::memory_order_acquire) >= events.size())
        return;
    events[in % events.size()].store (event, std::memory_order_relaxed);
    eventsIn.store (in + 1, std::memory_order_release);
}

void BassLineProcessor::readPanel()
{
    exchangeMemory();
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i] != nullptr ? knobParameters[i]->load() : knobSpecs[i].spec.defaultValue;
    for (size_t i = 0; i < choiceParameters.size(); ++i)
        s.choices[i] = choiceParameters[i] != nullptr ? juce::jlimit (0, choiceSpecs[i].count - 1, juce::roundToInt (choiceParameters[i]->load())) : choiceSpecs[i].initially;
    s.choices[waveform] = waveAt (kind, s.choices[waveform]);
    s.hasHost = canSyncToHost();
    engine.setSettings (s);
    engine.setRunning (runningAfterLoad (engine.isSwitchedOn(), engine.isMidiClockActive()), transportPlays (engine.isMidiClockActive()));
    applyCables (engine.patchBay());
    pollPresses ([this] (int) { engine.pressStart(); });

    for (auto out = eventsOut.load (std::memory_order_relaxed); out != eventsIn.load (std::memory_order_acquire); eventsOut.store (++out, std::memory_order_release))
    {
        const int event = events[out % events.size()].load (std::memory_order_relaxed);
        event > 0 ? engine.press (event - 1) : engine.release (-event - 1);
    }
}

void BassLineProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isNoteOn())                      engine.noteOn (m.getNoteNumber(), m.getVelocity());
    else if (m.isNoteOff())                     engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())                  engine.setPitchBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isMidiClock())                   engine.midiClockPulse();
    else if (m.isMidiStart())                   engine.midiStart();
    else if (m.isMidiContinue())                engine.midiContinue();
    else if (m.isMidiStop())                    engine.midiStop();
}

void BassLineProcessor::endBlock()
{
    const auto& player = engine.sequencer();
    lightsOn.store (player.lights (true), std::memory_order_relaxed);
    lightsOff.store (player.lights (false), std::memory_order_relaxed);
    choosing.store (player.keysChoosePatterns(), std::memory_order_relaxed);
    stepView.store (engine.isRunning() ? player.playingStep() : -1, std::memory_order_relaxed);
    gateView.store (engine.gateIsOn(), std::memory_order_relaxed);
    accentView.store (engine.isAccented(), std::memory_order_relaxed);
    envelopeView.store (engine.filterEnvelope(), std::memory_order_relaxed);
    publishRunning (engine.isSwitchedOn());
}

// Hand loaded patterns to the engine and publish the current ones for saving, without ever waiting.
void BassLineProcessor::exchangeMemory()
{
    const juce::SpinLock::ScopedTryLockType lock (memoryLock);
    if (! lock.isLocked())
        return;
    if (std::exchange (hasIncoming, false))
        engine.sequencer().setMemory (incomingMemory);
    else if (engine.sequencer().editCounter() != publishedEdits)
        publishedMemory = engine.sequencer().memory();
    publishedEdits = engine.sequencer().editCounter();
}

Memory BassLineProcessor::savedMemory() const
{
    const juce::SpinLock::ScopedLockType lock (memoryLock);
    return publishedMemory;
}

void BassLineProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeRunning (state);
    const auto memory = savedMemory();
    state.setProperty (memoryProperty, juce::MemoryBlock (&memory, sizeof (memory)).toBase64Encoding(), nullptr);
}

void BassLineProcessor::readExtraState (const juce::ValueTree& state)
{
    readRunning (state);
    juce::MemoryBlock block;
    if (! block.fromBase64Encoding (state.getProperty (memoryProperty).toString()) || (block.getSize() != sizeof (Memory) && block.getSize() != firstVersionSize))
        return; // a foreign state: keep the patterns we have

    Memory loaded;
    std::memcpy (&loaded, block.getData(), block.getSize());
    if (loaded.version != (block.getSize() == firstVersionSize ? 1u : 2u))
        return;
    if (std::exchange (loaded.version, Memory {}.version) == 1)
        loaded.signs = {};
    for (auto& g : loaded.patterns) // a file can hold anything
        for (auto& p : g)
        {
            p.length = (std::uint8_t) p.steps();
            for (auto& n : p.notes)
                n = { std::min<std::uint8_t> (n.key, 12), std::min<std::uint8_t> (n.octave, 2), n.accent, n.slide };
            for (auto& t : p.times)
                t = std::min (t, Time::rest);
        }
    const juce::SpinLock::ScopedLockType lock (memoryLock);
    incomingMemory = publishedMemory = loaded;
    hasIncoming = true;
}
} // namespace omega::bassline
