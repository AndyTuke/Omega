#include "Plugin/Sp12Processor.h"
#include "Audio/Sp12Recordings.h"
#include "Plugin/Sp12FactoryPresets.h"
#include "UI/Sp12Editor.h"

#include <Persistence/SoundFile.h>

namespace omega::sp12
{
namespace
{
const juce::Identifier stateType { "OmegaSp12" }, segmentsProperty { "segments" }, kitProperty { "kit" };
constexpr std::size_t mostOwnSound = 2u << 20; // more than five seconds can need, as they are saved
constexpr int cursorAt = 32;                   // of the View's second word; 63: none
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Sp12Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addToggle (layout, hostSyncId, "Sync To Host", true);
    return layout;
}

Sp12Processor::Sp12Processor()
    : RecorderProcessor (product, stateType, segmentsProperty, createLayout(), "Sample In", juce::StringArray { "Channel 1", "Channel 2", "Channel 3", "Channel 4", "Channel 5", "Channel 6", "Channel 7", "Channel 8" }),
      bank (numSounds, circuit::machineRate, mostOwnSound, [] (int sound) { return recording (sound); })
{
    for (std::size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    hostSync = parameterPointer (hostSyncId);
    kit.startWith (engine.currentKit());
    tempoSet = engine.tempoByHand();
    finish();
    isMade = true;
    startTimerHz (30);
}

Sp12Processor::~Sp12Processor() { stopTimer(); }

juce::AudioProcessorEditor* Sp12Processor::createEditor() { return new Sp12Editor (*this); }
const std::vector<omega::FactoryPreset>& Sp12Processor::presetTable() const { return factoryPresets(); }

// ---- Audio thread

void Sp12Processor::prepareEngine (double engineSampleRate)
{
    RecorderProcessor::prepareEngine (engineSampleRate);
    kit.prepare();
    freshlyLoaded = true;
}

Settings Sp12Processor::readSettings() const
{
    Settings s;
    for (std::size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.isLoaded = freshlyLoaded;
    return s;
}

void Sp12Processor::readPanel()
{
    bank.takeNew ([this] (int sound, SampleBank::View values) noexcept
    {
        if ((newInPlace.fetch_and (~(1u << sound)) >> sound & 1u) != 0)
            engine.forgetCut (sound); // how the one before was cut
        engine.setSound (sound, values, ! values.empty() && values.data() != recording (sound).data());
    });
    kit.exchange ([this] (const Kit& k) { engine.setKit (k); }, [this]() -> const Kit& { return engine.currentKit(); }, [this] { return engine.kitCounter(); });
    engine.setHasInput (std::exchange (listens, false));
    if (const auto loads = loadsFinished.load(); loads != loadsSeen)
    {
        loadsSeen = loads;
        freshlyLoaded = true;
    }
    RecorderProcessor::readPanel();
    freshlyLoaded = false;
}

void Sp12Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.getChannel() == 0 || engine.hears (m.getChannel()))
        RecorderProcessor::handleMidi (m);
}

void Sp12Processor::publish() noexcept
{
    const auto d = engine.display();
    for (std::size_t w = 0; w < letters.size(); ++w)
    {
        std::uint64_t v = 0;
        for (std::size_t i = 0; i < 8; ++i)
            v |= (std::uint64_t) (std::uint8_t) d.text[8 * w + i] << (8 * i);
        letters[w].store (v, std::memory_order_relaxed);
    }
    seen.store (engine.lamps() | (std::uint64_t) (d.cursor < 0 ? 63 : d.cursor) << cursorAt, std::memory_order_relaxed);
    place.store (engine.isPlaying() && engine.song().segment() >= 0 ? engine.song().segment() << 20 | (int) (engine.song().tick() & 0xfffff) : -1, std::memory_order_relaxed);
    tempoByHand.store (engine.tempoByHand(), std::memory_order_relaxed);
}

// ---- Message thread

View Sp12Processor::view() const noexcept
{
    View s;
    for (std::size_t w = 0; w < letters.size(); ++w)
    {
        const auto v = letters[w].load (std::memory_order_relaxed);
        for (std::size_t i = 0; i < 8; ++i)
            s.lcd.text[8 * w + i] = (char) (v >> (8 * i) & 0xff);
    }
    const auto v = seen.load (std::memory_order_relaxed);
    s.lamps = (std::uint32_t) v;
    const int cursor = (int) (v >> cursorAt & 63);
    s.lcd.cursor = cursor > 31 ? -1 : cursor;
    return s;
}

void Sp12Processor::timerCallback()
{
    bank.tidy();
    Order o;
    while (engine.takeOrder (o))
        carryOut (o);

    auto& input = engine.sampler();
    if (input.stateNow() == Sp12Sampler::State::done)
    {
        storeNew (engine.sampledInto(), "Sample", input.recording());
        input.fetched();
    }

    // The segments' tempo was set on the panel: the host's parameter goes along.
    if (const auto now = tempoByHand.load (std::memory_order_relaxed); loadsUnderWay.load() == 0 && std::exchange (tempoSet, now) >> 16 != now >> 16)
        if (auto* p = apvts.getParameter (knobSpecs[tempo].id))
            p->setValueNotifyingHost (p->convertTo0to1 (0.1f * (float) (now & 0xffff)));
}

void Sp12Processor::carryOut (const Order& o)
{
    switch (o.kind)
    {
        case Order::remove: bank.clear (o.sound); edited(); break;
        case Order::clear:
            for (int s = 0; s < numSounds; ++s)
                bank.clear (s);
            edited();
            break;
        case Order::copy:
            if (o.sound != o.to)
                store (o.to, soundName (o.sound), bank.valuesOf (o.sound));
            break;
        case Order::trim:
        {
            const auto all = bank.valuesOf (o.sound);
            const auto end = std::min<std::size_t> (o.end, all.size());
            if (o.start < end)
                store (o.sound, soundName (o.sound), { all.begin() + o.start, all.begin() + (std::ptrdiff_t) end });
            break;
        }
        case Order::openFile:
            if (onOpenFile)
                onOpenFile (o.sound);
            break;
        case Order::followSong: case Order::useOwnClock:
            if (auto* p = apvts.getParameter (hostSyncId))
                p->setValueNotifyingHost (o.kind == Order::followSong ? 1.0f : 0.0f);
            break;
        default: break;
    }
}

// Into the memory, if there is room in its five seconds.
juce::Result Sp12Processor::store (int sound, const juce::String& name, SampleBank::Values values)
{
    int used = (int) values.size();
    for (int s = 0; s < numSounds; ++s)
        used += s == sound ? 0 : bank.ownLength (s);
    if (used > Library::room)
        return juce::Result::fail ("The sound memory is full: it holds five seconds. Set-up 20 deletes a sound");
    const auto result = bank.load (sound, name, std::move (values));
    if (result.wasOk())
        edited();
    return result;
}

juce::Result Sp12Processor::storeNew (int sound, const juce::String& name, SampleBank::Values values)
{
    newInPlace.fetch_or (1u << sound); // before the audio thread can take it
    const auto result = store (sound, name, std::move (values));
    if (result.failed())
        newInPlace.fetch_and (~(1u << sound));
    return result;
}

juce::Result Sp12Processor::loadSound (int sound, const juce::File& file)
{
    std::vector<float> read;
    if (const auto result = readSoundFile (file, circuit::machineRate, (double) Library::longest / circuit::machineRate, read); result.failed())
        return result;
    SampleBank::Values values (read.size());
    std::transform (read.begin(), read.end(), values.begin(), [] (float v) { return (std::int16_t) (circuit::twelveBits (std::isfinite (v) ? v : 0.0f) * 32768.0f); });
    return storeNew (sound, file.getFileNameWithoutExtension(), std::move (values));
}

juce::String Sp12Processor::soundName (int sound) const
{
    const auto own = bank.nameOf (sound);
    return own.isNotEmpty() ? own : juce::String (soundNames[sound]);
}

void Sp12Processor::writeExtraState (juce::ValueTree& state) const
{
    RecorderProcessor::writeExtraState (state);
    kit.write (state, kitProperty);
    if (isMade) // the state it starts in says nothing of samples, so that a preset leaves the player's own alone
        bank.write (state);
}

void Sp12Processor::readExtraState (const juce::ValueTree& state)
{
    const bool hasSounds = bank.isIn (state);
    if (hasSounds)
        newInPlace = 0;
    bank.read (state);
    kit.read (state, kitProperty, [&] (Kit& loaded)
    {
        if (! loaded.repair())
            return false;
        if (! hasSounds) // Init
        {
            auto k = kit.latest();
            k.takeMixesOf (loaded);
            loaded = k;
        }
        return true;
    });
    RecorderProcessor::readExtraState (state);
}

void Sp12Processor::applyPresetExtras (const omega::FactoryPreset& preset) 
{
    auto k = kit.latest();
    k.takeMixesOf (kitOf (preset.name));
    kit.put (k);
}
} // namespace omega::sp12
