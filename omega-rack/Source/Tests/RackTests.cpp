// Omega Rack's engine, driven offline through processBlock as a host would, with no window.
//
// What it checks (docs/rack/design.md, "Behaviour", and stage R2's "done when"):
//   - instruments in slots sound; the main out is the mixer; a channel with OWN OUT on plays on its
//     own aux output instead (after its level, pan, mute and solo, not the master), and in the main
//     out if the host has that output off; switching crossfades; the aux outputs may be stereo,
//     mono or off;
//   - cables between instruments: refused when a jack does not exist (or is hidden, or the slot is
//     empty), change the sound of the instrument they land on and of nothing else, unplug that
//     input's own cable, replace an earlier rack cable in the same input; a feedback loop between two
//     slots stays finite; a DFAM trigger clocks the Mother-32's sequencer;
//   - the rack's OUT jacks: a cable into OUT n replaces slot n's output on channel n (it is not added);
//   - the mixer's effects: with nothing sent they change nothing; each return arrives, rings out, sleeps and wakes; a
//     channel on its own output still feeds them; types changed while playing in blocks of 16 give no step and ask for no
//     memory; a project from before them loads with them at rest; the mixer page's controls lie clear of each other;
//   - MIDI: a channel message reaches only the slots listening on its channel (or on All); MIDI
//     clock reaches every slot;
//   - save and load: slots, MIDI channels, cables, mixer and each instrument's whole state come back,
//     and the loaded rack renders bit-identical samples;
//   - slot changes while playing don't crash, and the instrument taken out is freed once the audio
//     thread has moved on;
//   - a second sample rate, a block size of 1, 0 (a note-off flushed) or bigger than prepared, and a
//     maximum block of 0 at prepare;
//   - three threads at once (audio playing, a host saving, loading and preparing from its own thread,
//     the message thread changing slots, cables and MIDI channels and reading what the window
//     reads): no crash or hang, the output finite, a save and load afterwards the same, every
//     instrument taken out freed;
//   - the window's reads (cables, stack links, slots) while a host loads on its own thread, each
//     reader on its own and then all together: nothing read is freed under it (seen under
//     AddressSanitizer);
//   - a preset loaded on a slot's instrument on the message thread while a host saves the rack on
//     its own thread: no deadlock (the instrument's state lock and the rack's contents lock);
//   - a host saving on its own thread after a knob moved: an instrument's cable model tells its
//     window only on the message thread;
//   - cable looks and the preset name edited on the message thread while a host saves and loads an
//     instrument on its own thread: no deadlock, nothing read freed (seen under AddressSanitizer);
//   - dragging cables on a real patch panel with the mouse: an output dropped on an output, an
//     input on an unpatched input, or a cable's input plug on an output changes nothing, says why,
//     and a lifted cable stays where it was;
//   - the rack window's one cable layer (RackCableModel, docs/design-plugin-family.md "Cable layer"):
//     jack numbering, the one choice encoding, which store each cable, link, order and colour goes
//     in, a colour following its cable between stores, save and restore, what refresh() announces;
//     setInstrument dropping the stack links and cables of its slot; an instrument taken out kept
//     until the open window has caught up, with a bare window and with the real RackEditor.
//
// Every render is deterministic: HOST SYNC off on the rack (prepareToPlay hands the rack's setting to
// every slot), fixed rate and block size, no wall clock. The exceptions are the two checks with more
// than one thread: each thread's sequence of calls is fixed (a fixed seed where it is random), but
// how the threads interleave is up to the machine, so they check only what must hold for any
// interleaving. Exit code 0 = all passed, 1 = a
// check failed, 3 = the three-thread check hung, 4 = the preset-load check hung, 5 = the cable-look
// check hung.

#include "Plugin/InstrumentRegistry.h"
#include "Plugin/RackProcessor.h"
#include "UI/RackCableModel.h"
#include "UI/RackMixerPage.h"
#include "UI/PanelControls.h"
#include "UI/PatchPanel.h"

#include <Tests/NoDialogs.h>
#include <Tests/LoudnessMeter.h>

#include "Plugin/BassLineProcessor.h"
#include "Plugin/DfamProcessor.h"
#include "Plugin/GrindProcessor.h"
#include "Plugin/VolcaSampleProcessor.h"
#include "Plugin/VolcaBeatsProcessor.h"
#include "Plugin/VolcaBassProcessor.h"
#include "Plugin/VolcaNubassProcessor.h"
#include "Plugin/VolcaKeysProcessor.h"
#include "Plugin/VolcaFmProcessor.h"
#include "Plugin/VolcaKickProcessor.h"
#include "Plugin/VolcaDrumProcessor.h"
#include "Plugin/VolcaModularProcessor.h"
#include "Plugin/BoomChickProcessor.h"
#include "Plugin/Mother32Processor.h"
#include "Plugin/LabyrinthProcessor.h"
#include "Plugin/Mc202Processor.h"
#include "Plugin/DrumtraksProcessor.h"
#include "Plugin/Sp12Processor.h"
#include "Plugin/LmDrumProcessor.h"
#include "Plugin/BmxProcessor.h"
#include "Plugin/Bq10Processor.h"
#include "Plugin/Sq1Processor.h"
#include "Plugin/OxiOneProcessor.h"
#include "Plugin/Sq64Processor.h"
#include "Plugin/Seq1601Processor.h"
#include "Plugin/Rd78Processor.h"
#include "Plugin/MiniPopsProcessor.h"
#include "Plugin/SubharmoniconProcessor.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <string>
#include <thread>
#include <vector>

// Memory asked for with new on this thread is counted: the sound must ask for none.
static thread_local int allocationsHere = 0;
void* operator new (std::size_t size)
{
    ++allocationsHere;
    if (void* p = std::malloc (size > 0 ? size : 1))
        return p;
    throw std::bad_alloc();
}
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

namespace
{
using omega::rack::RackCable;
using omega::rack::RackCableModel;
using omega::ui::CableModel;
using omega::rack::RackProcessor;
using omega::rack::isSequencerSlot;
using omega::rack::numChannels;
using omega::rack::numSlots;
using omega::rack::rackJacks;

int failures = 0;

#define CHECK(cond)                                                                      \
    do                                                                                   \
    {                                                                                    \
        if (! (cond))                                                                    \
        {                                                                                \
            std::printf ("FAIL line %d: %s\n", __LINE__, #cond);                         \
            ++failures;                                                                  \
        }                                                                                \
    } while (false)

constexpr double defaultRate = 48000.0;
constexpr int defaultBlock = 512;
constexpr float silenceThreshold = 1.0e-3f;

// Output channels with every bus on: main is 0-1, OUT n (1 to 8) is 2n and 2n+1.
constexpr int mainLeft = 0, mainRight = 1;
constexpr int auxChannel (int out) { return 2 * out; }

// No instrument starts by itself: these press RUN on one, and on all of a rack.
void putPlaying (RackProcessor& rack, int slot, const juce::String& type)
{
    rack.setInstrument (slot, type);
    if (auto* p = rack.instrument (slot))
        p->startSequencer();
}

bool isSequencer (const juce::String& type)
{
    const auto* found = omega::rack::findInstrument (type);
    return found != nullptr && found->kind == omega::rack::InstrumentType::sequencers;
}
int firstSlotFor (const juce::String& type) { return isSequencer (type) ? numChannels : 0; }

void startAll (RackProcessor& rack)
{
    for (int s = 0; s < numSlots; ++s)
        if (auto* p = rack.instrument (s))
            p->startSequencer();
}

// A rack with no host: HOST SYNC off so every sequencer runs from its own clock, every bus on so
// the aux outputs can be read.
std::unique_ptr<RackProcessor> makeRack (std::initializer_list<const char*> types = {})
{
    auto rack = std::make_unique<RackProcessor>();
    rack->setCanSyncToHost (false);
    rack->enableAllBuses();
    rack->transport().expectDaw (false);
    rack->transport().setSwitchedOn (true);
    int sound = 0, sequencer = numChannels; // each kind of slot in turn; "" leaves one empty
    for (const auto* type : types)
        putPlaying (*rack, isSequencer (type) ? sequencer++ : sound++, type);
    return rack;
}

// Every output channel of a render, one vector per channel.
using Channels = std::vector<std::vector<float>>;

// MIDI to add to one block: (block index, buffer to fill).
using MidiSource = std::function<void (int, juce::MidiBuffer&)>;

void prepare (juce::AudioProcessor& rack, double rate, int block)
{
    rack.setRateAndBufferSizeDetails (rate, block);
    rack.prepareToPlay (rate, block);
}

// Run numBlocks blocks through a rack (or an instrument) already prepared, appending to out.
void process (juce::AudioProcessor& rack, int block, int numBlocks, Channels& out, const MidiSource& midi = {})
{
    const int channels = rack.getTotalNumOutputChannels();
    out.resize ((size_t) channels);
    juce::AudioBuffer<float> buffer (channels, block);
    for (int b = 0; b < numBlocks; ++b)
    {
        juce::MidiBuffer m;
        if (midi)
            midi (b, m);
        rack.processBlock (buffer, m);
        for (int ch = 0; ch < channels; ++ch)
            out[(size_t) ch].insert (out[(size_t) ch].end(), buffer.getReadPointer (ch), buffer.getReadPointer (ch) + block);
    }
}

// Prepare, play for about `seconds`, release.
Channels render (RackProcessor& rack, double seconds = 3.0, const MidiSource& midi = {}, double rate = defaultRate,
                 int block = defaultBlock)
{
    prepare (rack, rate, block);
    Channels out;
    process (rack, block, (int) (seconds * rate) / block, out, midi);
    rack.releaseResources();
    return out;
}

bool allFinite (const std::vector<float>& s)
{
    for (const float v : s)
        if (! std::isfinite (v))
            return false;
    return true;
}

float peak (const std::vector<float>& s)
{
    float m = 0.0f;
    for (const float v : s)
        m = std::max (m, std::abs (v));
    return m;
}

float maxDifference (const std::vector<float>& a, const std::vector<float>& b)
{
    if (a.size() != b.size())
        return INFINITY;
    float m = 0.0f;
    for (size_t i = 0; i < a.size(); ++i)
        m = std::max (m, std::abs (a[i] - b[i]));
    return m;
}

// Rising crossings of a level, per second of signal: a rough pitch or step-rate measure.
double crossingsPerSecond (const std::vector<float>& s, double rate, float level = 0.0f)
{
    int count = 0;
    for (size_t i = 1; i < s.size(); ++i)
        if (s[i - 1] <= level && s[i] > level)
            ++count;
    return count * rate / (double) s.size();
}

float parameterValue (omega::SynthProcessor& p, const juce::String& id)
{
    auto* param = p.getState().getParameter (id);
    return param != nullptr ? param->getValue() : -1.0f;
}

void setParameter (juce::AudioProcessor& p, const juce::String& id, float normalised)
{
    for (auto* param : p.getParameters())
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (param); withId != nullptr && withId->paramID == id)
            param->setValueNotifyingHost (normalised);
}

// A parameter set in its own units (BPM, steps a second, ...).
void setPlainValue (juce::AudioProcessor& p, const juce::String& id, float value)
{
    for (auto* param : p.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->paramID == id)
            ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
}

// Every mixer channel on its own output (OWN OUT on): aux n is then mixer channel n alone (at the
// defaults, slot n's OUT jack at 0 dB, centred) and the main out is silent. The checks that listen
// to one slot at a time do it this way.
void ownOutputs (juce::AudioProcessor& rack, bool on = true)
{
    for (int n = 1; n <= numChannels; ++n)
        setParameter (rack, "mix." + juce::String (n) + ".ownOut", on ? 1.0f : 0.0f);
}

// ---------------------------------------------------------------- Slots and outputs

void checkSlotsSoundOnTheirOwnOutputs()
{
    auto rack = makeRack ({ "dfam", "mother32" });
    CHECK (rack->getTotalNumOutputChannels() == 2 + 2 * numChannels);
    CHECK (rack->instrumentType (0) == "dfam" && rack->instrumentType (1) == "mother32" && rack->instrument (2) == nullptr);
    CHECK (rack->getCables().empty());
    const auto mixed = render (*rack);

    // OWN OUT off (the default): every slot in the main out, every aux output silent.
    for (const auto& ch : mixed)
        CHECK (allFinite (ch));
    CHECK (peak (mixed[mainLeft]) > silenceThreshold);
    for (int n = 1; n <= numChannels; ++n)
        CHECK (peak (mixed[(size_t) auxChannel (n)]) == 0.0f && peak (mixed[(size_t) auxChannel (n) + 1]) == 0.0f);

    // OWN OUT on: each slot on its own aux output instead, and nothing in the main out.
    auto apart = makeRack ({ "dfam", "mother32" });
    ownOutputs (*apart);
    const auto out = render (*apart);
    std::printf ("  OWN OUT on: main peak %.3f, OUT 1 %.3f, OUT 2 %.3f\n", (double) peak (out[mainLeft]),
                 (double) peak (out[auxChannel (1)]), (double) peak (out[auxChannel (2)]));
    CHECK (peak (out[mainLeft]) == 0.0f && peak (out[mainRight]) == 0.0f);
    CHECK (peak (out[auxChannel (1)]) > silenceThreshold);
    CHECK (peak (out[auxChannel (2)]) > silenceThreshold);
    // Empty slots are silent on their aux outputs; a centred channel is the same on both sides.
    for (int n = 3; n <= numChannels; ++n)
        CHECK (peak (out[(size_t) auxChannel (n)]) == 0.0f);
    for (int n = 1; n <= numChannels; ++n)
        CHECK (maxDifference (out[(size_t) auxChannel (n)], out[(size_t) auxChannel (n) + 1]) == 0.0f);

    // Each aux output is that slot alone: the same instrument alone in the same slot renders the same.
    auto dfamOnly = makeRack ({ "dfam" });
    auto m32Only = makeRack();
    putPlaying (*m32Only, 1, "mother32");
    ownOutputs (*dfamOnly);
    ownOutputs (*m32Only);
    CHECK (maxDifference (out[auxChannel (1)], render (*dfamOnly)[auxChannel (1)]) == 0.0f);
    CHECK (maxDifference (out[auxChannel (2)], render (*m32Only)[auxChannel (2)]) == 0.0f);

    // The same render twice from a fresh rack: the comparisons in this file mean something.
    auto again = makeRack ({ "dfam", "mother32" });
    CHECK (maxDifference (mixed[mainLeft], render (*again)[mainLeft]) == 0.0f);
}

void checkMixer()
{
    // A twin rack with every channel on its own output, played in step with this one, gives each
    // channel alone. At default settings (0 dB, centre, master 0 dB) each side of the main out is
    // their sum.
    auto rack = makeRack ({ "dfam", "mother32" }), twin = makeRack ({ "dfam", "mother32" });
    ownOutputs (*twin);
    auto out = render (*rack);
    auto alone = render (*twin);
    std::vector<float> sum (out[mainLeft].size());
    for (size_t i = 0; i < sum.size(); ++i)
        sum[i] = alone[auxChannel (1)][i] + alone[auxChannel (2)][i];
    CHECK (peak (sum) > silenceThreshold);
    CHECK (maxDifference (out[mainLeft], sum) < 1.0e-5f);
    CHECK (maxDifference (out[mainRight], sum) < 1.0e-5f);

    // Each render below plays on from where the last stopped, in step with the twin.
    // Mute channel 1: the main out is channel 2 alone.
    setParameter (*rack, "mix.1.mute", 1.0f);
    auto muted = render (*rack);
    alone = render (*twin);
    CHECK (maxDifference (muted[mainLeft], alone[auxChannel (2)]) < 1.0e-5f);

    // Solo channel 1 (still muted) and 2: a muted channel stays out even when soloed.
    setParameter (*rack, "mix.1.solo", 1.0f);
    setParameter (*rack, "mix.2.solo", 1.0f);
    auto mutedSolo = render (*rack);
    alone = render (*twin);
    CHECK (maxDifference (mutedSolo[mainLeft], alone[auxChannel (2)]) < 1.0e-5f);

    // Solo channel 1 only, unmuted: channel 2 drops out.
    setParameter (*rack, "mix.1.mute", 0.0f);
    setParameter (*rack, "mix.2.solo", 0.0f);
    auto solo = render (*rack);
    alone = render (*twin);
    CHECK (maxDifference (solo[mainLeft], alone[auxChannel (1)]) < 1.0e-5f);

    // Hard left: nothing on the right. Master at its minimum (-inf dB): silence.
    setParameter (*rack, "mix.1.solo", 0.0f);
    setParameter (*rack, "mix.1.pan", 0.0f);
    setParameter (*rack, "mix.2.pan", 0.0f);
    auto left = render (*rack);
    CHECK (peak (left[mainLeft]) > silenceThreshold);
    CHECK (peak (left[mainRight]) < 1.0e-6f);
    setParameter (*rack, "master.level", 0.0f);
    CHECK (peak (render (*rack)[mainLeft]) == 0.0f);
}

void checkBlockSizes()
{
    // One sample per block, an odd size, and a block bigger than prepared (never read or written past
    // the end of the rack's buffers).
    for (const int block : { 1, 37 })
    {
        auto rack = makeRack ({ "dfam", "mother32" });
        rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", {} });
        const auto out = render (*rack, 1.0, {}, defaultRate, block);
        CHECK (allFinite (out[mainLeft]));
        CHECK (peak (out[mainLeft]) > silenceThreshold);
    }

    // A host block of twice the prepared size, with a note at maxBlock + 10, is played in pieces: the
    // same samples as two prepared-size blocks with the note at sample 10 of the second, so the
    // note lands where it was sent and nothing past the rack's buffers is touched.
    constexpr int prepared = 256;
    const auto note = juce::MidiMessage::noteOn (1, 84, (juce::uint8) 100);
    auto big = makeRack ({ "mother32" }), pieces = makeRack ({ "mother32" }), quiet = makeRack ({ "mother32" });
    for (auto* rack : { big.get(), pieces.get(), quiet.get() })
        prepare (*rack, defaultRate, prepared);
    Channels bigOut, piecesOut, quietOut;
    process (*big, 2 * prepared, 1, bigOut, [&] (int, juce::MidiBuffer& m) { m.addEvent (note, prepared + 10); });
    process (*pieces, prepared, 2, piecesOut, [&] (int b, juce::MidiBuffer& m) { if (b == 1) m.addEvent (note, 10); });
    process (*quiet, prepared, 2, quietOut);
    CHECK (bigOut[mainLeft].size() == (size_t) (2 * prepared));
    CHECK (allFinite (bigOut[mainLeft]) && allFinite (bigOut[auxChannel (1)]));
    CHECK (peak (bigOut[mainLeft]) > silenceThreshold);
    CHECK (maxDifference (bigOut[mainLeft], piecesOut[mainLeft]) == 0.0f);
    CHECK (maxDifference (bigOut[auxChannel (1)], piecesOut[auxChannel (1)]) == 0.0f);

    // And after it, at the prepared size again: the note is still playing, so the sound differs from
    // a rack that never got it, and is the same as the rack played in pieces.
    process (*big, prepared, 100, bigOut);
    process (*pieces, prepared, 100, piecesOut);
    process (*quiet, prepared, 100, quietOut);
    CHECK (peak (bigOut[mainLeft]) > silenceThreshold);
    CHECK (maxDifference (bigOut[mainLeft], quietOut[mainLeft]) > 0.01f);
    CHECK (maxDifference (bigOut[mainLeft], piecesOut[mainLeft]) == 0.0f);
    for (auto* rack : { big.get(), pieces.get(), quiet.get() })
        rack->releaseResources();

    // A zero-sample host block that carries only a note-off (some hosts flush MIDI this way): the
    // note stops exactly as when the note-off comes at the start of a normal block. A third rack
    // that never gets the note-off shows the note-off is audible, so the comparison means something.
    auto flushed = makeRack ({ "mother32" }), normal = makeRack ({ "mother32" }), held = makeRack ({ "mother32" });
    Channels flushedOut, normalOut, heldOut;
    const auto off = juce::MidiMessage::noteOff (1, 84);
    for (auto* rack : { flushed.get(), normal.get(), held.get() })
    {
        prepare (*rack, defaultRate, prepared);
        Channels discard;
        process (*rack, prepared, 1, discard, [&] (int, juce::MidiBuffer& m) { m.addEvent (note, 10); });
        process (*rack, prepared, 20, discard);
    }
    juce::AudioBuffer<float> empty (flushed->getTotalNumOutputChannels(), 0);
    juce::MidiBuffer flush;
    flush.addEvent (off, 0);
    flushed->processBlock (empty, flush);
    process (*flushed, prepared, 200, flushedOut);
    process (*normal, prepared, 200, normalOut, [&] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (off, 0); });
    process (*held, prepared, 200, heldOut);
    CHECK (maxDifference (normalOut[mainLeft], heldOut[mainLeft]) > 0.01f);
    CHECK (maxDifference (flushedOut[mainLeft], normalOut[mainLeft]) == 0.0f);
    for (auto* rack : { flushed.get(), normal.get(), held.get() })
        rack->releaseResources();

    // Prepared with a maximum block of 0 (a host's mistake): a block still plays and returns, rather
    // than playing pieces 0 samples long for ever on the audio thread.
    auto zero = makeRack ({ "mother32" });
    prepare (*zero, defaultRate, 0);
    Channels zeroOut;
    process (*zero, 64, 2, zeroOut, [&] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (note, 0); });
    CHECK (zeroOut[mainLeft].size() == 128 && allFinite (zeroOut[mainLeft]));
    zero->releaseResources();
}

// ---------------------------------------------------------------- Aux bus layouts

// Where a bus's first channel sits in processBlock's buffer, for the rack's current layout.
int busChannel (RackProcessor& rack, int bus)
{
    return rack.getChannelIndexInProcessBlockBuffer (false, bus, 0);
}

void checkAuxBusLayouts()
{
    // What a host may ask for: main stereo; each OUT stereo, mono or off. Nothing else.
    {
        auto rack = makeRack();
        auto layout = rack->getBusesLayout();
        CHECK (layout.outputBuses.size() == 1 + numChannels);
        for (int b = 1; b <= numChannels; ++b)
            layout.outputBuses.getReference (b) = b % 3 == 0   ? juce::AudioChannelSet::disabled()
                                                  : b % 3 == 1 ? juce::AudioChannelSet::mono()
                                                               : juce::AudioChannelSet::stereo();
        CHECK (rack->checkBusesLayoutSupported (layout));
        auto quad = layout;
        quad.outputBuses.getReference (2) = juce::AudioChannelSet::quadraphonic();
        CHECK (! rack->checkBusesLayoutSupported (quad));
        auto monoMain = layout;
        monoMain.outputBuses.getReference (0) = juce::AudioChannelSet::mono();
        CHECK (! rack->checkBusesLayoutSupported (monoMain));
    }

    // OUT 1 mono, OUT 2 off, OUT 3 stereo, the rest off, every channel's OWN OUT on; compared with
    // the same three instruments and every bus stereo. A mono OUT carries the channel's signal, a
    // stereo OUT the same on both sides; channel 2, whose output is off, plays in the main out
    // instead of going silent, so the main out is the Mother-32 alone.
    auto reference = makeRack ({ "dfam", "mother32", "dfam" });
    auto mixed = makeRack ({ "dfam", "mother32", "dfam" });
    ownOutputs (*reference);
    ownOutputs (*mixed);
    auto layout = mixed->getBusesLayout();
    for (int b = 1; b <= numChannels; ++b)
        layout.outputBuses.getReference (b) = juce::AudioChannelSet::disabled();
    layout.outputBuses.getReference (1) = juce::AudioChannelSet::mono();
    layout.outputBuses.getReference (3) = juce::AudioChannelSet::stereo();
    CHECK (mixed->setBusesLayout (layout));
    CHECK (mixed->getTotalNumOutputChannels() == 2 + 1 + 2);
    CHECK (mixed->getBus (false, 2)->getNumberOfChannels() == 0);

    const auto ref = render (*reference, 2.0);
    const auto out = render (*mixed, 2.0);
    CHECK (out.size() == 5);
    CHECK (peak (ref[mainLeft]) == 0.0f);
    auto m32Alone = makeRack();
    putPlaying (*m32Alone, 1, "mother32");
    const auto alone = render (*m32Alone, 2.0);
    CHECK (peak (alone[mainLeft]) > silenceThreshold);
    CHECK (maxDifference (out[mainLeft], alone[mainLeft]) == 0.0f);
    CHECK (maxDifference (out[mainRight], alone[mainRight]) == 0.0f);
    const int one = busChannel (*mixed, 1), three = busChannel (*mixed, 3);
    CHECK (peak (ref[auxChannel (1)]) > silenceThreshold && peak (ref[auxChannel (3)]) > silenceThreshold);
    // A mono OUT is the channel at its level; a centred stereo side is the level through the pan law,
    // unity give or take the float rounding of sqrt 2 x cos 45 degrees.
    CHECK (maxDifference (out[(size_t) one], ref[auxChannel (1)]) < 1.0e-6f);
    CHECK (maxDifference (out[(size_t) three], ref[auxChannel (3)]) == 0.0f);
    CHECK (maxDifference (out[(size_t) three + 1], ref[auxChannel (3)]) == 0.0f);

    // Every OUT off, every OWN OUT still on: the main out alone, the whole mix, the same as a rack
    // with OWN OUT off.
    auto mainOnly = makeRack ({ "dfam", "mother32", "dfam" });
    ownOutputs (*mainOnly);
    auto off = mainOnly->getBusesLayout();
    for (int b = 1; b <= numChannels; ++b)
        off.outputBuses.getReference (b) = juce::AudioChannelSet::disabled();
    CHECK (mainOnly->setBusesLayout (off));
    const auto mainOut = render (*mainOnly, 2.0);
    auto plainMix = makeRack ({ "dfam", "mother32", "dfam" });
    const auto plain = render (*plainMix, 2.0);
    CHECK (mainOut.size() == 2);
    CHECK (peak (plain[mainLeft]) > silenceThreshold);
    CHECK (maxDifference (mainOut[mainLeft], plain[mainLeft]) == 0.0f);
}

void checkOwnOutputsAreAfterTheFader()
{
    // On its own output a channel keeps its level, pan, mute and solo; the master does not touch it.
    const auto make = [] (std::function<void (RackProcessor&)> settings)
    {
        auto rack = makeRack ({ "dfam", "mother32" });
        ownOutputs (*rack);
        settings (*rack);
        return render (*rack, 2.0);
    };
    const auto plain = make ([] (RackProcessor&) {});
    for (int n = 1; n <= 2; ++n)
        CHECK (peak (plain[(size_t) auxChannel (n)]) > silenceThreshold);

    // The master at -inf: every own output unchanged.
    const auto masterDown = make ([] (RackProcessor& r) { setParameter (r, "master.level", 0.0f); });
    for (int n = 1; n <= 2; ++n)
        CHECK (maxDifference (plain[(size_t) auxChannel (n)], masterDown[(size_t) auxChannel (n)]) == 0.0f);

    // Channel 1's level at its minimum, channel 2 panned hard left: OUT 1 silent, OUT 2 only on
    // the left, louder there (constant-power pan, scaled to unity at the centre).
    const auto mixedDown = make ([] (RackProcessor& r)
    {
        setParameter (r, "mix.1.level", 0.0f);
        setParameter (r, "mix.2.pan", 0.0f);
    });
    CHECK (peak (mixedDown[auxChannel (1)]) == 0.0f && peak (mixedDown[auxChannel (1) + 1]) == 0.0f);
    CHECK (peak (mixedDown[auxChannel (2) + 1]) < 1.0e-6f);
    CHECK (std::abs (peak (mixedDown[auxChannel (2)]) / peak (plain[auxChannel (2)]) - std::sqrt (2.0f)) < 0.01f);

    // A mono OUT takes the level but not the pan: OUT 2 mono with channel 2 hard left carries the
    // same signal as a stereo OUT 2 with the channel centred (unity there), not the louder left side.
    {
        auto rack = makeRack ({ "dfam", "mother32" });
        ownOutputs (*rack);
        auto layout = rack->getBusesLayout();
        layout.outputBuses.getReference (2) = juce::AudioChannelSet::mono();
        CHECK (rack->setBusesLayout (layout));
        setParameter (*rack, "mix.2.pan", 0.0f);
        const auto out = render (*rack, 2.0);
        CHECK (maxDifference (out[(size_t) busChannel (*rack, 2)], plain[auxChannel (2)]) < 1.0e-6f); // as above
        // The pan really would have changed it: hard left on a stereo OUT is about 3 dB up.
        CHECK (peak (plain[auxChannel (2)]) > 0.1f);
    }

    // Channel 2 muted, then channel 1 soloed: OUT 2 silent each time, OUT 1 as it was.
    for (const auto* id : { "mix.2.mute", "mix.1.solo" })
    {
        const auto out = make ([id] (RackProcessor& r) { setParameter (r, id, 1.0f); });
        CHECK (peak (out[auxChannel (2)]) == 0.0f);
        CHECK (maxDifference (out[auxChannel (1)], plain[auxChannel (1)]) == 0.0f);
    }
}

void checkOwnOutSwitchCrossfades()
{
    // Switching a channel between the main out and its own output fades it across over 20 ms: no
    // step, never in both at full level, and all of it where it was sent once the fade is over.
    constexpr double rate = 48000.0;
    constexpr int fade = 960, length = 2000;
    omega::rack::RackMixer mixer;
    mixer.prepare (rate);
    std::array<omega::rack::RackMixer::ChannelSettings, numChannels> settings {};
    mixer.setSettings (settings, 0.0f);
    mixer.skipGlides();
    std::vector<float> one ((size_t) length, 1.0f), zero ((size_t) length, 0.0f), left ((size_t) length), right ((size_t) length),
        ownLeft ((size_t) length), ownRight ((size_t) length);
    std::array<omega::rack::RackMixer::ChannelInput, numChannels> channels {};
    channels.fill ({ zero.data(), zero.data() });
    channels[0] = { one.data(), one.data() };
    std::array<omega::rack::RackMixer::OwnOutput, numChannels> own {};
    own[0] = { ownLeft.data(), ownRight.data() };

    std::array<bool, numChannels> routes {};
    mixer.setRoutes (routes);
    mixer.process (channels, left.data(), right.data(), own, 100);
    CHECK (std::abs (left[99] - 1.0f) < 1.0e-5f && ownLeft[99] == 0.0f); // in the main out, from the start

    routes[0] = true;
    mixer.setRoutes (routes);
    mixer.process (channels, left.data(), right.data(), own, length);
    float biggestStep = 0.0f;
    for (int n = 1; n < length; ++n)
    {
        biggestStep = std::max ({ biggestStep, std::abs (left[(size_t) n] - left[(size_t) n - 1]), std::abs (ownLeft[(size_t) n] - ownLeft[(size_t) n - 1]) });
        CHECK (std::abs (left[(size_t) n] + ownLeft[(size_t) n] - 1.0f) < 1.0e-4f); // the two always add up to the channel
    }
    CHECK (left[0] > 0.99f && ownLeft[0] < 0.01f);
    CHECK (left[fade / 2] > 0.3f && left[fade / 2] < 0.7f);
    CHECK (left[length - 1] == 0.0f && std::abs (ownLeft[length - 1] - 1.0f) < 1.0e-5f);
    CHECK (biggestStep < 2.0f / (float) fade);
}

void checkStereoChannelsKeepTheirSides()
{
    // Channel 1 is stereo: its sides stay where they are with PAN in the middle, PAN is a balance between them, and a
    // mono own output hears both.
    constexpr double rate = 48000.0;
    constexpr int length = 2000;
    std::vector<float> a ((size_t) length, 0.4f), b ((size_t) length, -0.2f), zero ((size_t) length, 0.0f), left ((size_t) length), right ((size_t) length),
        ownMono ((size_t) length);
    std::array<omega::rack::RackMixer::ChannelInput, numChannels> channels {};
    channels.fill ({ zero.data(), zero.data() });
    channels[0] = { a.data(), b.data() };
    const auto mixed = [&] (float pan, bool alone)
    {
        omega::rack::RackMixer mixer;
        mixer.prepare (rate);
        std::array<omega::rack::RackMixer::ChannelSettings, numChannels> settings {};
        settings[0].pan = pan;
        mixer.setSettings (settings, 0.0f);
        mixer.skipGlides();
        std::array<bool, numChannels> routes {};
        routes[0] = alone;
        mixer.setRoutes (routes);
        std::array<omega::rack::RackMixer::OwnOutput, numChannels> own {};
        own[0] = { ownMono.data(), nullptr };
        mixer.process (channels, left.data(), right.data(), own, length);
    };
    mixed (0.0f, false);
    CHECK (std::abs (left.back() - 0.4f) < 1.0e-5f && std::abs (right.back() + 0.2f) < 1.0e-5f);
    mixed (-1.0f, false);
    CHECK (left.back() > 0.4f && std::abs (right.back()) < 1.0e-5f);
    mixed (1.0f, false);
    CHECK (std::abs (left.back()) < 1.0e-5f && right.back() < -0.2f);
    mixed (0.0f, true);
    CHECK (std::abs (ownMono.back() - 0.1f) < 1.0e-5f && left.back() == 0.0f);
}

// ---------------------------------------------------------------- Cables

// ---------------------------------------------------------------- The mixer's effects

// A mixer on its own, one channel playing a tone or nothing; everything else at rest.
struct MixerBench
{
    using Returns = omega::rack::RackReturns;
    explicit MixerBench (int blockSize = 256) : block (blockSize), in ((size_t) blockSize), zero ((size_t) blockSize), left ((size_t) blockSize),
                                                right ((size_t) blockSize), ownLeft ((size_t) blockSize), ownRight ((size_t) blockSize)
    {
        mixer.prepare (48000.0, block);
        give();
        mixer.setRoutes (routes);
        mixer.skipGlides();
    }
    void give()
    {
        mixer.returns.set (effects);
        mixer.setSettings (channels, 0.0f);
    }
    // Plays this long; the main out's left side.
    std::vector<float> play (double seconds, bool tone)
    {
        std::vector<float> out;
        for (int b = 0; b < (int) (seconds * 48000.0) / block; ++b)
        {
            for (int n = 0; n < block; ++n, ++time)
                in[(size_t) n] = tone ? 0.25f * (float) std::sin (time * 2.0 * 3.14159265358979 * 220.0 / 48000.0) : 0.0f;
            std::array<omega::rack::RackMixer::ChannelInput, numChannels> inputs {};
            inputs.fill ({ zero.data(), zero.data() });
            inputs[0] = { in.data(), in.data() };
            std::array<omega::rack::RackMixer::OwnOutput, numChannels> own {};
            own[0] = { ownLeft.data(), ownRight.data() };
            give();
            mixer.setRoutes (routes);
            mixer.process (inputs, left.data(), right.data(), own, block);
            out.insert (out.end(), left.begin(), left.end());
        }
        return out;
    }

    const int block;
    omega::rack::RackMixer mixer;
    std::array<omega::rack::RackMixer::ChannelSettings, numChannels> channels {};
    std::array<bool, numChannels> routes {};
    Returns::Settings effects;
    std::vector<float> in, zero, left, right, ownLeft, ownRight;
    int time = 0;
};

void checkReturnsArriveSleepAndWake()
{
    using Returns = omega::rack::RackReturns;
    const char* const names[] = { "mod", "delay", "reverb" };
    for (int e = 0; e < Returns::numReturns; ++e)
    {
        MixerBench dry, bench;
        bench.effects.delay.feedback = 0.0f;
        bench.effects.reverb.decay = 0.3f;
        CHECK (maxDifference (dry.play (0.2, true), bench.play (0.2, true)) == 0.0f && bench.mixer.returns.isAsleep (e)); // nothing sent
        bench.channels[0].sendDb[(size_t) e] = 0.0f;
        CHECK (maxDifference (dry.play (1.0, true), bench.play (1.0, true)) > 0.02f && ! bench.mixer.returns.isAsleep (e));

        // After the sound stops it rings out, then sleeps, silent; and wakes for the next.
        bench.play (8.0, false);
        CHECK (bench.mixer.returns.isAsleep (e));
        CHECK (peak (bench.play (0.1, false)) == 0.0f);
        bench.mixer.returns.peaks[(size_t) e].takeLeft();
        bench.play (1.0, true);
        const float woken = bench.mixer.returns.peaks[(size_t) e].takeLeft();
        std::printf ("  %s return, woken: peak %.3f\n", names[e], (double) woken);
        CHECK (woken > 0.02f && ! bench.mixer.returns.isAsleep (e));

        // Its MUTE takes it away and leaves the channel.
        bench.effects.strips[(size_t) e].mute = true;
        bench.play (0.2, true);
        dry.time = bench.time;
        CHECK (maxDifference (dry.play (0.2, true), bench.play (0.2, true)) < 1.0e-5f);
    }
}

void checkOwnOutStillFeedsTheEffects()
{
    // A channel on its own output: its own sound is there alone, its reverb in the main out.
    MixerBench bench;
    bench.routes[0] = true;
    bench.play (0.2, true);
    CHECK (peak (bench.play (0.2, true)) == 0.0f && peak (bench.ownLeft) > 0.1f);
    bench.channels[0].sendDb[MixerBench::Returns::reverb] = 0.0f;
    CHECK (peak (bench.play (1.0, true)) > 0.01f);
}

void checkEffectChangesInSmallBlocks()
{
    // Every type and setting changed while a tone plays, sixteen samples at a time: no step in what the effects add beyond
    // what they make by themselves, nothing not a number, and no memory asked for.
    MixerBench bench (16);
    for (auto& send : bench.channels[0].sendDb)
        send = 0.0f;
    const auto steepest = [] (const std::vector<float>& s)
    {
        float most = 0.0f;
        for (size_t i = 1; i < s.size(); ++i)
            most = std::max (most, std::abs (s[i] - s[i - 1]));
        return most;
    };
    bench.play (1.0, true);
    float steady = 0.0f, changing = 0.0f;
    for (int i = 0; i < 24; ++i)
    {
        bench.effects.modulation = omega::ModulationEffect::startingSettings (i % 4);
        bench.effects.reverb = omega::Reverb::startingSettings ((i + 1) % 4);
        std::vector<float> after, later;
        after = bench.play (0.05, true);
        bench.play (0.3, true);
        later = bench.play (0.2, true);
        CHECK (allFinite (after) && allFinite (later));
        changing = std::max (changing, steepest (after));
        steady = std::max (steady, steepest (later));
    }
    std::printf ("  steepest step: %.4f while changing, %.4f steady\n", (double) changing, (double) steady);
    CHECK (changing < 1.5f * steady);

    std::array<omega::rack::RackMixer::ChannelInput, numChannels> inputs {};
    inputs.fill ({ bench.in.data(), bench.in.data() });
    const int before = allocationsHere;
    for (int i = 0; i < 4000; ++i)
    {
        bench.effects.modulation = omega::ModulationEffect::startingSettings (i / 100 % 4);
        bench.effects.reverb = omega::Reverb::startingSettings (i / 130 % 4);
        bench.effects.delay.timeMs = 100.0f + (float) (i % 700);
        bench.mixer.channelInserts[(size_t) (i % 8)].set (i / 90 % omega::numInsertTypes, i % 500 > 100, { 0.3f, 0.6f, 0.5f, 0.8f });
        bench.mixer.masterInserts[0].set (i / 70 % omega::numInsertTypes, true, { 0.3f, 0.6f, 0.5f, 0.8f });
        bench.give();
        bench.mixer.process (inputs, bench.left.data(), bench.right.data(), {}, 16);
    }
    CHECK (allocationsHere == before);
}

void checkInserts()
{
    // No parameter from 0 to 1 moves in coarse steps.
    {
        auto rack = makeRack();
        for (auto* param : rack->getParameters())
            if (auto* f = dynamic_cast<juce::AudioParameterFloat*> (param); f != nullptr && f->range.start == 0.0f && f->range.end == 1.0f)
                CHECK (std::abs (f->convertFrom0to1 (0.16667f) - 0.16667f) < 0.0001f);
    }

    // An insert changes its own channel and no other, before the level and the sends; the master's change the main out alone.
    const auto make = [] (std::function<void (RackProcessor&)> settings, bool own)
    {
        auto rack = makeRack ({ "dfam", "mother32" });
        if (own)
            ownOutputs (*rack);
        settings (*rack);
        return render (*rack, 1.0);
    };
    const auto plain = make ([] (RackProcessor&) {}, true);
    const auto crushed = make ([] (RackProcessor& r) { setPlainValue (r, "mix.1.insertType", (float) omega::Insert::crusher); setPlainValue (r, "mix.1.insertKnob1", 0.1f); }, true);
    CHECK (maxDifference (plain[auxChannel (1)], crushed[auxChannel (1)]) > 0.01f && maxDifference (plain[auxChannel (2)], crushed[auxChannel (2)]) == 0.0f);
    const auto off = make ([] (RackProcessor& r) { setPlainValue (r, "mix.1.insertType", (float) omega::Insert::crusher); setParameter (r, "mix.1.insertOn", 0.0f); }, true);
    CHECK (maxDifference (plain[auxChannel (1)], off[auxChannel (1)]) == 0.0f);
    // A limiter delays the sound, so a channel does not take one, whatever a host asks for.
    const auto limited = make ([] (RackProcessor& r) { setPlainValue (r, "mix.1.insertType", (float) omega::Insert::limiter); }, true);
    CHECK (maxDifference (plain[auxChannel (1)], limited[auxChannel (1)]) == 0.0f);

    // The master limited to -20 dB, whatever its level.
    const auto& knobs = omega::insertType ((int) omega::Insert::limiter).knobs;
    const auto main = make ([&] (RackProcessor& r)
    {
        setPlainValue (r, "master.2.insertType", (float) omega::Insert::limiter);
        setPlainValue (r, "master.2.insertKnob1", knobs[0].placeOf (12.0f));
        setPlainValue (r, "master.2.insertKnob2", knobs[1].placeOf (-20.0f));
    }, false);
    std::printf ("  the master limited to 0.100: %.3f\n", (double) peak (main[mainLeft]));
    CHECK (peak (main[mainLeft]) < 0.1001f && peak (main[mainLeft]) > 0.05f);
}

void checkEffectsOffIsTheOldRack()
{
    // A project from before the mixer page has none of its parameters: they come back as they start, doing nothing.
    const auto isNew = [] (const juce::String& id) { return id.startsWith ("return.") || id.contains (".send") || id.contains (".insert") || id == "master.ceiling"; };
    auto old = makeRack ({ "dfam", "mother32" });
    juce::MemoryBlock saved;
    old->getStateInformation (saved);
    std::unique_ptr<juce::XmlElement> xml (juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize()));
    CHECK (xml != nullptr);
    if (xml == nullptr)
        return;
    int removed = 0;
    std::function<void (juce::XmlElement&)> strip = [&] (juce::XmlElement& e)
    {
        for (int i = e.getNumChildElements(); --i >= 0;)
        {
            auto* child = e.getChildElement (i);
            if (isNew (child->getStringAttribute ("id")))
            {
                e.removeChildElement (child, true);
                ++removed;
            }
            else
                strip (*child);
        }
    };
    strip (*xml);
    std::printf ("  %d parameters taken out of the save\n", removed);
    CHECK (removed > 0);
    juce::AudioProcessor::copyXmlToBinary (*xml, saved);

    auto rack = makeRack();
    for (const auto* id : { "mix.1.sendReverb", "mix.2.sendMod", "return.mod.type", "return.delay.feedback", "master.ceiling" })
        setParameter (*rack, id, 1.0f);
    rack->setStateInformation (saved.getData(), (int) saved.getSize());
    for (auto* param : rack->getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (param); p != nullptr && isNew (p->paramID))
            if (std::abs (p->getValue() - p->getDefaultValue()) > 1.0e-6f)
            {
                std::printf ("  %s is not back at its start\n", p->paramID.toRawUTF8());
                ++failures;
            }
}

void checkMixerPageLayout()
{
    // Its controls never lie over each other, at any height, whichever type the MOD effect has.
    RackProcessor rack;
    omega::ui::StatusBar status;
    omega::ui::OmegaLookAndFeel look;
    juce::LookAndFeel::setDefaultLookAndFeel (&look);
    {
        omega::rack::RackMixerPage page (rack, status);
        for (int type = 0; type < omega::numInsertTypes; ++type)
        {
            setPlainValue (rack, "return.mod.type", (float) (type % 4));
            setPlainValue (rack, "mix.1.insertType", (float) type);
            setPlainValue (rack, "master.2.insertType", (float) type);
            for (const int height : { 700, 888, 1059, 1128, 2000 })
            {
                page.setRoom (height);
                CHECK (page.overlaps().isEmpty());
            }
        }
    }
    juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
}

void checkInstrumentsPlayBigHostBlocks()
{
    // Each instrument on its own, as a plugin: a host block of twice the prepared size, with a note
    // at prepared + 10, plays the same samples as two prepared-size blocks with the note at sample 10
    // of the second (it used to give silence and drop the block's MIDI).
    constexpr int prepared = 256;
    const auto note = juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100);
    for (const auto& type : omega::rack::instrumentTypes())
    {
        auto big = type.create(), pieces = type.create();
        Channels bigOut, piecesOut;
        for (auto* p : { big.get(), pieces.get() })
        {
            p->setCanSyncToHost (false);
            prepare (*p, defaultRate, prepared);
            p->startSequencer();
        }
        process (*big, 2 * prepared, 1, bigOut, [&] (int, juce::MidiBuffer& m) { m.addEvent (note, prepared + 10); });
        process (*pieces, prepared, 2, piecesOut, [&] (int b, juce::MidiBuffer& m) { if (b == 1) m.addEvent (note, 10); });
        process (*big, prepared, 200, bigOut);
        process (*pieces, prepared, 200, piecesOut);
        CHECK (allFinite (bigOut[0]));
        if (type.kind != omega::rack::InstrumentType::sequencers) // which sound through others only
            CHECK (peak (bigOut[0]) > silenceThreshold);
        CHECK (maxDifference (bigOut[0], piecesOut[0]) == 0.0f);
        // The big block itself was played, not left silent.
        CHECK (peak (std::vector<float> (bigOut[0].begin(), bigOut[0].begin() + 2 * prepared))
               == peak (std::vector<float> (piecesOut[0].begin(), piecesOut[0].begin() + 2 * prepared)));
        for (auto* p : { big.get(), pieces.get() })
            p->releaseResources();

        // Two and a half prepared blocks (a short last piece), and a zero-length block that only
        // carries a note-off: the note stops, as it does when the note-off comes in a normal block.
        auto odd = type.create(), whole = type.create();
        Channels oddOut, wholeOut;
        for (auto* p : { odd.get(), whole.get() })
        {
            p->setCanSyncToHost (false);
            prepare (*p, defaultRate, prepared);
        }
        const int oddBlock = 5 * prepared / 2;
        process (*odd, oddBlock, 1, oddOut, [&] (int, juce::MidiBuffer& m) { m.addEvent (note, oddBlock - 3); });
        process (*whole, oddBlock, 1, wholeOut, [&] (int, juce::MidiBuffer& m) { m.addEvent (note, oddBlock - 3); });
        CHECK (maxDifference (oddOut[0], wholeOut[0]) == 0.0f);
        const auto off = juce::MidiMessage::noteOff (1, 60);
        juce::AudioBuffer<float> empty (odd->getTotalNumOutputChannels(), 0);
        juce::MidiBuffer flush;
        flush.addEvent (off, 0);
        odd->processBlock (empty, flush);
        process (*whole, prepared, 1, wholeOut, [&] (int, juce::MidiBuffer& m) { m.addEvent (off, 0); });
        process (*odd, prepared, 1, oddOut);
        process (*odd, prepared, 400, oddOut);
        process (*whole, prepared, 400, wholeOut);
        CHECK (maxDifference (oddOut[0], wholeOut[0]) == 0.0f);
        for (auto* p : { odd.get(), whole.get() })
            p->releaseResources();
    }
}

void checkCablesRefused()
{
    auto rack = makeRack ({ "dfam", "mother32" });
    CHECK (! rack->addCable ({ 0, "nope", 1, "vco1VOct", {} }));        // no such output
    CHECK (! rack->addCable ({ 0, "vcaEg", 1, "nope", {} }));           // no such input
    CHECK (! rack->addCable ({ 0, "clock", 1, "tempo", {} }));          // DFAM's clock output is hidden
    CHECK (! rack->addCable ({ 0, "vcaEg", 1, "vca", {} }));            // an output id used as an input
    CHECK (! rack->addCable ({ 2, "vca", 1, "vco1VOct", {} }));         // from an empty slot
    CHECK (! rack->addCable ({ 0, "vcaEg", 2, "vco1VOct", {} }));       // into an empty slot
    CHECK (! rack->addCable ({ 0, "vca", rackJacks, "out9", {} }));     // no OUT 9
    CHECK (! rack->addCable ({ rackJacks, "out1", 1, "extAudio", {} })); // the OUT jacks are inputs only
    CHECK (! rack->addCable ({ -1, "vca", 1, "extAudio", {} }));
    CHECK (! rack->addCable ({ 0, "vca", rackJacks + 1, "extAudio", {} }));
    CHECK (rack->getCables().empty());
}

void checkCableChangesOnlyItsDestination()
{
    auto plainRack = makeRack ({ "dfam", "mother32" });
    ownOutputs (*plainRack);
    const auto plain = render (*plainRack);

    // DFAM's VCA envelope into the Mother-32's pitch (at default knobs EXT AUDIO and GATE are inaudible
    // on the Mother-32, so a pitch input it is).
    auto rack = makeRack ({ "dfam", "mother32" });
    ownOutputs (*rack);
    CHECK (rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", juce::Colours::red }));
    CHECK (rack->getCables().size() == 1);
    const auto patched = render (*rack);
    std::printf ("  cable DFAM VCA EG -> Mother-32 1V/OCT: OUT 2 max difference %.3f\n",
                 (double) maxDifference (plain[auxChannel (2)], patched[auxChannel (2)]));
    CHECK (maxDifference (plain[auxChannel (2)], patched[auxChannel (2)]) > 0.01f);
    CHECK (maxDifference (plain[auxChannel (1)], patched[auxChannel (1)]) == 0.0f); // the source is untouched

    // Plugged in and pulled out again before playing: the unpatched sound (the input is no longer
    // taken from outside).
    auto pulled = makeRack ({ "dfam", "mother32" });
    CHECK (pulled->addCable ({ 0, "vcaEg", 1, "vco1VOct", {} }));
    pulled->removeCable (1, "vco1VOct");
    CHECK (pulled->getCables().empty());
    ownOutputs (*pulled);
    const auto pulledOut = render (*pulled);
    CHECK (maxDifference (plain[auxChannel (1)], pulledOut[auxChannel (1)]) == 0.0f);
    CHECK (maxDifference (plain[auxChannel (2)], pulledOut[auxChannel (2)]) == 0.0f);
}

void checkCableUnplugsOwnCable()
{
    auto rack = makeRack ({ "dfam", "mother32" });
    auto& m32 = *rack->instrument (1);

    // The Mother-32's own cables in two inputs.
    setParameter (m32, "cable.vco1VOct", 1.0f);
    setParameter (m32, "cable.vcfCutoff", 1.0f);
    CHECK (parameterValue (m32, "cable.vco1VOct") == 1.0f && parameterValue (m32, "cable.vcfCutoff") == 1.0f);

    // A rack cable into one of them takes out that input's own cable only.
    CHECK (rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", {} }));
    CHECK (parameterValue (m32, "cable.vco1VOct") == 0.0f);
    CHECK (parameterValue (m32, "cable.vcfCutoff") == 1.0f);

    // A second rack cable into the same input replaces the first: one jack, one cable.
    CHECK (rack->addCable ({ 0, "vcoEg", 1, "vco1VOct", juce::Colours::blue }));
    CHECK (rack->getCables().size() == 1);
    CHECK (rack->getCables().front().fromJack == "vcoEg");

    // A cable into an OUT jack leaves the instrument's own cables alone.
    CHECK (rack->addCable ({ 1, "vcoSaw", rackJacks, "out2", {} }));
    CHECK (parameterValue (m32, "cable.vcfCutoff") == 1.0f);
    CHECK (rack->getCables().size() == 2);
}

void checkStackedCablesAdd()
{
    // DFAM's two oscillators into OUT 1, apart and together: together is the two added.
    const auto outOne = [] (std::initializer_list<std::pair<const char*, const char*>> cables)
    {
        auto rack = makeRack ({ "dfam" });
        for (const auto& [from, to] : cables)
            CHECK (rack->addCable ({ 0, from, rackJacks, to, {} }));
        CHECK (rack->getCables().size() == cables.size());
        return render (*rack)[0];
    };
    const auto first = outOne ({ { "vco1", "out1" } }), second = outOne ({ { "vco2", "out1" } });
    const auto both = outOne ({ { "vco1", "out1" }, { "vco2", "out1.2" } }), otherPlaces = outOne ({ { "vco2", "out1.4" }, { "vco1", "out1.3" } });
    std::vector<float> sum (first.size());
    for (size_t i = 0; i < sum.size(); ++i)
        sum[i] = first[i] + second[i];
    std::printf ("  two cables in OUT 1: %.6f from the two added\n", (double) maxDifference (both, sum));
    CHECK (maxDifference (both, sum) < 1.0e-4f && maxDifference (both, first) > 0.01f);
    CHECK (maxDifference (both, otherPlaces) == 0.0f); // whichever places they take, in whatever order
    CHECK (maxDifference (outOne ({ { "vco1", "out1" }, { "vco1", "out1.2" } }), first) == 0.0f); // one signal twice is one signal

    // An instrument's own cable and one from another slot in one input: neither pushes the other out.
    const auto pitched = [] (bool own, bool other)
    {
        auto rack = makeRack ({ "dfam", "mother32" });
        ownOutputs (*rack);
        auto& m32 = *rack->instrument (1);
        if (own)
            setPlainValue (m32, "cable.vco1VOct", (float) (3 + m32.patchBay().findOutput ("lfoTri")));
        if (other)
            CHECK (rack->addCable ({ 0, "vcaEg", 1, "vco1VOct.2", {} }));
        CHECK (! own || parameterValue (m32, "cable.vco1VOct") > 0.0f);
        return render (*rack)[auxChannel (2)];
    };
    const auto together = pitched (true, true);
    CHECK (maxDifference (together, pitched (true, false)) > 0.01f);
    CHECK (maxDifference (together, pitched (false, true)) > 0.01f);

    // The fifth place there isn't.
    auto rack = makeRack ({ "dfam" });
    CHECK (! rack->addCable ({ 0, "vco1", rackJacks, "out1.5", {} }));
}

void checkFeedbackStaysFinite()
{
    // Each instrument's VCA into the other's audio input, and an envelope into a pitch: a loop
    // through both slots, which the one-sample cable delay makes playable.
    auto rack = makeRack ({ "dfam", "mother32" });
    CHECK (rack->addCable ({ 0, "vca", 1, "extAudio", {} }));
    CHECK (rack->addCable ({ 1, "vca", 0, "extAudio", {} }));
    CHECK (rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", {} }));
    const auto out = render (*rack, 4.0);
    std::printf ("  feedback loop: main peak %.3f\n", (double) peak (out[mainLeft]));
    CHECK (allFinite (out[mainLeft]));
    CHECK (peak (out[mainLeft]) > silenceThreshold);
    CHECK (peak (out[mainLeft]) < 20.0f);
}

void checkDfamClocksMother32()
{
    // Stage R2's "done when": a DFAM clock patched into the Mother-32 steps its sequencer. The
    // Mother-32's tempo is at its slowest and its TEMPO jack takes a clock; DFAM's TRIGGER (one pulse
    // per step) goes into it. Both gates are patched to OUT jacks to count the steps.
    const auto setUp = [] (bool clocked)
    {
        auto rack = makeRack ({ "dfam", "mother32" });
        ownOutputs (*rack);
        auto& m32 = *rack->instrument (1);
        setParameter (m32, "tempo", 0.0f);                // 40 BPM, 2.7 steps a second
        setPlainValue (*rack->instrument (0), "tempo", 10.0f); // DFAM: 10 steps a second
        setParameter (m32, "tempoInput", 1.0f); // Clock
        for (int s = 0; s < 2; ++s)
            setParameter (*rack->instrument (s), "hostSync", 0.0f); // each at its own tempo, not the rack's
        if (clocked)
            CHECK (rack->addCable ({ 0, "trigger", 1, "tempo", {} }));
        CHECK (rack->addCable ({ 0, "trigger", rackJacks, "out3", {} })); // an output feeds any number of inputs
        CHECK (rack->addCable ({ 1, "gate", rackJacks, "out4", {} }));
        return rack;
    };

    auto freeRack = setUp (false), clockedRack = setUp (true);
    const auto free = render (*freeRack, 4.0), clocked = render (*clockedRack, 4.0);
    const double dfamSteps = crossingsPerSecond (clocked[auxChannel (3)], defaultRate, 2.5f);
    const double freeSteps = crossingsPerSecond (free[auxChannel (4)], defaultRate, 2.5f);
    const double clockedSteps = crossingsPerSecond (clocked[auxChannel (4)], defaultRate, 2.5f);
    std::printf ("  steps per second: DFAM trigger %.2f, Mother-32 alone %.2f, Mother-32 clocked by DFAM %.2f\n", dfamSteps,
                 freeSteps, clockedSteps);
    CHECK (dfamSteps > 1.0);
    // Clocked, the Mother-32's gates follow DFAM's steps (a rest or a tie can only lose a few),
    // and clearly outpace its own slowest tempo.
    CHECK (clockedSteps <= dfamSteps + 0.5);
    CHECK (clockedSteps >= 0.5 * dfamSteps);
    CHECK (clockedSteps > 2.0 * freeSteps);
}

// The length of one cycle, in samples: the shortest shift at which the sound is nearly itself again.
int cycleOf (const std::vector<float>& s, size_t from)
{
    constexpr int longest = 1600, window = 4800;
    if (from + (size_t) (longest + window) > s.size())
        return 0;
    std::vector<double> alike ((size_t) longest);
    for (int lag = 30; lag < longest; ++lag)
    {
        double both = 0.0, one = 1.0e-12, other = 1.0e-12;
        for (int i = 0; i < window; ++i)
        {
            const double a = s[from + (size_t) i], b = s[from + (size_t) (i + lag)];
            both += a * b;
            one += a * a;
            other += b * b;
        }
        alike[(size_t) lag] = both / std::sqrt (one * other);
    }
    const double best = *std::max_element (alike.begin(), alike.end());
    for (int lag = 31; lag + 1 < longest; ++lag)
        if (alike[(size_t) lag] > 0.97 * best && alike[(size_t) lag] >= alike[(size_t) lag - 1] && alike[(size_t) lag] >= alike[(size_t) lag + 1])
            return lag;
    return 0;
}

// Two cables, pitch and gate, are all the 1601 and the BQ-10 need to play a synth: a note for every step, and the note its
// slider or knob says, the same as the synth plays from a keyboard.
void checkSequencersPlaySynthsByCable()
{
    struct Sequencer { const char *type, *pitch, *gate; };
    struct Synth { const char *type, *pitch, *gate, *gateOut; };
    for (const auto& synth : { Synth { "pro1", "oscCv", "gateClock", "gate" }, { "monopoly", "cvIn", "trigIn", "trigOut" }, { "td3mo", "cvIn", "gateIn", "gate" } })
    {
        const auto steady = [&] (RackProcessor& rack, int slot) // a plain sound that holds its pitch
        {
            auto& p = *rack.instrument (slot);
            for (const char* id : { "detune", "glide", "portamento", "resonance" })
                if (p.getState().getParameter (id) != nullptr)
                    setPlainValue (p, id, 0.0f);
        };
        auto byKeys = std::make_unique<RackProcessor>();
        byKeys->setCanSyncToHost (false);
        byKeys->enableAllBuses();
        byKeys->setInstrument (0, synth.type);
        steady (*byKeys, 0);
        const auto played = render (*byKeys, 1.0, [] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 90), 0); });
        const int wanted = cycleOf (played[mainLeft], 9600);
        CHECK (wanted > 0);

        for (const auto& from : { Sequencer { "seq1601", "seqA", "clockedGate" }, { "bq10", "chA", "multipleTrig" }, { "sq1", "cvA", "gateA" } })
        {
            const auto patched = [&]
            {
                auto rack = std::make_unique<RackProcessor>();
                rack->setCanSyncToHost (false);
                rack->transport().expectDaw (false);
                rack->transport().setSwitchedOn (true);
                rack->enableAllBuses();
                putPlaying (*rack, numChannels, from.type);
                rack->setInstrument (1, synth.type);
                steady (*rack, 1);
                if (rack->instrument (1)->getState().getParameter ("clockSource") != nullptr)
                    setParameter (*rack->instrument (1), "clockSource", 1.0f); // its own pattern waits for SYNC IN, so only the cables play it
                const bool is1601 = juce::String (from.type) == "seq1601";
                for (int i = 1; i <= 16; ++i) // a volt from every step: an octave over the low C
                    if (const auto id = is1601 ? "step" + juce::String (i) : "a" + juce::String (i); rack->instrument (numChannels)->getState().getParameter (id) != nullptr)
                        setPlainValue (*rack->instrument (numChannels), id, is1601 ? 0.2f : 0.5f);
                CHECK (rack->addCable ({ numChannels, from.pitch, 1, synth.pitch, {} }));
                CHECK (rack->addCable ({ numChannels, from.gate, 1, synth.gate, {} }));
                return rack;
            };
            auto rack = patched();
            ownOutputs (*rack);
            CHECK (rack->addCable ({ numChannels, from.gate, rackJacks, "out3", {} }));
            CHECK (rack->addCable ({ 1, synth.gateOut, rackJacks, "out4", {} }));
            const auto out = render (*rack, 3.0);
            const double steps = crossingsPerSecond (out[auxChannel (3)], defaultRate, 2.5f), notes = crossingsPerSecond (out[auxChannel (4)], defaultRate, 2.5f);

            // The pitch is measured on one long note: the slowest clock, so a step lasts half a second.
            auto held = patched();
            setPlainValue (*held->instrument (numChannels), "clockRate", 30.0f);
            setParameter (*held->instrument (numChannels), "syncSource", 0.0f);
            const auto tone = render (*held, 2.0);
            size_t at = 0; // just after a note has begun
            const auto& sound = tone[mainLeft];
            for (size_t i = 24000; i < sound.size() && at == 0; ++i)
                if (std::fabs (sound[i]) > 0.02f)
                    at = i;
            const int got = cycleOf (sound, at + 480);
            std::printf ("  %s plays %s: %.2f steps and %.2f notes a second, a cycle of %d samples (%d from a key)\n", from.type, synth.type, steps, notes, got, wanted);
            CHECK (steps > 2.0 && std::fabs (steps - notes) < 0.5);
            CHECK (peak (tone[mainLeft]) > 0.02f);
            CHECK (std::abs (got - wanted) <= 2 + wanted / 100);
        }
    }
}

// A slot set to one channel hears it as channel 1, whichever slot it is: a key pressed on slot A's channel goes through the
// SQ-1 to a synth. A slot that listens to all of them can tell them apart.
void checkASlotsChannelIsItsInstrumentsFirst()
{
    auto rack = makeRack ({ "monopoly" });
    rack->transport().setSwitchedOn (false); // only while it stands still does the SQ-1 take keys
    rack->setInstrument (numChannels, "sq1");
    CHECK (rack->addCable ({ numChannels, "cvA", 0, "cvIn", {} }));
    CHECK (rack->addCable ({ numChannels, "gateA", 0, "trigIn", {} }));
    const auto& bay = rack->instrument (numChannels)->patchBay();
    const auto volts = [&bay] (const char* jack) { return bay.readOutput (bay.findOutput (jack)); };
    const auto play = [&rack] (int channel, int note)
    {
        prepare (*rack, defaultRate, defaultBlock);
        Channels out;
        process (*rack, defaultBlock, 50, out, [=] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (juce::MidiMessage::noteOn (channel, note, (juce::uint8) 90), 0); });
        return out;
    };
    const int channel = rack->midiChannel (numChannels);
    CHECK (channel > 2);
    const auto sound = play (channel, 48);
    CHECK (std::fabs (volts ("cvA") - 1.0f) < 0.01f && volts ("gateA") > 5.0f && volts ("gateB") < 5.0f);
    CHECK (peak (sound[mainLeft]) > 0.02f);
    rack->setMidiChannel (numChannels, RackProcessor::midiAllChannels);
    play (2, 60);
    CHECK (std::fabs (volts ("cvB") - 2.0f) < 0.01f && volts ("gateB") > 5.0f);
}

// Every sequencer plays a synth or a drum that has none, with one cable: silent without it.
void checkSequencersPlayWhatHasNone()
{
    struct Sequencer { const char *type, *gate; };
    struct Player { const char *type, *gate; };
    for (const auto& from : { Sequencer { "seq1601", "clockedGate" }, { "bq10", "multipleTrig" }, { "rs9", "trig1" }, { "sq1", "gateA" }, { "oxione", "gate1" }, { "sq64", "gateA" } })
        for (const auto& to : { Player { "monopoly", "trigIn" }, { "sy1", "trig1" }, { "sds3", "mic1" } })
        {
            auto rack = makeRack ({ to.type });
            rack->setInstrument (numChannels, from.type);
            auto& sequencer = *rack->instrument (numChannels);
            sequencer.getPresets().loadFactory (0); // a pattern to play
            sequencer.startSequencer();
            const auto without = render (*rack, 1.0);
            CHECK (rack->addCable ({ numChannels, from.gate, 0, to.gate, {} }));
            const auto with = render (*rack, 2.0);
            std::printf ("  %s plays %s: peak %.3f, %.3f before the cable\n", from.type, to.type, (double) peak (with[mainLeft]), (double) peak (without[mainLeft]));
            CHECK (peak (without[mainLeft]) < silenceThreshold);
            CHECK (peak (with[mainLeft]) > 0.02f);
        }
}

// Sequencers take none of the channels: every channel full and sequencers beside them, each goes only where it belongs, and
// the sound is the same with them as without.
void checkSequencersTakeNoChannel()
{
    auto rack = makeRack();
    CHECK (rack->freeSlotFor (false) == 0 && rack->freeSlotFor (true) == numChannels);
    rack->setInstrument (0, "seq1601");
    rack->setInstrument (numChannels, "dfam");
    CHECK (rack->instrument (0) == nullptr && rack->instrument (numChannels) == nullptr);

    auto plain = makeRack();
    for (int n = 0; n < numChannels; ++n)
        for (auto* r : { rack.get(), plain.get() })
            putPlaying (*r, n, n % 2 == 0 ? "dfam" : "mother32");
    CHECK (rack->freeSlotFor (false) == -1 && rack->freeSlotFor (true) == numChannels);
    for (const auto* type : { "seq1601", "bq10", "rs9", "sq1", "oxione", "sq64" })
        putPlaying (*rack, rack->freeSlotFor (true), type);
    CHECK (rack->freeSlotFor (true) == numChannels + 6);
    for (auto* r : { rack.get(), plain.get() })
        ownOutputs (*r);
    const auto with = render (*rack), without = render (*plain);
    for (int n = 1; n <= numChannels; ++n)
    {
        CHECK (peak (with[(size_t) auxChannel (n)]) > silenceThreshold);
        CHECK (maxDifference (with[(size_t) auxChannel (n)], without[(size_t) auxChannel (n)]) == 0.0f);
    }
}

// Saved with sequencers and loaded again; and a rack saved while sequencers still shared the eight slots, whose sequencers
// move to their own with their cables.
void checkSequencerSlotsAreSaved()
{
    auto rack = makeRack ({ "dfam", "monopoly", "seq1601", "bq10" });
    const int first = numChannels, second = numChannels + 1;
    CHECK (rack->instrumentType (first) == "seq1601" && rack->instrumentType (second) == "bq10");
    rack->setMidiChannel (second, 3);
    CHECK (rack->addCable ({ second, "chA", 1, "cvIn", juce::Colours::red }));
    CHECK (rack->addCable ({ first, "clockedGate", rackJacks, "out3", {} }));
    juce::MemoryBlock saved;
    rack->getStateInformation (saved);
    auto loaded = makeRack();
    const auto holdsTheSame = [&] (int monopolySlot)
    {
        CHECK (loaded->instrumentType (0) == "dfam" && loaded->instrumentType (monopolySlot) == "monopoly");
        CHECK (loaded->instrumentType (first) == "seq1601" && loaded->instrumentType (second) == "bq10" && loaded->midiChannel (second) == 3);
        const auto pitch = loaded->findCable (monopolySlot, "cvIn"), out = loaded->findCable (rackJacks, "out3");
        CHECK (pitch.has_value() && pitch->fromSlot == second && pitch->fromJack == "chA" && pitch->colour == juce::Colours::red);
        CHECK (out.has_value() && out->fromSlot == first);
        CHECK (loaded->getCables().size() == 2);
    };
    loaded->setStateInformation (saved.getData(), (int) saved.getSize());
    holdsTheSame (1);

    // The same rack as it used to be saved: the DFAM in slot 1, the 1601 in 2, the MonoPoly in 3, the BQ-10 in 4.
    const std::map<juce::String, juce::String> oldNames { { "s0", "0" }, { "q0", "1" }, { "s1", "2" }, { "q1", "3" }, { "rack", "8" } };
    const auto xml = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
    CHECK (xml != nullptr);
    if (auto* slots = xml->getChildByName ("Slots"))
        for (int i = slots->getNumChildElements(); --i >= 0;)
        {
            auto* slot = slots->getChildElement (i);
            const auto old = oldNames.find (slot->getStringAttribute ("index"));
            if (old == oldNames.end())
                slots->removeChildElement (slot, true);
            else
                slot->setAttribute ("index", old->second);
        }
    if (auto* cables = xml->getChildByName ("Cables"))
        for (auto* cable : cables->getChildIterator())
            for (const auto* end : { "fromSlot", "toSlot" })
                cable->setAttribute (end, oldNames.at (cable->getStringAttribute (end)));
    juce::MemoryBlock old;
    juce::AudioProcessor::copyXmlToBinary (*xml, old);
    loaded = makeRack();
    loaded->setStateInformation (old.getData(), (int) old.getSize());
    holdsTheSame (2); // a sound source stays where it was, on its own mixer channel
}

void checkOutJacks()
{
    // DFAM's VCO 1 into OUT 2: aux 2 carries it in place of slot 2's own output, not added to it, so
    // it is the same whether slot 2 holds a Mother-32 or nothing.
    auto withM32 = makeRack ({ "dfam", "mother32" });
    auto withEmpty = makeRack ({ "dfam" });
    auto mixM32 = makeRack ({ "dfam", "mother32" });
    auto mixEmpty = makeRack ({ "dfam" });
    for (auto* rack : { withM32.get(), withEmpty.get(), mixM32.get(), mixEmpty.get() })
        CHECK (rack->addCable ({ 0, "vco1", rackJacks, "out2", {} }));
    ownOutputs (*withM32);
    ownOutputs (*withEmpty);
    const auto a = render (*withM32), b = render (*withEmpty);
    CHECK (peak (a[auxChannel (2)]) > silenceThreshold);
    CHECK (maxDifference (a[auxChannel (2)], b[auxChannel (2)]) == 0.0f);
    CHECK (maxDifference (a[auxChannel (1)], b[auxChannel (1)]) == 0.0f);
    CHECK (maxDifference (render (*mixM32)[mainLeft], render (*mixEmpty)[mainLeft]) < 1.0e-5f); // and in the main out

    // OUT 2 differs from the Mother-32's own output.
    auto plain = makeRack ({ "dfam", "mother32" });
    ownOutputs (*plain);
    CHECK (maxDifference (render (*plain)[auxChannel (2)], a[auxChannel (2)]) > 0.01f);

    // Emptying slot 2 drops every cable to and from it; DFAM -> OUT 2 is DFAM's and stays.
    CHECK (withM32->addCable ({ 0, "vcaEg", 1, "vco1VOct", {} }));
    CHECK (withM32->addCable ({ 1, "vca", 0, "extAudio", {} }));
    CHECK (withM32->getCables().size() == 3);
    withM32->setInstrument (1, {});
    CHECK (withM32->getCables().size() == 1);
    CHECK (withM32->instrument (1) == nullptr);

    // Emptying slot 1 drops that last one too, and the rack falls silent.
    withM32->setInstrument (0, "");
    CHECK (withM32->getCables().empty());
    for (const auto& ch : render (*withM32)) // every output, own outputs included
        CHECK (peak (ch) == 0.0f);
}

// ---------------------------------------------------------------- MIDI

void checkMidiByChannel()
{
    // Two Mother-32s on channels 1 and 2 (the default: slot n hears channel n) sound identical until
    // a note arrives; a note changes the slots listening on its channel, or on All, and nothing else.
    const auto noteOn = [] (int channel)
    {
        return [channel] (int block, juce::MidiBuffer& m)
        {
            if (block == 20)
                m.addEvent (juce::MidiMessage::noteOn (channel, 84, (juce::uint8) 100), 100);
        };
    };

    const auto apart = [] (RackProcessor& rack) -> RackProcessor& { ownOutputs (rack); return rack; };
    auto quiet = makeRack ({ "mother32", "mother32" });
    apart (*quiet);
    CHECK (quiet->midiChannel (0) == 1 && quiet->midiChannel (1) == 2);
    const auto reference = render (*quiet);
    CHECK (maxDifference (reference[auxChannel (1)], reference[auxChannel (2)]) == 0.0f);

    auto onTwo = makeRack ({ "mother32", "mother32" });
    const auto two = render (apart (*onTwo), 3.0, noteOn (2));
    CHECK (maxDifference (two[auxChannel (1)], reference[auxChannel (1)]) == 0.0f);
    CHECK (maxDifference (two[auxChannel (2)], reference[auxChannel (2)]) > 0.01f);

    // Slot 1 on All: both hear channel 2, and play it the same.
    auto all = makeRack ({ "mother32", "mother32" });
    all->setMidiChannel (0, RackProcessor::midiAllChannels);
    const auto both = render (apart (*all), 3.0, noteOn (2));
    CHECK (maxDifference (both[auxChannel (1)], reference[auxChannel (1)]) > 0.01f);
    CHECK (maxDifference (both[auxChannel (1)], both[auxChannel (2)]) == 0.0f);

    // Channel 5: nobody listens.
    auto onFive = makeRack ({ "mother32", "mother32" });
    const auto five = render (apart (*onFive), 3.0, noteOn (5));
    CHECK (maxDifference (five[auxChannel (1)], reference[auxChannel (1)]) == 0.0f);
    CHECK (maxDifference (five[auxChannel (2)], reference[auxChannel (2)]) == 0.0f);

    // SysEx carries no channel either, but it is no clock: no slot is handed it, nothing changes.
    auto sysex = makeRack ({ "mother32", "mother32" });
    const juce::uint8 bytes[] = { 0x7d, 0x01, 0x02, 0x03 };
    const auto withSysex = render (apart (*sysex), 3.0, [&bytes] (int block, juce::MidiBuffer& m)
    {
        if (block == 20)
            m.addEvent (juce::MidiMessage::createSysExMessage (bytes, (int) sizeof (bytes)), 100);
    });
    CHECK (maxDifference (withSysex[auxChannel (1)], reference[auxChannel (1)]) == 0.0f);
    CHECK (maxDifference (withSysex[auxChannel (2)], reference[auxChannel (2)]) == 0.0f);

    // Out of range is clamped to All .. 16.
    onFive->setMidiChannel (0, 17);
    CHECK (onFive->midiChannel (0) == 16);
    onFive->setMidiChannel (0, -3);
    CHECK (onFive->midiChannel (0) == RackProcessor::midiAllChannels);
}

void checkMidiClockReachesEverySlot()
{
    // MIDI clock carries no channel: every slot follows it whatever channel it listens on.
    auto rack = makeRack ({ "mother32", "mother32", "dfam" });
    rack->setMidiChannel (1, 9);
    const auto clockEveryBlock = [] (int, juce::MidiBuffer& m) { m.addEvent (juce::MidiMessage::midiClock(), 0); };

    const auto clockActive = [&rack] (int slot)
    {
        if (auto* m32 = dynamic_cast<omega::mother32::Mother32Processor*> (rack->instrument (slot)))
            return m32->isMidiClockActive();
        if (auto* dfam = dynamic_cast<omega::dfam::DfamProcessor*> (rack->instrument (slot)))
            return dfam->isMidiClockActive();
        return false;
    };

    prepare (*rack, defaultRate, defaultBlock);
    Channels out;
    process (*rack, defaultBlock, 20, out);
    CHECK (! clockActive (0) && ! clockActive (1) && ! clockActive (2));
    process (*rack, defaultBlock, 20, out, clockEveryBlock);
    CHECK (clockActive (0));
    CHECK (clockActive (1));
    CHECK (clockActive (2));
    rack->releaseResources();
}

// ---------------------------------------------------------------- Save and load

void checkSaveLoadRendersIdentically()
{
    auto rack = makeRack ({ "dfam", "mother32" });
    rack->setMidiChannel (0, 5);
    rack->setMidiChannel (1, RackProcessor::midiAllChannels);
    CHECK (rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", juce::Colour (0xff12ab34) }));
    CHECK (rack->addCable ({ 1, "vca", 0, "extAudio", juce::Colour (0xff563412) }));
    CHECK (rack->addCable ({ 0, "vco2", rackJacks, "out3", juce::Colour (0xff0000ff) }));
    setParameter (*rack, "mix.2.level", 0.3f);
    setParameter (*rack, "mix.1.pan", 0.8f);
    // Channel 3 on its own output, so the cable into OUT 3 is heard on aux 3 (with OWN OUT off
    // aux 3 is silent and comparing it would compare silence with silence).
    setParameter (*rack, "mix.3.ownOut", 1.0f);
    render (*rack, 1.0); // played a while first, so the save is not just the starting state

    juce::MemoryBlock saved;
    rack->getStateInformation (saved);

    auto loaded = makeRack();
    loaded->setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (loaded->instrumentType (0) == "dfam" && loaded->instrumentType (1) == "mother32");
    for (int s = 2; s < numSlots; ++s)
        CHECK (loaded->instrument (s) == nullptr);
    CHECK (loaded->midiChannel (0) == 5 && loaded->midiChannel (1) == RackProcessor::midiAllChannels && loaded->midiChannel (2) == 3);
    CHECK (loaded->getCables().size() == 3);
    if (loaded->getCables().size() == 3)
    {
        const auto& c = loaded->getCables();
        CHECK (c[0].fromSlot == 0 && c[0].fromJack == "vcaEg" && c[0].toSlot == 1 && c[0].toJack == "vco1VOct");
        CHECK (c[0].colour == juce::Colour (0xff12ab34) && c[1].colour == juce::Colour (0xff563412));
        CHECK (c[2].toSlot == rackJacks && c[2].toJack == "out3");
    }
    for (const auto* id : { "mix.2.level", "mix.1.pan", "mix.3.ownOut" })
        CHECK (std::abs (loaded->getState().getParameter (id)->getValue() - rack->getState().getParameter (id)->getValue()) < 1.0e-6f);
    CHECK (loaded->getState().getParameter ("mix.3.ownOut")->getValue() == 1.0f);

    // Both restarted from the same state: the same samples, on the main out and on aux 3.
    rack->setStateInformation (saved.getData(), (int) saved.getSize());
    startAll (*rack);
    startAll (*loaded);
    const auto a = render (*rack), b = render (*loaded);
    CHECK (peak (a[mainLeft]) > silenceThreshold);
    CHECK (peak (a[auxChannel (3)]) > silenceThreshold);
    CHECK (maxDifference (a[mainLeft], b[mainLeft]) == 0.0f);
    CHECK (maxDifference (a[auxChannel (3)], b[auxChannel (3)]) == 0.0f);

    // Loading an empty rack's state empties every slot.
    juce::MemoryBlock empty;
    makeRack()->getStateInformation (empty);
    loaded->setStateInformation (empty.getData(), (int) empty.getSize());
    for (int s = 0; s < numSlots; ++s)
        CHECK (loaded->instrument (s) == nullptr);
    CHECK (loaded->getCables().empty());
}

// Where an instrument's sequencer is, as its panel shows it.
std::vector<std::uint32_t> placeOf (omega::SynthProcessor& p)
{
    if (auto* d = dynamic_cast<omega::dfam::DfamProcessor*> (&p)) return { (std::uint32_t) d->currentStep() };
    if (auto* d = dynamic_cast<omega::mother32::Mother32Processor*> (&p)) return { d->viewWord0() };
    if (auto* d = dynamic_cast<omega::subharmonicon::SubharmoniconProcessor*> (&p)) return { d->stepLights() };
    if (auto* d = dynamic_cast<omega::labyrinth::LabyrinthProcessor*> (&p)) return { d->bankView (0), d->bankView (1) };
    if (auto* d = dynamic_cast<omega::RhythmBoxProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::DrumMachineProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::bassline::BassLineProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::seq1601::Seq1601Processor*> (&p)) return { (std::uint32_t) d->position (0), (std::uint32_t) d->position (1) };
    if (auto* d = dynamic_cast<omega::bq10::Bq10Processor*> (&p)) return { (std::uint32_t) d->column() };
    if (auto* d = dynamic_cast<omega::sq1::Sq1Processor*> (&p)) return { (std::uint32_t) d->litSteps() };
    if (auto* d = dynamic_cast<omega::oxione::OxiOneProcessor*> (&p)) return { d->stepsInAll() };
    if (auto* d = dynamic_cast<omega::sq64::Sq64Processor*> (&p)) return { d->stepsInAll() };
    if (auto* d = dynamic_cast<omega::mc202::Mc202Processor*> (&p)) return { (std::uint32_t) d->playingNote() };
    if (auto* d = dynamic_cast<omega::drumtraks::DrumtraksProcessor*> (&p)) return { (std::uint32_t) d->playingTick() };
    if (auto* d = dynamic_cast<omega::sp12::Sp12Processor*> (&p)) return { (std::uint32_t) d->playingTick() / 24u }; // sixteenths: its ticks are 2.6 ms, and two that are a sample apart can be in different ones at a block's end
    if (auto* d = dynamic_cast<omega::grind::GrindProcessor*> (&p)) return { (std::uint32_t) d->view().playStep };
    if (auto* d = dynamic_cast<omega::boomchick::BoomChickProcessor*> (&p)) return { (std::uint32_t) d->playingStep (omega::boomchick::kickTrack), (std::uint32_t) d->playingStep (omega::boomchick::closedTrack) };
    if (auto* d = dynamic_cast<omega::volcasample::VolcaSampleProcessor*> (&p)) return { (std::uint32_t) d->playingStep(), (std::uint32_t) d->shownSequence() };
    if (auto* d = dynamic_cast<omega::volcabeats::VolcaBeatsProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::volcabass::VolcaBassProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::volcanubass::VolcaNubassProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::volcakeys::VolcaKeysProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::volcafm::VolcaFmProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::volcakick::VolcaKickProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::volcadrum::VolcaDrumProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    if (auto* d = dynamic_cast<omega::volcamodular::VolcaModularProcessor*> (&p)) return { (std::uint32_t) d->playingStep() };
    CHECK (false); // a new sequenced instrument belongs in this list
    return {};
}

// The play state is the DAW's (docs/design-plugin-family.md, "Playing"): a plugin plays while the DAW plays, and one put into
// a song already playing joins in on the song's step. With no DAW nothing plays until RUN is pressed.
// Every fourth instrument from the given one, so that four of these run side by side.
template <int quarter>
void checkPlayStateIsTheDaws()
{
    struct Host : juce::AudioPlayHead
    {
        bool playing = false;
        double ppq = 0.0;
        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo p;
            p.setPpqPosition (ppq);
            p.setBpm (120.0);
            p.setIsPlaying (playing);
            return p;
        }
    };

    int index = 0;
    for (const auto& type : omega::rack::instrumentTypes())
    {
        if (index++ % 4 != quarter)
            continue;
        const juce::String id (type.info->typeId);
        if (id == "sds3" || id == "sy1" || id == "pro1" || id == "monopoly")
            continue; // no sequencer, or one that waits to be switched on (the Pro-1's own tests have it)
        std::printf ("  %s\n", id.toRawUTF8());
        Host host;
        const auto make = [&] (bool inDaw)
        {
            auto p = type.create();
            p->setCanSyncToHost (inDaw);
            p->setPlayHead (&host);
            prepare (*p, defaultRate, defaultBlock);
            return p;
        };
        // All of them for a while, in step with the host; the peak of the first.
        const auto listen = [&] (std::initializer_list<omega::SynthProcessor*> all, int blocks = 94)
        {
            Channels out, others;
            for (int b = 0; b < blocks; ++b)
            {
                for (auto* p : all)
                    process (*p, defaultBlock, 1, p == *all.begin() ? out : others);
                if (host.playing)
                    host.ppq += defaultBlock / defaultRate * 2.0;
            }
            return peak (out[0]);
        };
        // Whether the first of them is heard, or if it only sends notes, steps.
        const auto plays = [&] (std::initializer_list<omega::SynthProcessor*> all, int blocks = 94)
        {
            omega::SynthProcessor& p = **all.begin();
            if (! p.getProductInfo().producesMidi || dynamic_cast<omega::boomchick::BoomChickProcessor*> (&p) != nullptr)
                return listen (all, blocks) > silenceThreshold;
            int steps = 0;
            for (int b = 0; b < blocks; ++b)
            {
                const auto before = placeOf (p);
                listen (all, 1);
                steps += placeOf (p) != before;
            }
            return steps > 2; // stopping may take it back to the start
        };
        const auto stopHost = [&] { host.playing = false; host.ppq = 0.0; };
        const auto together = [&] (omega::SynthProcessor& a, omega::SynthProcessor& b)
        {
            bool same = true;
            for (int i = 0; i < 94; ++i)
            {
                listen ({ &a, &b }, 1);
                same = same && placeOf (a) == placeOf (b);
            }
            return same;
        };

        // ---- In a DAW
        {
            auto first = make (true);
            CHECK (! plays ({ first.get() }));
            first->startSequencer(); // pressed while the DAW is stopped: it goes on waiting
            CHECK (! plays ({ first.get() }));
            host.playing = true;
            CHECK (plays ({ first.get() }, 150));
            const auto from = placeOf (*first);
            bool moved = false;
            for (int b = 0; b < 40; ++b)
            {
                listen ({ first.get() }, 1);
                moved = moved || placeOf (*first) != from;
            }
            CHECK (moved); // or the next checks compare nothing

            auto late = make (true); // put into the running song
            CHECK (together (*late, *first));
            CHECK (plays ({ late.get(), first.get() }));

            juce::MemoryBlock project;
            first->getStateInformation (project);
            auto loaded = make (true);
            loaded->setStateInformation (project.getData(), (int) project.getSize());
            CHECK (together (*loaded, *first));

            // RUN off for a while and on again: back in place.
            if (loaded->getState().getParameter ("run") != nullptr)
            {
                loaded->toggleRun();
                listen ({ loaded.get(), first.get() }, 30);
                CHECK (! loaded->runIsOn());
                loaded->toggleRun();
                CHECK (together (*loaded, *first));
            }

            // A preset is on the song's step too, from the step after, whatever was playing before it. It does not stop
            // it, nor does a new sample rate; the DAW does.
            first->getPresets().loadFactory (0);
            for (const int later : { 37, 61, 88 })
            {
                loaded->getPresets().loadInit();
                listen ({ loaded.get(), first.get() }, later);
                loaded->getPresets().loadFactory (0);
                listen ({ loaded.get(), first.get() }, 40);
                CHECK (together (*loaded, *first));
            }
            CHECK (plays ({ loaded.get() }));
            loaded->getPresets().loadInit();
            prepare (*loaded, 44100.0, defaultBlock);
            CHECK (plays ({ loaded.get() }));
            stopHost();
            listen ({ loaded.get() }, 300); // what sounded dies away
            CHECK (! plays ({ loaded.get() }));

            // At its own tempo it still starts and stops with the DAW.
            auto free = make (true);
            setParameter (*free, id == "minipops7" ? "sync" : dynamic_cast<omega::SequencerProcessor*> (free.get()) != nullptr ? "syncSource" : "hostSync", 0.0f);
            CHECK (! plays ({ free.get() }));
            host.playing = true;
            CHECK (plays ({ free.get() }));
            stopHost();
        }

        // ---- The standalone app
        {
            auto p = make (false);
            CHECK (! plays ({ p.get() }));
            p->getPresets().loadFactory (0);
            CHECK (! plays ({ p.get() }));
            p->startSequencer();
            CHECK (plays ({ p.get() }));
            p->getPresets().loadInit();
            CHECK (plays ({ p.get() }));

            juce::MemoryBlock project;
            p->getStateInformation (project);
            p->setStateInformation (project.getData(), (int) project.getSize()); // loaded while it plays
            CHECK (plays ({ p.get() }));
            auto next = type.create(); // the app opened again: loaded before the sound runs
            next->setCanSyncToHost (false);
            next->setStateInformation (project.getData(), (int) project.getSize());
            prepare (*next, defaultRate, defaultBlock);
            CHECK (! plays ({ next.get() }));
            next->startSequencer();
            CHECK (plays ({ next.get() }));
        }
    }
}

// PLAY, STOP and the tempo on the rack bar: they lead every device where there is no DAW, and follow the DAW's where there is.
void checkRackLeadsItsDevices()
{
    using omega::rack::RackTransport;
    const auto fresh = [] (bool inDaw)
    {
        auto rack = std::make_unique<RackProcessor>();
        rack->setCanSyncToHost (inDaw);
        rack->setInstrument (0, "td3");
        rack->setInstrument (1, "td3");
        rack->setInstrument (2, "rd9");
        prepare (*rack, defaultRate, defaultBlock);
        return rack;
    };
    const auto places = [] (RackProcessor& rack)
    {
        std::vector<std::uint32_t> all;
        for (int s = 0; s < 3; ++s)
            all.push_back (placeOf (*rack.instrument (s))[0]);
        return all;
    };
    // How often the first and the third device step in so many blocks.
    const auto steps = [&] (RackProcessor& rack, int blocks, const MidiSource& midi = {})
    {
        std::array<int, 2> count {};
        Channels out;
        for (int b = 0; b < blocks; ++b)
        {
            const auto before = places (rack);
            process (rack, defaultBlock, 1, out, [&] (int, juce::MidiBuffer& m) { if (midi) midi (b, m); });
            const auto after = places (rack);
            count[0] += before[0] != after[0];
            count[1] += before[2] != after[2];
        }
        return count;
    };
    const auto near = [] (int a, int b) { return std::abs (a - b) <= 1; };
    constexpr int twoSeconds = 188;

    { // ---- No DAW
        auto rack = fresh (false);
        CHECK (steps (*rack, twoSeconds) == (std::array<int, 2> {}));
        CHECK (! rack->transport().isRunning());

        rack->transport().setSwitchedOn (true);
        auto count = steps (*rack, twoSeconds);
        CHECK (near (count[0], 16) && near (count[1], 16)); // sixteenths at 120
        CHECK (places (*rack)[0] == places (*rack)[1]);
        CHECK (places (*rack)[0] == places (*rack)[2]);

        auto* tempo = rack->getState().getParameter (RackProcessor::tempoId);
        tempo->setValueNotifyingHost (tempo->convertTo0to1 (180.0f));
        count = steps (*rack, twoSeconds);
        CHECK (near (count[0], 24) && near (count[1], 24));
        CHECK (places (*rack)[0] == places (*rack)[2]);
        CHECK (std::abs (rack->transport().tempoShown() - 180.0) < 1.0e-3);

        rack->transport().setSwitchedOn (false);
        steps (*rack, 4);
        CHECK (steps (*rack, twoSeconds) == (std::array<int, 2> {}));

        // Saved while it plays: the tempo comes back, the playing does not.
        rack->transport().setSwitchedOn (true);
        steps (*rack, 40);
        juce::MemoryBlock saved;
        rack->getStateInformation (saved);
        auto again = fresh (false);
        again->setStateInformation (saved.getData(), (int) saved.getSize());
        steps (*again, 20); // the loaded devices come in
        CHECK (steps (*again, twoSeconds) == (std::array<int, 2> {}));
        CHECK (std::abs (again->transport().tempoShown() - 180.0) < 1.0e-3);
        again->transport().setSwitchedOn (true);
        CHECK (near (steps (*again, twoSeconds)[0], 24));
        CHECK (places (*again)[0] == places (*again)[2]);

        // A MIDI clock at 90, always running, as most gear sends it: STOP keeps it out and PLAY lets it in.
        double due = 0.0;
        const auto clock = [&due] (int, juce::MidiBuffer& m)
        {
            for (; due < defaultBlock; due += defaultRate * 60.0 / 90.0 / 24.0)
                m.addEvent (juce::MidiMessage::midiClock(), (int) due);
            due -= defaultBlock;
        };
        auto slave = fresh (false);
        CHECK (steps (*slave, twoSeconds, clock) == (std::array<int, 2> {}));
        slave->transport().setSwitchedOn (true);
        count = steps (*slave, twoSeconds, clock);
        CHECK (near (count[0], 12) && near (count[1], 12));
        slave->transport().setSwitchedOn (false);
        steps (*slave, 4, clock);
        CHECK (steps (*slave, twoSeconds, clock) == (std::array<int, 2> {}));
        // The sender's own start and stop work PLAY and STOP.
        const auto withFirst = [&clock] (const juce::MidiMessage& first)
        {
            return [&clock, first] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (first, 0); clock (b, m); };
        };
        count = steps (*slave, twoSeconds, withFirst (juce::MidiMessage::midiStart()));
        CHECK (slave->transport().isSwitchedOn());
        CHECK (near (count[0], 12) && near (count[1], 12));
        CHECK (places (*slave)[0] == places (*slave)[2]);
        steps (*slave, 4, withFirst (juce::MidiMessage::midiStop()));
        CHECK (! slave->transport().isSwitchedOn());
        CHECK (steps (*slave, twoSeconds, clock) == (std::array<int, 2> {}));
        // A start with no pulses after it: the rack's own clock.
        auto alone = fresh (false);
        count = steps (*alone, twoSeconds, [] (int b, juce::MidiBuffer& m) { if (b == 0) m.addEvent (juce::MidiMessage::midiStart(), 0); });
        CHECK (count[0] >= 14 && count[0] <= 17);
    }

    { // ---- In a DAW
        struct Song : juce::AudioPlayHead
        {
            bool playing = false;
            double ppq = 0.0;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo p;
                p.setPpqPosition (ppq);
                p.setBpm (90.0);
                p.setIsPlaying (playing);
                return p;
            }
        } song;
        auto rack = fresh (true), always = fresh (true);
        for (auto* r : { rack.get(), always.get() })
            r->setPlayHead (&song);
        // Both at once, in step with the song: how often the first one's first device steps.
        const auto run = [&] (int blocks)
        {
            int count = 0;
            for (int b = 0; b < blocks; ++b)
            {
                count += steps (*rack, 1)[0];
                steps (*always, 1);
                if (song.playing)
                    song.ppq += defaultBlock / defaultRate * 1.5;
            }
            return count;
        };
        CHECK (run (twoSeconds) == 0);
        CHECK (rack->transport().isLedByDaw() && rack->transport().isSwitchedOn() && ! rack->transport().isRunning());
        song.playing = true;
        CHECK (near (run (twoSeconds), 12));
        CHECK (std::abs (rack->transport().tempoShown() - 90.0) < 1.0e-6); // whatever its own TEMPO says
        rack->transport().setSwitchedOn (false);
        run (4);
        CHECK (run (100) == 0);
        rack->transport().setSwitchedOn (true);
        run (30); // back where the song is
        CHECK (places (*rack) == places (*always));
        CHECK (near (run (twoSeconds), 12));
        song.playing = false;
        run (4);
        CHECK (run (100) == 0);
    }
}

void checkInstrumentStateRoundTrip()
{
    // Each instrument's whole state (every parameter, and what it keeps beside them, such as patterns)
    // survives a rack save and load, held in the rack rather than by a host. All four instruments,
    // and the same one twice with different settings.
    auto rack = makeRack ({ "dfam", "mother32", "subharmonicon", "labyrinth", "mother32" });
    for (int s = 0; s < 5; ++s)
    {
        // A different value for every parameter in every slot, away from the defaults, snapped to one
        // the parameter can hold (a switch is on or off, a choice is one of its entries), as a host
        // or the panel would set it.
        auto& params = rack->instrument (s)->getParameters();
        for (int i = 0; i < params.size(); ++i)
        {
            const float x = (float) ((i * 7 + s * 13) % 17 + 1) / 19.0f;
            auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (params[i]);
            params[i]->setValueNotifyingHost (ranged != nullptr ? ranged->convertTo0to1 (ranged->convertFrom0to1 (x)) : x);
        }
    }
    render (*rack, 0.5); // the audio thread hands each instrument's extra state over

    juce::MemoryBlock saved;
    rack->getStateInformation (saved);
    auto loaded = makeRack();
    loaded->setStateInformation (saved.getData(), (int) saved.getSize());

    for (int s = 0; s < 5; ++s)
    {
        auto* from = rack->instrument (s);
        auto* to = loaded->instrument (s);
        CHECK (to != nullptr);
        if (to == nullptr)
            continue;
        CHECK (juce::String (to->getProductInfo().typeId) == juce::String (from->getProductInfo().typeId));
        const auto& a = from->getParameters();
        const auto& b = to->getParameters();
        CHECK (a.size() == b.size());
        int differing = 0;
        for (int i = 0; i < std::min (a.size(), b.size()); ++i)
            if (std::abs (a[i]->getValue() - b[i]->getValue()) > 1.0e-6f)
            {
                ++differing;
                std::printf ("  slot %d: %s was %.4f, loaded %.4f\n", s + 1, a[i]->getName (40).toRawUTF8(),
                             (double) a[i]->getValue(), (double) b[i]->getValue());
            }
        CHECK (differing == 0);

        // The whole saved state, parameters and extras, reads back the same.
        const auto xa = from->stateAsXml(), xb = to->stateAsXml();
        CHECK (xa != nullptr && xb != nullptr && xa->isEquivalentTo (xb.get(), false));
        if (differing != 0 || (xa != nullptr && xb != nullptr && ! xa->isEquivalentTo (xb.get(), false)))
            std::printf ("  slot %d (%s): %d parameter(s) differ after load\n", s + 1, from->getProductInfo().typeId, differing);
    }

    // The two Mother-32s kept their own settings.
    const auto x1 = loaded->instrument (1)->stateAsXml(), x4 = loaded->instrument (4)->stateAsXml();
    CHECK (! x1->isEquivalentTo (x4.get(), false));
}

// The rack frees what the audio thread has left from a 4 Hz timer. With no message loop running
// here, call due timers by hand until only `held` is left (twenty seconds at most, for a busy PC).
void waitForRackTimer (const juce::ValueTree& held)
{
    for (int wait = 0; wait < 400 && held.getReferenceCount() > 1; ++wait)
    {
        juce::Thread::sleep (50);
        juce::Timer::callPendingTimersSynchronously();
    }
}

// ---------------------------------------------------------------- Changes while playing

void checkSlotChangesWhilePlaying()
{
    // Change slots between blocks, as the message thread does while the host plays: no crash, every
    // block finite, the new instrument plays straight away.
    auto rack = makeRack ({ "dfam", "mother32" });
    rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", {} });
    prepare (*rack, defaultRate, defaultBlock);
    Channels out;
    process (*rack, defaultBlock, 10, out);
    const char* const types[] = { "mother32", "subharmonicon", "labyrinth", "", "dfam", "mother32" };
    for (int round = 0; round < 12; ++round)
    {
        putPlaying (*rack, round % 2, types[round % 6]);
        rack->addCable ({ 0, "vca", 1, "extAudio", {} }); // may be refused: depends on what is in the slots
        process (*rack, defaultBlock, 3, out);
    }
    for (const auto& ch : out)
        CHECK (allFinite (ch));

    Channels after;
    putPlaying (*rack, 0, "dfam");
    ownOutputs (*rack);
    process (*rack, defaultBlock, 100, after);
    CHECK (peak (after[auxChannel (1)]) > silenceThreshold);

    // The instrument taken out is freed once the audio thread has moved past it. Seen from outside
    // through its parameter tree: this test holds one reference; while the instrument lives it holds
    // another.
    juce::ValueTree held = rack->instrument (0)->getState().state;
    CHECK (held.getReferenceCount() > 1);
    putPlaying (*rack, 0, "mother32");
    process (*rack, defaultBlock, 2, after); // one block fades the old one out, the next takes the new contents
    // Freed by the rack's own timer, within a second, with nothing else happening.
    waitForRackTimer (held);
    std::printf ("  taken-out instrument: %d reference(s) left after playing on\n", held.getReferenceCount());
    CHECK (held.getReferenceCount() == 1);

    // With playback stopped, the instrument taken out goes at once.
    rack->releaseResources();
    juce::ValueTree heldStopped = rack->instrument (0)->getState().state;
    putPlaying (*rack, 0, "dfam");
    CHECK (heldStopped.getReferenceCount() == 1);

    // Loading a state while playing swaps every slot the same way.
    juce::MemoryBlock saved;
    makeRack ({ "subharmonicon", "labyrinth" })->getStateInformation (saved);
    prepare (*rack, defaultRate, defaultBlock);
    juce::ValueTree heldLoad = rack->instrument (0)->getState().state;
    process (*rack, defaultBlock, 2, after);
    rack->setStateInformation (saved.getData(), (int) saved.getSize());
    Channels loadedOut;
    process (*rack, defaultBlock, 100, loadedOut);
    waitForRackTimer (heldLoad);
    CHECK (rack->instrumentType (0) == "subharmonicon" && rack->instrumentType (1) == "labyrinth");
    CHECK (allFinite (loadedOut[mainLeft]) && peak (loadedOut[mainLeft]) > silenceThreshold);
    CHECK (heldLoad.getReferenceCount() == 1);
    rack->releaseResources();
}

// The biggest sample-to-sample change in one channel, from `start` on.
float largestStep (const std::vector<float>& channel, size_t start)
{
    float largest = 0.0f;
    for (size_t i = std::max<size_t> (start, 1); i < channel.size(); ++i)
        largest = std::max (largest, std::abs (channel[i] - channel[i - 1]));
    return largest;
}

// A Mother-32 droning a low, dark note with its amplifier always open: any sudden change shows as a step.
void setUpDrone (omega::SynthProcessor& p)
{
    const auto set = [&p] (const char* id, float value)
    {
        auto* parameter = p.getState().getParameter (id);
        CHECK (parameter != nullptr);
        if (parameter != nullptr)
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    };
    set ("vcaMode", 1.0f);
    set ("cutoff", 150.0f);
    set ("vcfModAmount", 0.0f);
}

void checkSwapsAndLoadsWhilePlayingDoNotClick()
{
    // Taking a sounding instrument out fades it; block sizes shorter and longer than the fade.
    for (const int block : { 64, 512, 2048 })
    {
        auto rack = makeRack ({ "mother32" });
        setUpDrone (*rack->instrument (0));
        prepare (*rack, defaultRate, block);
        Channels out;
        process (*rack, block, 24000 / block, out);
        const auto before = out[mainLeft].size();
        const float steady = largestStep (out[mainLeft], before / 2);
        CHECK (peak (out[mainLeft]) > 0.05f);
        rack->setInstrument (0, {});
        process (*rack, block, 4096 / block + 2, out);
        CHECK (largestStep (out[mainLeft], before / 2) < steady + 0.01f);
        CHECK (std::abs (out[mainLeft].back()) < silenceThreshold);
        rack->releaseResources();
    }

    // Loading a preset over a sounding one: the old sound fades first, then the whole preset lands.
    omega::mother32::Mother32Processor synth;
    synth.setCanSyncToHost (false);
    setUpDrone (synth);
    prepare (synth, defaultRate, defaultBlock);
    Channels out;
    process (synth, defaultBlock, 50, out);
    const auto before = out[0].size();
    const float steady = largestStep (out[0], before / 2);
    synth.getPresets().loadInit(); // amplifier back on its envelope
    CHECK (synth.getState().getRawParameterValue ("vcaMode")->load() < 0.5f);
    process (synth, defaultBlock, 1, out);
    CHECK (largestStep (out[0], before / 2) < steady + 0.01f);
    CHECK (std::abs (out[0].back()) < silenceThreshold);
    Channels after;
    process (synth, defaultBlock, 100, after);
    CHECK (peak (after[0]) > silenceThreshold); // and the new sound does come in
}

void checkBypassFadesAndLetsGo()
{
    // The host's bypass: no jump on the way in or out, silence between, and a key let go while bypassed
    // is not still held afterwards. An instrument on its own, and the rack.
    for (const bool inRack : { false, true })
    {
        auto rack = makeRack ({ "mother32" });
        omega::mother32::Mother32Processor alone;
        alone.setCanSyncToHost (false);
        auto& synth = inRack ? *rack->instrument (0) : alone;
        juce::AudioProcessor& p = inRack ? static_cast<juce::AudioProcessor&> (*rack) : alone;
        setUpDrone (synth);
        prepare (p, defaultRate, defaultBlock);
        Channels out;
        process (p, defaultBlock, 50, out, [] (int b, juce::MidiBuffer& m)
        {
            if (b == 0)
                m.addEvent (juce::MidiMessage::midiStop(), 0); // the key plays, not the sequencer
            if (b == 1)
                m.addEvent (juce::MidiMessage::noteOn (1, 40, 0.8f), 0);
        });
        const int gate = synth.patchBay().findOutput ("gate");
        CHECK (synth.patchBay().readOutput (gate) > 2.5f);
        const auto before = out[0].size();
        const float steady = largestStep (out[0], before / 2);
        juce::AudioBuffer<float> buffer (p.getTotalNumOutputChannels(), defaultBlock);
        for (int b = 0; b < 6; ++b)
        {
            juce::MidiBuffer none;
            p.processBlockBypassed (buffer, none);
            out[0].insert (out[0].end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + defaultBlock);
        }
        CHECK (out[0].back() == 0.0f);
        CHECK (peak (out[0]) > 0.05f);
        process (p, defaultBlock, 4, out);
        CHECK (largestStep (out[0], before / 2) < steady + 0.01f);
        CHECK (synth.patchBay().readOutput (gate) < 0.1f);
        CHECK (std::abs (out[0].back()) > 0.0f);
        p.releaseResources();
    }
}

void checkSavingTwiceIsIdentical()
{
    // Save, load, save again: byte for byte the same, whatever values a host gave the parameters.
    juce::Random random (3);
    int drifting = 0; // over all the instruments: one with few knobs may have none
    for (const auto& type : omega::rack::instrumentTypes())
    {
        auto rack = makeRack ({ type.info->typeId });
        auto& p = *rack->instrument (firstSlotFor (type.info->typeId));
        juce::MemoryBlock untouched, first, second, third;
        p.getStateInformation (untouched);
        for (int round = 0; round < 3; ++round)
        {
            for (auto* parameter : p.getParameters())
                if (auto* knob = dynamic_cast<juce::RangedAudioParameter*> (parameter); knob != nullptr && ! knob->isDiscrete())
                {
                    // A setting whose value comes back changed from its 0 to 1 range, if one turns up: JUCE itself
                    // hides a change of a single last digit, so few do.
                    float setting = random.nextFloat();
                    for (int tries = 0; tries < 2000; ++tries, setting = random.nextFloat())
                    {
                        const float value = knob->convertFrom0to1 (setting);
                        if (! juce::approximatelyEqual (value, knob->convertFrom0to1 (knob->convertTo0to1 (value))))
                        {
                            ++drifting;
                            break;
                        }
                    }
                    knob->setValueNotifyingHost (setting);
                }
            p.getStateInformation (first);
            // Loaded over other values, as into a new plugin: a parameter already at the saved value is not set again.
            p.setStateInformation (untouched.getData(), (int) untouched.getSize());
            p.setStateInformation (first.getData(), (int) first.getSize());
            p.getStateInformation (second);
            CHECK (first == second);
        }
        // A knob moved since the load is saved where it is now.
        auto* moved = p.getParameters()[0];
        moved->setValueNotifyingHost (moved->getValue() > 0.5f ? 0.2f : 0.8f);
        p.getStateInformation (third);
        CHECK (! (first == third));
    }
    CHECK (drifting > 0);
}

void checkFewerChannelsThanOutputs()
{
    // A host that leaves the aux outputs on but hands over only the main pair: they are skipped.
    auto rack = makeRack ({ "dfam" });
    ownOutputs (*rack, false);
    prepare (*rack, defaultRate, defaultBlock);
    float loudest = 0.0f;
    for (int b = 0; b < 100; ++b)
    {
        juce::AudioBuffer<float> buffer (2, defaultBlock);
        juce::MidiBuffer none;
        rack->processBlock (buffer, none);
        loudest = std::max (loudest, buffer.getMagnitude (0, defaultBlock));
    }
    CHECK (loudest > silenceThreshold);
}

void checkAllNotesOffReachesTheInstruments()
{
    for (const int controller : { 120, 123 }) // all sound off, all notes off
        for (const auto* type : { "mother32", "subharmonicon" })
        {
            auto rack = makeRack ({ type });
            auto& p = *rack->instrument (0);
            const auto set = [&p] (const char* id, float value)
            {
                if (auto* parameter = p.getState().getParameter (id))
                    parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
            };
            set ("sustain", 1.0f);  // Mother-32: a held key holds the envelope
            set ("runStop", 0.0f);
            set ("egMode", 0.0f);   // Subharmonicon: only the key opens the envelopes
            prepare (*rack, defaultRate, defaultBlock);
            const int gate = p.patchBay().findOutput (std::string (type) == "mother32" ? "gate" : "trigger");
            Channels out;
            process (*rack, defaultBlock, 4, out, [&] (int b, juce::MidiBuffer& m)
            {
                if (b == 0 && std::string (type) == "mother32")
                    m.addEvent (juce::MidiMessage::midiStop(), 0); // stop its sequencer, so the key plays
                if (b == 1)
                    m.addEvent (juce::MidiMessage::noteOn (1, 48, 0.8f), 0);
            });
            CHECK (p.patchBay().readOutput (gate) > 2.5f);
            process (*rack, defaultBlock, 2, out, [&] (int b, juce::MidiBuffer& m)
            {
                if (b == 0)
                    m.addEvent (juce::MidiMessage::controllerEvent (1, controller, 0), 0);
            });
            CHECK (p.patchBay().readOutput (gate) < 0.1f);
            rack->releaseResources();
        }
}

// ---------------------------------------------------------------- Sample rates

void checkSecondSampleRate()
{
    // The rack prepares every slot at the host's rate. A Mother-32 with its sequencer stopped (MIDI
    // Stop) playing middle C gives a steady pitch while the note sounds (at default knobs it decays
    // within a second, so only its first 0.35 s is measured). Its zero crossings per second are the
    // same at any host rate if the engine was prepared at that rate (if it kept 48 kHz settings at
    // 96 kHz it would sound an octave higher). Each render lets go of the key in its first block and
    // plays it in the second, so a rack prepared again plays the note afresh (an off and an on at the
    // same sample is no new gate to the Mother-32).
    const auto holdNote = [] (int block, juce::MidiBuffer& m)
    {
        if (block == 0)
        {
            m.addEvent (juce::MidiMessage::midiStop(), 0);
            m.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
        }
        else if (block == 1)
            m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
    };
    const auto pitch = [] (const Channels& out, double rate)
    {
        const auto& s = out[auxChannel (1)];
        // From 0.05 s (past the first block, before the note) to 0.4 s.
        const auto from = std::min (s.size(), (size_t) (0.05 * rate)), to = std::min (s.size(), (size_t) (0.4 * rate));
        const std::vector<float> start (s.begin() + (long) from, s.begin() + (long) to);
        return crossingsPerSecond (start, rate);
    };

    auto at48 = makeRack ({ "mother32" });
    ownOutputs (*at48);
    const double reference = pitch (render (*at48, 3.0, holdNote, 48000.0, 512), 48000.0);

    // The same rack prepared again at 96 kHz and 44.1 kHz, with another block size.
    const double at96 = pitch (render (*at48, 3.0, holdNote, 96000.0, 480), 96000.0);
    const double at44 = pitch (render (*at48, 3.0, holdNote, 44100.0, 300), 44100.0);

    // An instrument put in while the rack is already prepared at 96 kHz.
    auto late = makeRack();
    ownOutputs (*late);
    prepare (*late, 96000.0, 480);
    putPlaying (*late, 0, "mother32");
    Channels lateOut;
    process (*late, 480, 600, lateOut, holdNote);
    late->releaseResources();
    const double lateAt96 = pitch (lateOut, 96000.0);

    std::printf ("  crossings per second: 48 kHz %.1f, 96 kHz %.1f, 44.1 kHz %.1f, added at 96 kHz %.1f\n", reference, at96,
                 at44, lateAt96);
    CHECK (std::abs (reference / 261.6 - 1.0) < 0.03); // middle C, give or take the default tuning
    for (const double other : { at96, at44, lateAt96 })
        CHECK (std::abs (other / reference - 1.0) < 0.01); // a semitone is 6 %
}
// ---------------------------------------------------------------- The rack window's cable layer

// A rack whose window is a bare editor that never listens to the rack. It stands for a window that
// has not caught up with a change yet: an instrument taken out stays alive until the test says the
// window has caught up, so a RackCableModel built on the rack never holds a freed instrument.
class RackWithBareWindow : public RackProcessor
{
public:
    juce::AudioProcessorEditor* createEditor() override { return new BareWindow (*this); }

private:
    struct BareWindow : juce::AudioProcessorEditor
    {
        explicit BareWindow (juce::AudioProcessor& p) : juce::AudioProcessorEditor (p) {}
        void paint (juce::Graphics&) override {}
    };
};

// A rack, its (bare) window open, and the cable layer's model, torn down model first.
struct ModelRack
{
    explicit ModelRack (std::initializer_list<const char*> types = {})
    {
        rack->setCanSyncToHost (false);
        int slot = 0;
        for (const auto* type : types)
            putPlaying (*rack, slot++, type);
        window.reset (rack->createEditorAndMakeActive());
        model = std::make_unique<RackCableModel> (*rack);
    }

    // Closed as a host closes a plugin window: the processor is told before the editor goes.
    ~ModelRack()
    {
        model.reset();
        rack->editorBeingDeleted (window.get());
        window.reset();
    }

    // What the rack's window does after RackProcessor::contentsChanged.
    void caughtUp()
    {
        model->refresh();
        rack->windowCaughtUp();
    }

    const omega::PatchBay& bay (int slot) const
    {
        return slot == rackJacks ? rack->rackJackLayout() : rack->instrument (slot)->patchBay();
    }

    // A jack's flat number in the model from its slot and id (-1 if not there).
    int input (int slot, const char* id) const { return model->flatInput (slot, bay (slot).findInput (id)); }
    int output (int slot, const char* id) const { return model->flatOutput (slot, bay (slot).findOutput (id)); }
    // A choice that plugs in a slot's output, in the model's encoding.
    int from (int slot, const char* id) const { return CableModel::firstOutput + output (slot, id); }

    std::unique_ptr<RackWithBareWindow> rack = std::make_unique<RackWithBareWindow>();
    std::unique_ptr<juce::AudioProcessorEditor> window;
    std::unique_ptr<RackCableModel> model;
};

// An instrument's own cable parameter in its own units (0 normalled, 1 and 2 the rails, 3 + output).
int cableParameter (omega::SynthProcessor& p, const juce::String& inputId)
{
    auto* param = p.getState().getParameter ("cable." + inputId);
    return param != nullptr ? (int) std::lround (param->convertFrom0to1 (param->getValue())) : -1;
}

// An instrument's own source number for one of its outputs, as its cable parameter holds it.
int ownSource (omega::SynthProcessor& p, const char* outputId)
{
    return CableModel::firstOutput + p.patchBay().findOutput (outputId);
}

juce::var stateProperty (omega::SynthProcessor& p, const juce::String& name)
{
    return p.getState().state.getProperty (name);
}

// The instrument's state never names a jack outside itself: every stack link it keeps is one of its
// own inputs.
bool linksStayInside (omega::SynthProcessor& p)
{
    const auto& tree = p.getState().state;
    for (int k = 0; k < tree.getNumProperties(); ++k)
    {
        const auto name = tree.getPropertyName (k).toString();
        if (name.startsWith ("cableFrom.") && p.patchBay().findLead (tree.getProperty (name).toString().toStdString()) < 0)
            return false;
    }
    return true;
}

void checkCableModelNumbering()
{
    ModelRack r ({ "dfam", "mother32" });
    auto& m = *r.model;
    const int dfamIn = r.bay (0).numInputs(), dfamOut = r.bay (0).numOutputs();
    const int m32In = r.bay (1).numInputs(), m32Out = r.bay (1).numOutputs();
    CHECK (r.bay (rackJacks).numInputs() == 8);
    CHECK (m.numInputs() == dfamIn + m32In + 8);
    CHECK (m.numOutputs() == dfamOut + m32Out); // hidden outputs included; the rack's jacks have no outputs

    // Slot order, every jack of each, then OUT 1 to 8: each flat number maps back to its slot and jack.
    int nextInput = 0, nextOutput = 0, hiddenSeen = 0;
    for (const int slot : { 0, 1, rackJacks })
    {
        const auto& bay = r.bay (slot);
        for (int i = 0; i < bay.numInputs(); ++i)
        {
            const int flat = m.flatInput (slot, i);
            CHECK (flat == nextInput++);
            if (flat < 0)
                continue;
            CHECK (m.bayOfInput (flat) == slot);
            CHECK (m.input (flat).id == bay.input (i).id);
        }
        // The rack's own outputs (each slot's main output, hidden) have no jack and are not numbered.
        for (int o = 0; o < (slot == rackJacks ? 0 : bay.numOutputs()); ++o)
        {
            const int flat = m.flatOutput (slot, o);
            CHECK (flat == nextOutput++);
            if (flat < 0)
                continue;
            CHECK (m.bayOfOutput (flat) == slot);
            CHECK (m.output (flat).id == bay.output (o).id);
            CHECK (m.output (flat).hidden == bay.output (o).hidden); // listed, and marked hidden
            hiddenSeen += m.output (flat).hidden ? 1 : 0;
        }
    }
    CHECK (nextInput == m.numInputs() && nextOutput == m.numOutputs());
    CHECK (hiddenSeen == 3); // DFAM's CLOCK, NOISE and SEQ VELOCITY
    for (int k = 0; k < 8; ++k)
        CHECK (m.input (m.flatInput (rackJacks, k)).id == "out" + std::to_string (k + 1));

    // Nothing for an empty slot, a jack past the end, or a slot out of range.
    CHECK (m.flatInput (2, 0) == -1 && m.flatOutput (2, 0) == -1);
    CHECK (m.flatOutput (rackJacks, 0) == -1);
    CHECK (m.flatInput (0, dfamIn) == -1 && m.flatOutput (1, m32Out) == -1 && m.flatInput (rackJacks, 8) == -1);
    CHECK (m.flatInput (-1, 0) == -1 && m.flatInput (rackJacks + 1, 0) == -1 && m.flatInput (0, -1) == -1);
    CHECK (m.bayName (rackJacks) == "RACK" && m.bayName (1) == "2 " + juce::String (omega::shortName (omega::products::mother32)).toUpperCase() && m.bayName (2) == "3 SLOT");

    // An empty slot between two loaded ones contributes nothing.
    ModelRack gap ({ "dfam", "", "mother32" });
    CHECK (gap.model->flatInput (1, 0) == -1);
    CHECK (gap.model->flatInput (2, 0) == dfamIn && gap.model->flatOutput (2, 0) == dfamOut);
    CHECK (gap.model->flatInput (rackJacks, 0) == dfamIn + m32In);

    // Renumbered on refresh once a slot empties: the Mother-32 now starts at 0.
    r.rack->setInstrument (0, {});
    r.caughtUp();
    CHECK (m.numInputs() == m32In + 8 && m.numOutputs() == m32Out);
    CHECK (m.flatInput (0, 0) == -1 && m.flatInput (1, 0) == 0 && m.flatOutput (1, 0) == 0);
    CHECK (m.flatInput (rackJacks, 0) == m32In);
}

void checkCableModelChoiceEncoding()
{
    using CM = CableModel;
    ModelRack r ({ "dfam", "mother32" });
    auto& m = *r.model;
    auto& m32 = *r.rack->instrument (1);

    // Init: nothing patched anywhere.
    int patched = 0;
    for (int i = 0; i < m.numInputs(); ++i)
        patched += m.choice (i) != CM::normalled ? 1 : 0;
    CHECK (patched == 0);

    // The rails: the same numbers in the model and in the instrument's parameter.
    const int cutoff = r.input (1, "vcfCutoff");
    m.setChoice (cutoff, CM::zeroVolts);
    CHECK (m.choice (cutoff) == CM::zeroVolts && cableParameter (m32, "vcfCutoff") == CM::zeroVolts);
    m.setChoice (cutoff, CM::fiveVolts);
    CHECK (m.choice (cutoff) == CM::fiveVolts && cableParameter (m32, "vcfCutoff") == CM::fiveVolts);

    // A same-slot output: the parameter holds the instrument's own output number, the model the flat
    // one (slot 2's outputs come after DFAM's, so the two differ).
    CHECK (r.from (1, "vcoSaw") != ownSource (m32, "vcoSaw"));
    m.setChoice (cutoff, r.from (1, "vcoSaw"));
    CHECK (m.choice (cutoff) == r.from (1, "vcoSaw"));
    CHECK (cableParameter (m32, "vcfCutoff") == ownSource (m32, "vcoSaw"));

    // Set from outside the model (a host, a preset): read back in the flat encoding.
    setPlainValue (m32, "cable.vcfRes", (float) ownSource (m32, "lfoTri"));
    CHECK (m.choice (r.input (1, "vcfRes")) == r.from (1, "lfoTri"));

    // Another slot's output, and an output into an OUT jack: firstOutput + the flat output.
    m.setChoice (r.input (1, "vco1VOct"), r.from (0, "vcaEg"));
    CHECK (m.choice (r.input (1, "vco1VOct")) == r.from (0, "vcaEg"));
    m.setChoice (r.input (rackJacks, "out3"), r.from (1, "vcoSaw"));
    CHECK (m.choice (r.input (rackJacks, "out3")) == r.from (1, "vcoSaw"));
    CHECK (m.choice (r.input (rackJacks, "out4")) == CM::normalled);

    m.setChoice (cutoff, CM::normalled);
    CHECK (m.choice (cutoff) == CM::normalled && cableParameter (m32, "vcfCutoff") == CM::normalled);
}

void checkCableModelStores()
{
    using CM = CableModel;
    ModelRack r ({ "dfam", "mother32" });
    auto& m = *r.model;
    auto& m32 = *r.rack->instrument (1);
    const int pitch = r.input (1, "vco1VOct");
    const auto red = juce::Colour (0xffe02020), blue = juce::Colour (0xff2040e0);

    // Both ends in one slot: the instrument's own parameter, nothing in the rack's list.
    m.setChoice (pitch, r.from (1, "lfoTri"));
    r.caughtUp();
    CHECK (r.rack->getCables().empty());
    CHECK (cableParameter (m32, "vco1VOct") == ownSource (m32, "lfoTri"));
    m.setColour (pitch, red);
    m.setOrder (pitch, 5);
    CHECK (stateProperty (m32, "cableColour.vco1VOct").toString() == red.toString());

    // Moved to another slot's output: a rack cable, the instrument's own cable there unplugged, the
    // colour (and the stacking order) come along.
    m.setChoice (pitch, r.from (0, "vcaEg"));
    r.caughtUp();
    CHECK (r.rack->getCables().size() == 1);
    auto c = r.rack->findCable (1, "vco1VOct");
    CHECK (c != std::nullopt && c->fromSlot == 0 && c->fromJack == "vcaEg");
    CHECK (c != std::nullopt && c->colour == red && c->order == 5);
    CHECK (cableParameter (m32, "vco1VOct") == CM::normalled);
    CHECK (m.choice (pitch) == r.from (0, "vcaEg") && m.colour (pitch) == red && m.order (pitch) == 5);

    // Recoloured while between slots, then back into its own slot: the new colour follows it home.
    m.setColour (pitch, blue);
    m.setChoice (pitch, r.from (1, "lfoTri"));
    r.caughtUp();
    CHECK (r.rack->getCables().empty());
    CHECK (cableParameter (m32, "vco1VOct") == ownSource (m32, "lfoTri"));
    CHECK (m.colour (pitch) == blue && stateProperty (m32, "cableColour.vco1VOct").toString() == blue.toString());
    CHECK (m.order (pitch) == 5);

    // One rack cable per input: another source replaces it and keeps its colour.
    m.setChoice (pitch, r.from (0, "vcaEg"));
    m.setChoice (pitch, r.from (0, "vcoEg"));
    CHECK (r.rack->getCables().size() == 1);
    c = r.rack->findCable (1, "vco1VOct");
    CHECK (c != std::nullopt && c->fromJack == "vcoEg" && c->colour == blue);

    // Normalled, or a rail, takes the rack cable out; a rail goes in the instrument's parameter.
    m.setChoice (pitch, CM::normalled);
    CHECK (r.rack->getCables().empty() && m.choice (pitch) == CM::normalled && cableParameter (m32, "vco1VOct") == CM::normalled);
    m.setChoice (pitch, r.from (0, "vcaEg"));
    m.setChoice (pitch, CM::fiveVolts);
    CHECK (r.rack->getCables().empty() && m.choice (pitch) == CM::fiveVolts && cableParameter (m32, "vco1VOct") == CM::fiveVolts);

    // Into an OUT jack every cable is the rack's, even from the slot that OUT normally carries.
    const int out2 = r.input (rackJacks, "out2");
    m.setChoice (out2, r.from (1, "vcoSaw"));
    c = r.rack->findCable (rackJacks, "out2");
    CHECK (c != std::nullopt && c->fromSlot == 1 && c->fromJack == "vcoSaw" && r.rack->getCables().size() == 1);
    m.setChoice (out2, CM::normalled);
    CHECK (r.rack->findCable (rackJacks, "out2") == std::nullopt && m.choice (out2) == CM::normalled);

    // The same in the other slot: DFAM into DFAM is DFAM's own.
    m.setChoice (r.input (0, "vcaCv"), r.from (0, "vcfEg"));
    CHECK (r.rack->getCables().empty());
    CHECK (cableParameter (*r.rack->instrument (0), "vcaCv") == ownSource (*r.rack->instrument (0), "vcfEg"));
}

void checkCableModelLinksAndLooks()
{
    ModelRack r ({ "dfam", "mother32" });
    auto& m = *r.model;
    auto& m32 = *r.rack->instrument (1);
    const int pitch = r.input (1, "vco1VOct"), cutoff = r.input (1, "vcfCutoff"), res = r.input (1, "vcfRes");
    const int dfamExt = r.input (0, "extAudio"), out1 = r.input (rackJacks, "out1");
    const auto green = juce::Colour (0xff20c040), red = juce::Colour (0xffe02020);

    // A cable between slots keeps its link in its RackCable, stacked in its own slot or another.
    m.setChoice (pitch, r.from (0, "vcaEg"));
    m.setLink (pitch, cutoff);
    auto c = r.rack->findCable (1, "vco1VOct");
    CHECK (c != std::nullopt && c->stackSlot == 1 && c->stackJack == "vcfCutoff");
    CHECK (m.link (pitch) == cutoff);
    CHECK (r.rack->findStackLink (1, "vco1VOct") == std::nullopt && ! m32.getState().state.hasProperty ("cableFrom.vco1VOct"));
    m.setLink (pitch, dfamExt);
    c = r.rack->findCable (1, "vco1VOct");
    CHECK (c != std::nullopt && c->stackSlot == 0 && c->stackJack == "extAudio" && m.link (pitch) == dfamExt);

    // Its order and colour are in the RackCable too, and setting them keeps the link.
    m.setOrder (pitch, 4);
    m.setColour (pitch, green);
    c = r.rack->findCable (1, "vco1VOct");
    CHECK (c != std::nullopt && c->order == 4 && c->colour == green);
    CHECK (m.order (pitch) == 4 && m.colour (pitch) == green && m.link (pitch) == dfamExt);
    // No colour is stored as transparent and reads back as none.
    m.setColour (pitch, std::nullopt);
    c = r.rack->findCable (1, "vco1VOct");
    CHECK (c != std::nullopt && c->colour.getAlpha() == 0 && ! m.colour (pitch).has_value());
    CHECK (m.link (pitch) == dfamExt && m.order (pitch) == 4);
    m.setLink (pitch, -1);
    c = r.rack->findCable (1, "vco1VOct");
    CHECK (c != std::nullopt && c->stackJack.isEmpty() && c->stackSlot == -1 && m.link (pitch) == -1);

    // The same for a cable into an OUT jack (no instrument store at all).
    m.setChoice (out1, r.from (1, "vca"));
    m.setColour (out1, red);
    m.setLink (out1, r.input (rackJacks, "out2"));
    c = r.rack->findCable (rackJacks, "out1");
    CHECK (c != std::nullopt && c->colour == red && c->stackSlot == rackJacks && c->stackJack == "out2");
    CHECK (m.colour (out1) == red && m.link (out1) == r.input (rackJacks, "out2"));

    // A same-slot cable stacked in its own slot: the instrument's state tree.
    m.setChoice (cutoff, r.from (1, "vcoSaw"));
    m.setLink (cutoff, res);
    CHECK (stateProperty (m32, "cableFrom.vcfCutoff").toString() == "vcfRes");
    CHECK (m.link (cutoff) == res && r.rack->findStackLink (1, "vcfCutoff") == std::nullopt);

    // Stacked on another slot's input, or an OUT jack: the rack's stack links; the instrument names none.
    m.setLink (cutoff, dfamExt);
    auto l = r.rack->findStackLink (1, "vcfCutoff");
    CHECK (l != std::nullopt && l->onSlot == 0 && l->onJack == "extAudio");
    CHECK (! m32.getState().state.hasProperty ("cableFrom.vcfCutoff") && m.link (cutoff) == dfamExt);
    m.setLink (cutoff, out1);
    l = r.rack->findStackLink (1, "vcfCutoff");
    CHECK (l != std::nullopt && l->onSlot == rackJacks && l->onJack == "out1" && m.link (cutoff) == out1);
    CHECK (linksStayInside (m32));
    CHECK (r.rack->findCable (1, "vcfCutoff") == std::nullopt); // still the instrument's cable

    // Back into its own slot: the rack's link goes; then no link at all.
    m.setLink (cutoff, res);
    CHECK (r.rack->findStackLink (1, "vcfCutoff") == std::nullopt);
    CHECK (stateProperty (m32, "cableFrom.vcfCutoff").toString() == "vcfRes" && m.link (cutoff) == res);
    m.setLink (cutoff, -1);
    CHECK (! m32.getState().state.hasProperty ("cableFrom.vcfCutoff") && m.link (cutoff) == -1);

    // A same-slot cable's order and colour are the instrument's state tree.
    m.setOrder (cutoff, 9);
    m.setColour (cutoff, red);
    CHECK ((int) stateProperty (m32, "cableOrder.vcfCutoff") == 9 && m.order (cutoff) == 9);
    CHECK (stateProperty (m32, "cableColour.vcfCutoff").toString() == red.toString() && m.colour (cutoff) == red);
    m.setColour (cutoff, std::nullopt);
    CHECK (! m32.getState().state.hasProperty ("cableColour.vcfCutoff") && ! m.colour (cutoff).has_value());
    CHECK (r.rack->findCable (1, "vcfCutoff") == std::nullopt);
}

// What the cable layer shows for one input.
struct InputLook
{
    int choice, link, order;
    std::optional<juce::Colour> colour;
    bool operator== (const InputLook& o) const { return choice == o.choice && link == o.link && order == o.order && colour == o.colour; }
};

std::vector<InputLook> looks (const RackCableModel& m)
{
    std::vector<InputLook> all;
    for (int i = 0; i < m.numLeads(); ++i)
        all.push_back ({ m.choice (i), m.link (i), m.order (i), m.colour (i) });
    return all;
}

// The inputs whose look differs, printed; 0 if none.
int differingLooks (const std::vector<InputLook>& a, const std::vector<InputLook>& b, const RackCableModel& m)
{
    if (a.size() != b.size())
        return (int) std::max (a.size(), b.size());
    int differing = 0;
    for (size_t i = 0; i < a.size(); ++i)
        if (! (a[i] == b[i]))
        {
            ++differing;
            std::printf ("  lead %d (%s): choice %d/%d link %d/%d order %d/%d colour %s/%s\n", (int) i, m.input (m.inputOf ((int) i)).id.c_str(),
                         a[i].choice, b[i].choice, a[i].link, b[i].link, a[i].order, b[i].order,
                         a[i].colour ? a[i].colour->toString().toRawUTF8() : "none", b[i].colour ? b[i].colour->toString().toRawUTF8() : "none");
        }
    return differing;
}

void checkCableModelSaveRestore()
{
    using CM = CableModel;
    ModelRack r ({ "dfam", "mother32" });
    auto& m = *r.model;
    const int pitch = r.input (1, "vco1VOct"), cutoff = r.input (1, "vcfCutoff"), res = r.input (1, "vcfRes");
    const int dfamExt = r.input (0, "extAudio"), out3 = r.input (rackJacks, "out3");

    // Every kind of cable and look: same-slot with colour, order and a same-slot link; same-slot stacked
    // on another slot (the rack's stack links); cross-slot with colour, order and link; cross-slot with
    // none; into an OUT jack; both rails.
    m.setChoice (cutoff, r.from (1, "vcoSaw"));
    m.setColour (cutoff, juce::Colour (0xffe02020));
    m.setOrder (cutoff, 6);
    m.setLink (cutoff, res);
    m.setChoice (res, r.from (1, "lfoTri"));
    m.setLink (res, dfamExt);
    m.setChoice (pitch, r.from (0, "vcaEg"));
    m.setColour (pitch, juce::Colour (0xff20c040));
    m.setOrder (pitch, 3);
    m.setLink (pitch, cutoff);
    m.setChoice (dfamExt, r.from (1, "vca"));
    m.setChoice (out3, r.from (0, "vco2"));
    m.setColour (out3, juce::Colour (0xff2040e0));
    m.setOrder (out3, 2);
    m.setLink (out3, r.input (rackJacks, "out4"));
    m.setChoice (r.input (1, "mixCv"), CM::zeroVolts);
    m.setChoice (r.input (0, "vcaCv"), CM::fiveVolts);
    m.setChoice (r.input (0, "vco1Cv"), r.from (0, "pitch"));
    m.setColour (r.input (0, "vco1Cv"), juce::Colour (0xffd0d020));
    // Second and fourth cables in an input: the instrument's own, and one from another slot, with its look.
    const int cutoff2 = cutoff + m.numInputs(), cutoff4 = cutoff + 3 * m.numInputs();
    m.setChoice (cutoff2, r.from (1, "lfoSq"));
    m.setColour (cutoff2, juce::Colour (0xff30a0a0));
    m.setChoice (cutoff4, r.from (0, "vcoEg"));
    m.setLink (cutoff4, cutoff2);
    m.setOrder (cutoff4, 9);
    CHECK (m.choice (cutoff2) != CM::normalled && m.choice (cutoff4) == r.from (0, "vcoEg") && m.link (cutoff4) == cutoff2);
    r.caughtUp();
    CHECK (r.rack->getCables().size() == 4 && r.rack->findStackLink (1, "vcfRes") != std::nullopt);
    const auto before = looks (m);

    juce::MemoryBlock saved;
    r.rack->getStateInformation (saved);

    // Into a fresh rack, read by a fresh model.
    ModelRack fresh;
    fresh.rack->setStateInformation (saved.getData(), (int) saved.getSize());
    RackCableModel freshModel (*fresh.rack);
    CHECK (differingLooks (before, looks (freshModel), freshModel) == 0);

    // The model already built on it (for an empty rack), after refresh, as the window has it.
    fresh.caughtUp();
    CHECK (differingLooks (before, looks (*fresh.model), *fresh.model) == 0);

    // A rack holding other instruments, its model refreshed after the load.
    ModelRack other ({ "mother32", "dfam", "labyrinth" });
    other.model->setChoice (other.input (0, "vcfCutoff"), other.from (1, "vca"));
    other.rack->setStateInformation (saved.getData(), (int) saved.getSize());
    other.caughtUp();
    CHECK (differingLooks (before, looks (*other.model), *other.model) == 0);
}

void checkCableModelAnnouncements()
{
    using CM = CableModel;
    ModelRack r ({ "dfam", "mother32" });
    auto& m = *r.model;
    int jacksChanged = 0;
    std::vector<int> announced;
    m.onJacksChanged = [&] { ++jacksChanged; };
    m.onChoiceChanged = [&] (int input) { announced.push_back (input); };
    // Every announcement since the last clear was for this input (and there was one).
    const auto onlyFor = [&announced] (int input)
    {
        const bool ok = ! announced.empty() && std::all_of (announced.begin(), announced.end(), [input] (int i) { return i == input; });
        announced.clear();
        return ok;
    };

    // A rack cable added: only its input is announced; the jacks stay.
    r.rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", {} });
    r.caughtUp();
    CHECK (onlyFor (r.input (1, "vco1VOct")));

    // Through the model, in one slot, then moved between slots.
    const int cutoff = r.input (1, "vcfCutoff");
    m.setChoice (cutoff, r.from (1, "vcoSaw"));
    r.caughtUp();
    CHECK (onlyFor (cutoff));
    m.setChoice (cutoff, r.from (0, "vcfEg"));
    r.caughtUp();
    CHECK (onlyFor (cutoff));
    m.setChoice (r.input (rackJacks, "out5"), r.from (0, "vca"));
    r.caughtUp();
    CHECK (onlyFor (r.input (rackJacks, "out5")));

    // The instrument's own parameter changed from outside (a host, a preset): that input only.
    setPlainValue (*r.rack->instrument (1), "cable.vcfRes", (float) CM::fiveVolts);
    r.caughtUp();
    CHECK (onlyFor (r.input (1, "vcfRes")));

    // Only a look changed, or nothing: no input announced.
    m.setColour (cutoff, juce::Colours::orange);
    m.setLink (cutoff, r.input (1, "vcfRes"));
    r.caughtUp();
    r.caughtUp();
    CHECK (announced.empty());
    CHECK (jacksChanged == 0);

    // A slot's instrument changed: the jacks are renumbered, once per refresh.
    r.rack->setInstrument (2, "dfam");
    r.caughtUp();
    CHECK (jacksChanged == 1);
    CHECK (m.flatInput (2, 0) == r.bay (0).numInputs() + r.bay (1).numInputs());

    // A whole state loaded is new instruments too.
    juce::MemoryBlock saved;
    r.rack->getStateInformation (saved);
    r.rack->setStateInformation (saved.getData(), (int) saved.getSize());
    r.caughtUp();
    CHECK (jacksChanged == 2);
    announced.clear();
    r.caughtUp();
    CHECK (jacksChanged == 2 && announced.empty());
}

void checkSetInstrumentDropsItsLinks()
{
    auto rack = makeRack ({ "dfam", "mother32", "mother32" });
    rack->setStackLink (1, "vcfCutoff", 0, "extAudio");        // in slot 2, stacked on slot 1
    rack->setStackLink (0, "vcaCv", 1, "mixCv");               // in slot 1, stacked on slot 2
    rack->setStackLink (2, "vcfCutoff", 0, "extAudio");        // slot 3 on slot 1: slot 2 not involved
    rack->setStackLink (2, "vcfRes", rackJacks, "out2");       // on OUT 2: not slot 2's either
    CHECK (rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", {} }));
    CHECK (rack->addCable ({ 1, "vca", 2, "extAudio", {} }));
    CHECK (rack->addCable ({ 2, "vca", 0, "extAudio", {} }));
    CHECK (rack->addCable ({ 0, "vco1", rackJacks, "out2", {} }));

    putPlaying (*rack, 1, "dfam");
    CHECK (rack->findStackLink (1, "vcfCutoff") == std::nullopt);
    CHECK (rack->findStackLink (0, "vcaCv") == std::nullopt);
    CHECK (rack->findStackLink (2, "vcfCutoff") != std::nullopt);
    CHECK (rack->findStackLink (2, "vcfRes") != std::nullopt);
    CHECK (rack->getCables().size() == 2);
    CHECK (rack->findCable (2, "vco1VOct") == std::nullopt && rack->findCable (0, "extAudio") != std::nullopt);

    // Emptying slot 1 takes every link and cable that touches it.
    rack->setInstrument (0, {});
    CHECK (rack->findStackLink (2, "vcfCutoff") == std::nullopt && rack->findStackLink (2, "vcfRes") != std::nullopt);
    CHECK (rack->getCables().empty());

    // An empty jack removes a link.
    rack->setStackLink (2, "vcfRes", 0, {});
    CHECK (rack->findStackLink (2, "vcfRes") == std::nullopt);
}

// The rack's 4 Hz timer run by hand for half a second: long enough for it to free anything it may.
void runRackTimerAWhile()
{
    for (int wait = 0; wait < 10; ++wait)
    {
        juce::Thread::sleep (50);
        juce::Timer::callPendingTimersSynchronously();
    }
}

void checkRetiredWaitsForTheWindow()
{
    // While the rack's window is open and has not caught up with a change, the instrument taken out
    // stays (the window's cable layer may still hold its parameters), timer or not; it goes once the
    // window has caught up. Playback stopped, so only the window holds it.
    RackWithBareWindow rack;
    rack.setCanSyncToHost (false);
    rack.setInstrument (0, "dfam");
    std::unique_ptr<juce::AudioProcessorEditor> window (rack.createEditorAndMakeActive());
    CHECK (window != nullptr && rack.getActiveEditor() == window.get());

    juce::ValueTree held = rack.instrument (0)->getState().state;
    rack.setInstrument (0, "mother32");
    runRackTimerAWhile();
    CHECK (held.getReferenceCount() > 1);
    rack.windowCaughtUp();
    CHECK (held.getReferenceCount() == 1);

    // Catching up before a change does not count for it.
    juce::ValueTree heldNext = rack.instrument (0)->getState().state;
    rack.windowCaughtUp();
    rack.setInstrument (0, {});
    runRackTimerAWhile();
    CHECK (heldNext.getReferenceCount() > 1);
    rack.windowCaughtUp();
    CHECK (heldNext.getReferenceCount() == 1);

    // A loaded state retires every slot the same way.
    rack.setInstrument (0, "dfam");
    rack.windowCaughtUp();
    juce::ValueTree heldLoad = rack.instrument (0)->getState().state;
    juce::MemoryBlock saved;
    makeRack ({ "mother32" })->getStateInformation (saved);
    rack.setStateInformation (saved.getData(), (int) saved.getSize());
    runRackTimerAWhile();
    CHECK (heldLoad.getReferenceCount() > 1);
    rack.windowCaughtUp();
    CHECK (heldLoad.getReferenceCount() == 1);

    // The window closed without catching up: nothing waits for it, the timer frees it.
    juce::ValueTree heldClosed = rack.instrument (0)->getState().state;
    rack.setInstrument (0, "dfam");
    CHECK (heldClosed.getReferenceCount() > 1);
    rack.editorBeingDeleted (window.get()); // as a host's wrapper does when it closes the window
    window.reset();
    runRackTimerAWhile();
    CHECK (heldClosed.getReferenceCount() == 1);
}

// Runs the message loop for a moment, so anything posted to it (a change message, a timer) is
// delivered. JUCE's dispatch loop runs once per program, so only the last test may call this.
void runMessageLoopOnce (int milliseconds)
{
    struct Stopper : juce::Timer
    {
        void timerCallback() override { juce::MessageManager::getInstance()->stopDispatchLoop(); }
    } stopper;
    stopper.startTimer (milliseconds);
    juce::MessageManager::getInstance()->runDispatchLoop();
}

void checkStackLinkLeavesWithItsCable()
{
    // A cable inside one slot stacked on another slot's input keeps its link in the rack. When the
    // cable moves between slots, or is unplugged, that link goes too: it must not come back later.
    ModelRack r ({ "dfam", "mother32" });
    auto& m = *r.model;
    const int cutoff = r.input (1, "vcfCutoff"), dfamExt = r.input (0, "extAudio");

    m.setChoice (cutoff, r.from (1, "vcoSaw"));
    m.setLink (cutoff, dfamExt);
    CHECK (r.rack->findStackLink (1, "vcfCutoff") != std::nullopt && m.link (cutoff) == dfamExt);
    m.setChoice (cutoff, r.from (0, "vcaEg"));
    CHECK (r.rack->findStackLink (1, "vcfCutoff") == std::nullopt);
    m.setChoice (cutoff, r.from (1, "vcoSaw"));
    CHECK (r.rack->findStackLink (1, "vcfCutoff") == std::nullopt && m.link (cutoff) == -1);

    m.setLink (cutoff, dfamExt);
    m.setChoice (cutoff, CableModel::normalled);
    CHECK (r.rack->findStackLink (1, "vcfCutoff") == std::nullopt && m.link (cutoff) == -1);
}

// ---------------------------------------------------------------- Three threads at once

// If the three-thread check has not finished within its limit, it has deadlocked: say so and end the
// program, rather than leave a test run waiting for ctest's timeout.
class HangWatchdog
{
public:
    explicit HangWatchdog (int seconds)
        : thread ([this, seconds]
                  {
                      std::unique_lock<std::mutex> lock (mutex);
                      if (! done.wait_for (lock, std::chrono::seconds (seconds), [this] { return finished; }))
                      {
                          std::printf ("FAIL: the three threads have not finished after %d s: a deadlock\n", seconds);
                          std::_Exit (3);
                      }
                  })
    {
    }
    ~HangWatchdog()
    {
        {
            const std::lock_guard<std::mutex> lock (mutex);
            finished = true;
        }
        done.notify_one();
        thread.join();
    }

private:
    std::mutex mutex;
    std::condition_variable done;
    bool finished = false;
    std::thread thread;
};

void checkLoadDuringRebuildWaits()
{
    // Bert's case: the window starts rebuilding (reads the generation, refreshes its cable model on the
    // instruments there now), a host thread loads another rack in the middle, and the rebuild ends. It
    // may claim only what it saw, so the instruments its model still holds are not freed under it.
    ModelRack r ({ "dfam", "mother32" });
    CHECK (r.rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", juce::Colours::red }));
    r.caughtUp();
    juce::ValueTree heldDfam = r.rack->instrument (0)->getState().state;
    juce::MemoryBlock other;
    makeRack ({ "subharmonicon", "dfam" })->getStateInformation (other);

    const auto seen = r.rack->contentsGenerationNow();
    r.model->refresh();
    std::thread host ([&] { r.rack->setStateInformation (other.getData(), (int) other.getSize()); });
    host.join();
    r.rack->windowCaughtUp (seen);
    runRackTimerAWhile();
    CHECK (heldDfam.getReferenceCount() > 1);

    // The model built on them still reads safely (under AddressSanitizer this would be a use after free).
    for (int i = 0; i < r.model->numInputs(); ++i)
        CHECK (r.model->order (i) >= 0 && r.model->link (i) >= -1);

    // The host's change message brings the next rebuild, which catches up and lets them go.
    r.caughtUp();
    CHECK (heldDfam.getReferenceCount() == 1);
    CHECK (r.rack->instrumentType (0) == "subharmonicon");
}

void checkPresetLoadWhileHostSaves()
{
    // Bert's deadlock: a preset or Init on an instrument panel inside the rack sets that instrument's
    // parameters inside its APVTS state lock, and on the message thread each cable parameter's
    // attachment runs the rack's cable model at once. A host saving the rack meanwhile holds the
    // rack's contents lock and then takes that same state lock (stateAsXml). If the cable model read
    // the rack (findCable takes the contents lock) from inside that callback, each thread would wait
    // for the other for ever. A watchdog ends the run with exit code 4 rather than hanging.
    ModelRack r ({ "dfam" });
    auto& dfam = *r.rack->instrument (0);
    const auto& bay = dfam.patchBay();
    CHECK (bay.numInputs() > 0 && bay.numOutputs() > 0);
    // Two presets whose cables differ in every input, so every attachment fires on every load.
    std::vector<juce::String> ids;
    for (int i = 0; i < bay.numInputs(); ++i)
        ids.push_back (juce::String ("cable.") + bay.input (i).id);
    for (const auto& id : ids)
        setPlainValue (dfam, id, 0.0f);
    const auto presetA = dfam.stateAsXml();
    for (const auto& id : ids)
        setPlainValue (dfam, id, (float) CableModel::firstOutput);
    const auto presetB = dfam.stateAsXml();

    std::atomic<bool> done { false };
    std::mutex m;
    std::condition_variable cv;
    std::thread watchdog ([&]
    {
        std::unique_lock<std::mutex> lock (m);
        if (! cv.wait_for (lock, std::chrono::seconds (60), [&] { return done.load(); }))
        {
            std::printf ("FAIL: a preset load and a host save deadlocked\n");
            std::fflush (stdout);
            std::_Exit (4);
        }
    });
    std::atomic<int> saves { 0 };
    std::thread host ([&]
    {
        while (! done)
        {
            juce::MemoryBlock saved;
            r.rack->getStateInformation (saved);
            ++saves;
        }
    });

    int loads = 0;
    const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds (800);
    while (std::chrono::steady_clock::now() < until || loads < 50 || saves < 20)
    {
        CHECK (dfam.restoreStateFromXml (loads % 2 == 0 ? *presetB : *presetA));
        ++loads;
        if (loads > 200000)
            break;
    }
    {
        const std::lock_guard<std::mutex> lock (m);
        done = true;
    }
    cv.notify_all();
    host.join();
    watchdog.join();
    CHECK (loads >= 50 && saves >= 20);

    // The last preset loaded is what the instrument and the rack's cable layer now say.
    r.caughtUp();
    const int last = (loads - 1) % 2 == 0 ? CableModel::firstOutput : 0; // presetB plugs in the first output
    CHECK (cableParameter (dfam, bay.input (0).id) == last);
    CHECK (r.model->choice (r.model->flatInput (0, 0)) == (last == 0 ? CableModel::normalled : CableModel::firstOutput + r.model->flatOutput (0, 0)));
}

void checkSaveThreadDoesNotRedrawCables()
{
    // Bert's finding: a host's save (copyState) writes every moved parameter's value into the state
    // tree on the host's thread, and a host's load replaces the tree there; the cable model listens
    // to that tree. It must not run the window's redraw (PatchPanel::wake: repaint, start a timer)
    // from there.
    ModelRack r ({ "dfam" });
    auto& dfam = *r.rack->instrument (0);
    omega::ui::ParameterCableModel own (dfam, dfam.patchBay(), "cable.");
    const auto messageThread = std::this_thread::get_id();
    std::atomic<int> onMessageThread { 0 }, elsewhere { 0 };
    // Two projects whose first cable differs in colour, for the host to load.
    juce::MemoryBlock projectA, projectB;
    own.setColour (0, juce::Colours::red);
    dfam.getStateInformation (projectA);
    own.setColour (0, juce::Colours::blue);
    dfam.getStateInformation (projectB);
    own.onAppearanceChanged = [&] { ++(std::this_thread::get_id() == messageThread ? onMessageThread : elsewhere); };

    // Without a knob the host would do nothing and the check below would pass on no work at all.
    auto* knob = dfam.getParameters().isEmpty() ? nullptr : dfam.getParameters()[0];
    CHECK (knob != nullptr);
    std::thread host ([&]
    {
        for (int i = 0; i < 20 && knob != nullptr; ++i)
        {
            knob->setValueNotifyingHost ((i % 2) == 0 ? 0.25f : 0.75f); // a host automating a knob
            juce::MemoryBlock saved;
            dfam.getStateInformation (saved);                           // and saving
            const auto& project = (i % 2) == 0 ? projectA : projectB;   // and loading a project
            dfam.setStateInformation (project.getData(), (int) project.getSize());
        }
    });
    host.join();
    CHECK (elsewhere == 0);
    // The host's loads did reach the tree the model listens to (the last one was projectB), so the
    // check above saw real off-thread changes rather than none.
    CHECK (own.colour (0) == juce::Colours::blue);

    // On the message thread a change is still announced at once.
    own.setColour (0, juce::Colours::orange);
    CHECK (onMessageThread > 0 && elsewhere == 0);
}

void checkCableLooksWhileHostSavesAndLoads()
{
    // The message thread writes and reads the live state tree's own properties (a cable's
    // colour, link and order, the preset name) while a host saves (copyState) and loads (replaceState)
    // on its own thread. ProcessorBase::stateTreeLock keeps the two apart. Without it the tree's
    // property list could be reallocated in the middle of a copy, or the tree swapped in the middle of
    // a read: AddressSanitizer reports that. A watchdog ends a hang with exit code 5.
    ModelRack r ({ "dfam" });
    auto& dfam = *r.rack->instrument (0);
    omega::ui::ParameterCableModel own (dfam, dfam.patchBay(), "cable.");
    const int inputs = own.numInputs();
    CHECK (inputs >= 2);
    juce::MemoryBlock stateA, stateB;
    own.setColour (0, juce::Colours::red);
    dfam.getStateInformation (stateA);
    own.setColour (0, juce::Colours::blue);
    own.setLink (1, 0);
    dfam.getStateInformation (stateB);

    std::atomic<bool> done { false };
    std::mutex m;
    std::condition_variable cv;
    std::thread watchdog ([&]
    {
        std::unique_lock<std::mutex> lock (m);
        if (! cv.wait_for (lock, std::chrono::seconds (60), [&] { return done.load(); }))
        {
            std::printf ("FAIL: cable look edits and a host save or load deadlocked\n");
            std::fflush (stdout);
            std::_Exit (5);
        }
    });
    std::atomic<int> hostCalls { 0 };
    std::thread host ([&]
    {
        for (int i = 0; ! done; ++i)
        {
            if (i % 2 == 0)
            {
                juce::MemoryBlock saved;
                dfam.getStateInformation (saved);
            }
            else
            {
                const auto& load = (i % 4 == 1) ? stateA : stateB;
                dfam.setStateInformation (load.getData(), (int) load.getSize());
            }
            ++hostCalls;
        }
    });

    int edits = 0;
    juce::Random random (25);
    const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds (800);
    while ((std::chrono::steady_clock::now() < until || hostCalls < 40) && edits < 2000000)
    {
        const int i = random.nextInt (inputs);
        switch (random.nextInt (5))
        {
            case 0: own.setColour (i, juce::Colour ((juce::uint32) random.nextInt() | 0xff000000u)); break;
            case 1: own.setLink (i, random.nextBool() ? -1 : (i + 1) % inputs); break;
            case 2: own.setOrder (i, random.nextInt (inputs)); break;
            case 3: CHECK (dfam.getPresets().currentName().isNotEmpty()); break;
            default: CHECK (own.link (i) >= -1 && own.order (i) >= 0); (void) own.colour (i); break;
        }
        ++edits;
    }
    {
        const std::lock_guard<std::mutex> lock (m);
        done = true;
    }
    cv.notify_all();
    host.join();
    watchdog.join();
    CHECK (edits > 1000 && hostCalls >= 40);
}

// Drags a plug from one jack of the panel to another with the mouse, as the user would: pressed on
// the jack at `from`, dragged in steps, let go at `to` (the panel's coordinates).
void dragOnPanel (omega::ui::PatchPanel& panel, juce::Point<int> from, juce::Point<int> to, bool withCtrl = false)
{
    auto* jack = panel.getComponentAt (from);
    CHECK (jack != nullptr && jack != &panel);
    if (jack == nullptr || jack == &panel)
        return;
    auto source = juce::Desktop::getInstance().getMainMouseSource();
    const auto start = jack->getLocalPoint (&panel, from).toFloat();
    const auto now = juce::Time::getCurrentTime();
    const auto event = [&] (juce::Point<int> inPanel, bool dragged)
    {
        return juce::MouseEvent (source, jack->getLocalPoint (&panel, inPanel).toFloat(), juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier | (withCtrl ? juce::ModifierKeys::commandModifier : 0)),
                                 juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
                                 juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX,
                                 juce::MouseInputSource::defaultTiltY, jack, jack, now, start, now, 1, dragged);
    };
    jack->mouseDown (event (from, false));
    for (int step = 1; step <= 4; ++step)
        jack->mouseDrag (event (from + (to - from) * step / 4, true));
    jack->mouseUp (event (to, true));
}

void checkCablesOnlyJoinOutputsToInputs()
{
    ModelRack r ({ "dfam" });
    auto& dfam = *r.rack->instrument (0);
    omega::ui::ParameterCableModel model (dfam, dfam.patchBay(), "cable.");
    omega::ui::StatusBar status;
    omega::ui::PatchPanel panel (model, status);
    // Outputs along the top, inputs along the bottom, far enough apart that each drop finds one jack.
    for (int o = 0; o < model.numOutputs(); ++o)
        panel.placeOutput (o, { 60 + 80 * o, 60 });
    for (int i = 0; i < model.numInputs(); ++i)
        panel.placeInput (i, { 60 + 80 * i, 220 });
    panel.setSize (80 * juce::jmax (model.numOutputs(), model.numInputs()) + 120, 300);
    panel.resized();
    panel.setVisible (true); // a hidden component finds nothing under the mouse

    std::vector<int> outs; // the outputs shown on the panel
    for (int o = 0; o < model.numOutputs(); ++o)
        if (panel.outputCentre (o) != juce::Point<int>())
            outs.push_back (o);
    CHECK (outs.size() >= 2 && model.numInputs() >= 3);
    if (outs.size() < 2 || model.numInputs() < 3)
        return;
    const auto choices = [&]
    {
        std::vector<int> c;
        for (int i = 0; i < model.numInputs(); ++i)
            c.push_back (model.choice (i));
        return c;
    };
    const auto refused = [&] { return status.text().startsWith ("Can't patch"); };
    const auto out = [&] (int o) { return panel.outputCentre (outs[(size_t) o]); };
    const auto in = [&] (int i) { return panel.inputCentre (i); };
    const auto empty = choices();

    // An output on an output: no cable anywhere, and the status bar says why.
    dragOnPanel (panel, out (0), out (1));
    CHECK (choices() == empty && refused());

    // An unpatched input on another unpatched input: the same.
    dragOnPanel (panel, in (1), in (2));
    CHECK (choices() == empty && refused());

    // The right way round still patches (so the drags above were real drags that found jacks).
    dragOnPanel (panel, out (0), in (0));
    CHECK (model.choice (0) == CableModel::firstOutput + outs[0]);
    const auto patched = choices();

    // That cable's input plug picked up and let go on an output: it stays where it was, not unplugged.
    dragOnPanel (panel, in (0), out (1));
    CHECK (choices() == patched && refused());

    // An input dropped on an output is still the right way round.
    dragOnPanel (panel, in (1), out (1));
    CHECK (model.choice (1) == CableModel::firstOutput + outs[1]);

    // More outputs dropped on the first input stack in it, up to four; the fifth is refused, and so is
    // one already there.
    const int numInputs = model.numInputs();
    const auto from = [&] (int o) { return CableModel::firstOutput + outs[(size_t) o]; };
    CHECK (outs.size() >= 5);
    if (outs.size() < 5)
        return;
    dragOnPanel (panel, out (0), in (0));
    CHECK (status.text().contains ("already") && model.choice (numInputs) == CableModel::normalled);
    for (int o = 1; o < 4; ++o)
        dragOnPanel (panel, out (o), in (0));
    for (int o = 0; o < 4; ++o)
        CHECK (model.choice (o * numInputs) == from (o));
    dragOnPanel (panel, out (4), in (0));
    CHECK (status.text().contains ("full"));
    for (int o = 0; o < 4; ++o)
        CHECK (model.choice (o * numInputs) == from (o));

    // Picked up by its uncovered corner, the bottom plug moves alone: to a free input, then away to unplug it.
    dragOnPanel (panel, in (0) + juce::Point<int> (-6, -6), in (2));
    CHECK (model.choice (0) == CableModel::normalled && model.choice (2) == from (0) && model.choice (numInputs) == from (1));
    dragOnPanel (panel, in (2), in (2) + juce::Point<int> (0, 70));
    CHECK (model.choice (2) == CableModel::normalled);
    // Its place takes the next one.
    dragOnPanel (panel, out (4), in (0));
    CHECK (model.choice (0) == from (4));

    // Stacking: Ctrl-drag a patched input to take its signal on to the next, and that one on to a third.
    for (int lead = 0; lead < model.numLeads(); ++lead)
    {
        model.setChoice (lead, CableModel::normalled);
        model.setLink (lead, -1);
    }
    const auto corner = juce::Point<int> (-6, -6); // the lower plug's uncovered part, where two share a jack
    dragOnPanel (panel, out (0), in (0));
    dragOnPanel (panel, in (0), in (1), true);
    CHECK (model.choice (1) == from (0) && model.link (1) == 0);
    dragOnPanel (panel, in (1), in (2), true);
    CHECK (model.choice (2) == from (0) && model.link (2) == 1);

    // The first cable's far end can't go on a cable that is itself stacked on the first.
    dragOnPanel (panel, out (0), in (2), true);
    CHECK (status.text().contains ("on itself"));
    CHECK (model.choice (0) == from (0) && model.link (0) == -1 && model.link (1) == 0 && model.link (2) == 1);

    // The middle one unplugged: the third goes back to the output and still plays.
    dragOnPanel (panel, in (1) + corner, in (1) + juce::Point<int> (0, 70));
    CHECK (model.choice (1) == CableModel::normalled);
    CHECK (model.choice (2) == from (0) && model.link (2) == -1);

    // The first given another source (automation): a link onto it no longer holds, so stacking a cable
    // from that output again is not refused as a loop, and nothing else moves.
    model.setLink (2, 0);
    model.setChoice (0, from (1));
    CHECK (model.choice (2) == from (0));
}

void checkTextsReadBackAsThemselves()
{
    // What a control says of its value, typed back in, gives a value that says the same (clap-validator asks for this).
    for (const auto& i : omega::rack::instrumentTypes())
    {
        auto p = i.create();
        for (auto* parameter : p->getParameters())
            for (int n = 0; n <= 99; ++n)
            {
                const auto text = parameter->getText ((float) n / 99.0f, 1024);
                const auto again = parameter->getText (parameter->getValueForText (text), 1024);
                if (text != again)
                {
                    std::printf ("  %s, %s: '%s' comes back as '%s'\n", i.info->name, parameter->getName (64).toRawUTF8(), text.toRawUTF8(), again.toRawUTF8());
                    CHECK (text == again);
                    break;
                }
            }
    }
}

void checkTogglesHoldExactValues()
{
    // An on/off parameter holds exactly 0 or 1, whatever a host sets, so a project load gives back
    // exactly what was saved (pluginval's state restoration check failed at random on
    // juce::AudioParameterBool, which keeps 0.63 as 0.63). Every instrument and the rack.
    auto rack = makeRack ({ "dfam", "mother32", "subharmonicon", "labyrinth" });
    int toggles = 0;
    // The rack last: loading its state replaces the instruments it holds.
    for (int which = 0; which <= 4; ++which)
    {
        juce::AudioProcessor* p = which < 4 ? static_cast<juce::AudioProcessor*> (rack->instrument (which)) : rack.get();
        std::vector<std::pair<juce::AudioProcessorParameter*, float>> set;
        juce::Random random (7);
        for (auto* parameter : p->getParameters())
            if (parameter->isBoolean())
            {
                ++toggles;
                const float asked = 0.05f + 0.9f * random.nextFloat();
                parameter->setValueNotifyingHost (asked);
                CHECK (parameter->getValue() == (asked >= 0.5f ? 1.0f : 0.0f));
                set.push_back ({ parameter, parameter->getValue() });
            }
        juce::MemoryBlock saved;
        p->getStateInformation (saved);
        // Load from the other side first: the toggles must move back, so a load that did nothing fails.
        for (auto& [parameter, value] : set)
            parameter->setValueNotifyingHost (value >= 0.5f ? 0.3f : 0.7f); // the other side
        p->setStateInformation (saved.getData(), (int) saved.getSize());
        for (auto& [parameter, value] : set)
            CHECK (parameter->getValue() == value);
        // Then from an inexact value on the same side, as pluginval's state restoration check does.
        for (auto& [parameter, value] : set)
            parameter->setValueNotifyingHost (value >= 0.5f ? 0.9f : 0.1f); // back to the same side
        p->setStateInformation (saved.getData(), (int) saved.getSize());
        for (auto& [parameter, value] : set)
            CHECK (parameter->getValue() == value);
    }
    CHECK (toggles >= 10);
}

void checkWindowReadsWhileHostLoads()
{
    // A host may load a state on its own thread while the window reads the rack's contents on the
    // message thread. Every reader takes contentsLock and hands back a copy, so nothing it holds is
    // freed under it (Fred's AddressSanitizer run found the cable list read as it was rebuilt). Needs
    // AddressSanitizer to see a missing lock: a plain build only crashes now and then.
    auto rack = makeRack ({ "dfam", "mother32" });
    CHECK (rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", juce::Colours::red }));
    CHECK (rack->addCable ({ 1, "vca", 0, "extAudio", juce::Colours::green }));
    CHECK (rack->addCable ({ 0, "vco2", rackJacks, "out3", juce::Colours::blue }));
    rack->setStackLink (1, "vcfCutoff", 0, "extAudio"); // so findStackLink has a list to read
    CHECK (rack->findStackLink (1, "vcfCutoff").has_value());
    juce::MemoryBlock withCables, without;
    rack->getStateInformation (withCables);
    makeRack ({ "mother32", "dfam" })->getStateInformation (without);

    // The host: the two states one after the other, so every other load frees three cables and a
    // stack link (the list is cleared) while the window may be reading them.
    std::atomic<bool> stop { false };
    std::atomic<int> loads { 0 };
    std::thread host ([&]
    {
        for (int i = 0; ! stop.load(); ++i)
        {
            const auto& state = (i % 2 == 0) ? without : withCables;
            rack->setStateInformation (state.getData(), (int) state.getSize());
            ++loads;
        }
    });

    // The window, one reader at a time and then all together. Each reader gets a phase of its own
    // because the readers that lock line the window up behind the host's load: a single reader that
    // lost its lock would, in a mixed loop, almost never be reading when the list is cleared, and
    // the test would pass with it broken (mutation-checked: the old unlocked getCables survived the
    // mixed loop and fails the getCables phase).
    long long seen = 0;
    const auto readCables = [&]
    {
        for (const auto& c : rack->getCables())
            seen += c.toJack.length() + c.fromJack.length();
    };
    const auto readCable = [&]
    {
        if (const auto c = rack->findCable (1, "vco1VOct"))
            seen += c->fromJack.length() + c->toJack.length();
    };
    const auto readStackLink = [&]
    {
        if (const auto l = rack->findStackLink (1, "vcfCutoff"))
            seen += l->onJack.length() + l->toJack.length();
    };
    const auto readAll = [&]
    {
        readCables();
        readCable();
        readStackLink();
        for (int s = 0; s < numSlots; ++s)
            seen += rack->instrumentType (s).length() + rack->midiChannel (s);
    };
    const std::pair<const char*, std::function<void()>> phases[] = {
        { "getCables", readCables }, { "findCable", readCable }, { "findStackLink", readStackLink }, { "all readers", readAll }
    };

    for (const auto& [name, read] : phases)
    {
        const int loadsBefore = loads.load();
        int reads = 0;
        const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds (400);
        while (std::chrono::steady_clock::now() < until)
        {
            read();
            // The rack frees what it took out, on this thread only; now and then, so the reader is
            // reading most of the time.
            if (++reads % 64 == 0)
                juce::Timer::callPendingTimersSynchronously();
        }
        const int loadsDuring = loads.load() - loadsBefore;
        std::printf ("  %s: %d reads while %d loads ran on another thread\n", name, reads, loadsDuring);
        CHECK (reads > 100 && loadsDuring >= 2); // both threads really ran in this phase
    }
    stop = true;
    host.join();
    juce::Timer::callPendingTimersSynchronously();
    std::printf ("  (%lld)\n", seen); // used, so the reads are not optimised away
}

void checkThreeThreadsAtOnce()
{
    // contentsLock under load. An audio thread plays the rack block after block while, at the same
    // time, a host thread saves, loads and prepares (hosts do all three off the message thread) and the
    // main thread, which is the message thread here, changes slots, cables, MIDI channels and window
    // settings and runs the rack's timer. Afterwards: nothing crashed or hung, every sample was
    // finite, a save and load gives the same rack, and every instrument taken out has been freed.
    //
    // The host model: the audio callback and prepare or release never overlap (every JUCE wrapper and
    // host keeps them apart; a test that let them overlap would be testing a broken host). Here a
    // test mutex stands for the host's callback lock, and the audio thread plays only while prepared.
    auto rack = makeRack ({ "dfam", "mother32" });
    CHECK (rack->addCable ({ 0, "vcaEg", 1, "vco1VOct", {} }));

    // States the host loads: other instruments with a cable, an empty rack, the rack as it started.
    std::vector<juce::MemoryBlock> states (3);
    {
        auto other = makeRack ({ "subharmonicon", "labyrinth", "", "mother32" });
        other->setMidiChannel (3, RackProcessor::midiAllChannels);
        other->addCable ({ 3, "vca", rackJacks, "out2", {} });
        other->getStateInformation (states[0]);
        makeRack()->getStateInformation (states[1]);
        rack->getStateInformation (states[2]);
    }

    const int channels = rack->getTotalNumOutputChannels();
    std::mutex callbackLock;   // the host's: held around each block, and around prepare and release
    bool prepared = false;     // under callbackLock
    int hostBlock = defaultBlock; // the block size prepared; under callbackLock
    std::atomic<bool> stop { false };
    std::atomic<int> hostWaiting { 0 }; // the host wants callbackLock: the audio thread steps aside
    std::atomic<int> blocks { 0 }, nonFinite { 0 }, hostCalls { 0 }, messageCalls { 0 };

    // Every instrument seen in a slot, held by its parameter tree (as checkSlotChangesWhilePlaying
    // does): one reference is the test's, another the instrument's own while it lives. Read on the
    // message thread while a host thread may be loading, as the window does; an instrument taken out
    // is freed only on this thread, so the pointer stays good here.
    std::vector<juce::ValueTree> held;
    const auto capture = [&]
    {
        for (int s = 0; s < numSlots; ++s)
            if (auto* p = rack->instrument (s))
            {
                const auto tree = p->getState().state;
                if (std::find (held.begin(), held.end(), tree) == held.end())
                    held.push_back (tree);
            }
    };

    {
        const std::lock_guard<std::mutex> lock (callbackLock);
        prepare (*rack, defaultRate, defaultBlock);
        prepared = true;
    }
    capture();

    HangWatchdog watchdog (60);

    // The audio thread: one block after another, mostly the size prepared, now and then a single
    // sample or more than prepared, with notes and note-offs on changing channels.
    std::thread audio ([&]
    {
        juce::Random random (11);
        juce::AudioBuffer<float> buffer (channels, 4 * 1024 + 3);
        juce::MidiBuffer midi;
        midi.ensureSize (256);
        while (! stop.load())
        {
            // A real audio thread leaves gaps between callbacks; this one would take the lock again at
            // once and starve the host, so it waits while the host is asking for it.
            while (hostWaiting.load() > 0 && ! stop.load())
                std::this_thread::yield();
            {
                const std::lock_guard<std::mutex> lock (callbackLock);
                if (prepared)
                {
                    const int pick = random.nextInt (10);
                    const int size = pick == 0 ? 1 : pick == 1 ? 2 * hostBlock + 3 : hostBlock;
                    buffer.setSize (channels, size, false, false, true);
                    midi.clear();
                    const int channel = 1 + random.nextInt (16), note = 36 + random.nextInt (48);
                    if (random.nextInt (4) == 0)
                        midi.addEvent (juce::MidiMessage::noteOn (channel, note, (juce::uint8) 100), random.nextInt (size));
                    if (random.nextInt (4) == 0)
                        midi.addEvent (juce::MidiMessage::noteOff (channel, note), random.nextInt (size));
                    rack->processBlock (buffer, midi);

                    // Every sample of every output, main and aux.
                    for (int ch = 0; ch < channels; ++ch)
                        for (int i = 0; i < size; ++i)
                            if (! std::isfinite (buffer.getSample (ch, i)))
                                nonFinite.fetch_add (1);
                    blocks.fetch_add (1);
                    continue;
                }
            }
            std::this_thread::yield(); // stopped: wait for the host to prepare again
        }
    });

    // The host thread: save, load one of the states (or its own last save), release and prepare again
    // at another rate and size, read and write a window setting.
    std::thread host ([&]
    {
        juce::Random random (23);
        juce::MemoryBlock lastSave = states[2];
        const double rates[] = { 44100.0, 48000.0, 96000.0 };
        const int sizes[] = { 32, 128, 512, 1024 };
        // Takes callbackLock as a host does to prepare or release, having asked the audio thread to
        // step aside.
        const auto withCallbackLock = [&] (const std::function<void()>& f)
        {
            hostWaiting.fetch_add (1);
            const std::lock_guard<std::mutex> lock (callbackLock);
            hostWaiting.fetch_sub (1);
            f();
        };
        while (! stop.load())
        {
            switch (random.nextInt (6))
            {
                case 0:
                case 1:
                    rack->getStateInformation (lastSave);
                    break;
                case 2:
                {
                    const auto& state = random.nextInt (4) == 0 ? lastSave : states[(size_t) random.nextInt (3)];
                    rack->setStateInformation (state.getData(), (int) state.getSize());
                    break;
                }
                case 3:
                    // Release; most times prepare again straight away, else leave the rack stopped a while.
                    withCallbackLock ([&]
                    {
                        prepared = false;
                        rack->releaseResources();
                        if (random.nextInt (3) != 0)
                        {
                            hostBlock = sizes[random.nextInt (4)];
                            prepare (*rack, rates[random.nextInt (3)], hostBlock);
                            prepared = true;
                        }
                    });
                    break;
                case 4:
                    withCallbackLock ([&]
                    {
                        if (! prepared)
                        {
                            hostBlock = sizes[random.nextInt (4)];
                            prepare (*rack, rates[random.nextInt (3)], hostBlock);
                            prepared = true;
                        }
                    });
                    break;
                default:
                    rack->setWindowSetting ("hostSide", random.nextInt (1000));
                    (void) rack->getWindowSettings();
                    break;
            }
            hostCalls.fetch_add (1);
            std::this_thread::sleep_for (std::chrono::milliseconds (1));
        }
    });

    // The message thread (this one): slot, cable, MIDI channel and window changes, a save now and
    // then, the window's reads, the rack's timer run by hand (the message loop can run only once per program, see
    // runMessageLoopOnce), for about three seconds.
    {
        juce::Random random (37);
        const char* const types[] = { "dfam", "mother32", "subharmonicon", "labyrinth", "" };
        const char* const sequencers[] = { "seq1601", "bq10", "rs9", "sq1", "oxione", "sq64", "" };
        const char* const outputs[] = { "vcaEg", "vca", "vco1", "vco2", "vcoSaw", "lfoTri", "pitch", "vcfEg" };
        const char* const inputs[] = { "vco1VOct", "vcfCutoff", "vcfRes", "extAudio", "vcaCv", "vco1Cv", "mixCv", "out1", "out5" };
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds (3);
        for (int round = 0; std::chrono::steady_clock::now() < until; ++round)
        {
            const int slot = random.nextInt (numSlots);
            switch (random.nextInt (7))
            {
                case 0:
                    rack->setInstrument (slot, isSequencerSlot (slot) ? sequencers[random.nextInt (7)] : types[random.nextInt (5)]);
                    break;
                case 1:
                case 2:
                {
                    // Any pair of jack names: many are refused (not on that instrument, or the slot is
                    // empty), which exercises the lookup as much as the hand-over. An "out" input is
                    // one of the rack's OUT jacks.
                    const juce::String input = inputs[random.nextInt (9)];
                    const int to = input.startsWith ("out") ? rackJacks : random.nextInt (numSlots);
                    if (random.nextBool())
                        rack->addCable ({ slot, outputs[random.nextInt (8)], to, input, {} });
                    else
                        rack->removeCable (to, input);
                    break;
                }
                case 3:
                    rack->setMidiChannel (slot, random.nextInt (17));
                    break;
                case 4:
                {
                    rack->setWindowSetting ("zoom", round);
                    juce::MemoryBlock saved;
                    rack->getStateInformation (saved);
                    CHECK (saved.getSize() > 0);
                    break;
                }
                case 5:
                {
                    // What the window reads to draw the rack, while the host may be loading.
                    long long seen = 0;
                    for (const auto& c : rack->getCables())
                        seen += c.toJack.length() + c.fromJack.length();
                    const juce::String input = inputs[random.nextInt (9)];
                    const int to = input.startsWith ("out") ? rackJacks : slot;
                    if (const auto c = rack->findCable (to, input))
                        seen += c->fromJack.length();
                    if (const auto l = rack->findStackLink (to, input))
                        seen += l->onJack.length();
                    seen += rack->instrumentType (slot).length() + rack->midiChannel (slot);
                    CHECK (seen >= 0);
                    break;
                }
                default:
                    CHECK ((int) rack->getWindowSettings().getProperty ("zoom", -1) <= round);
                    break;
            }
            messageCalls.fetch_add (1);

            // Every few rounds: run due timers (the rack's frees what the audio thread has left) and
            // note any new instruments.
            if (round % 4 == 0)
            {
                juce::Timer::callPendingTimersSynchronously();
                capture();
            }
        }
    }

    stop.store (true);
    audio.join();
    host.join();
    capture();

    std::printf ("  %d blocks played, %d host calls, %d message-thread calls, %d instruments seen\n", blocks.load(),
                 hostCalls.load(), messageCalls.load(), (int) held.size());
    CHECK (nonFinite.load() == 0);
    CHECK (blocks.load() > 50 && hostCalls.load() > 50 && messageCalls.load() > 50); // all three really ran

    // Play on for 100 ms (the audio thread's place, now that it has stopped), whatever the block size: the audio
    // side takes the newest contents once the old instruments have faded out. Then the rack's timer frees them.
    if (! prepared)
    {
        hostBlock = defaultBlock;
        prepare (*rack, defaultRate, hostBlock);
    }
    Channels after;
    process (*rack, hostBlock, 4 + (int) (0.1 * rack->getSampleRate()) / hostBlock, after);
    for (const auto& ch : after)
        CHECK (allFinite (ch));

    const auto inRack = [&rack] (const juce::ValueTree& tree)
    {
        for (int s = 0; s < numSlots; ++s)
            if (auto* p = rack->instrument (s); p != nullptr && p->getState().state == tree)
                return true;
        return false;
    };
    const auto leftOver = [&]
    {
        int alive = 0;
        for (const auto& tree : held)
            if (! inRack (tree) && tree.getReferenceCount() > 1)
                ++alive;
        return alive;
    };
    // Done as soon as all are freed; the limit is only for a real leak, so a busy PC does not fail this.
    for (int wait = 0; wait < 400 && leftOver() > 0; ++wait)
    {
        juce::Thread::sleep (50);
        juce::Timer::callPendingTimersSynchronously();
    }
    std::printf ("  instruments taken out and not yet freed: %d\n", leftOver());
    CHECK (leftOver() == 0);

    // A save and load afterwards: the loaded rack holds the same, and saves the same again.
    rack->releaseResources();
    juce::MemoryBlock saved, savedAgain;
    rack->getStateInformation (saved);
    auto loaded = makeRack();
    loaded->setStateInformation (saved.getData(), (int) saved.getSize());
    loaded->getStateInformation (savedAgain);
    for (int s = 0; s < numSlots; ++s)
    {
        CHECK (loaded->instrumentType (s) == rack->instrumentType (s));
        CHECK (loaded->midiChannel (s) == rack->midiChannel (s));
    }
    CHECK (loaded->getCables().size() == rack->getCables().size());
    for (size_t c = 0; c < std::min (loaded->getCables().size(), rack->getCables().size()); ++c)
    {
        const auto a = rack->getCables()[c], b = loaded->getCables()[c];
        CHECK (a.fromSlot == b.fromSlot && a.fromJack == b.fromJack && a.toSlot == b.toSlot && a.toJack == b.toJack);
    }
    CHECK (loaded->getWindowSettings().isEquivalentTo (rack->getWindowSettings()));
    const auto x1 = juce::AudioProcessor::getXmlFromBinary (saved.getData(), (int) saved.getSize());
    const auto x2 = juce::AudioProcessor::getXmlFromBinary (savedAgain.getData(), (int) savedAgain.getSize());
    CHECK (x1 != nullptr && x2 != nullptr && x1->isEquivalentTo (x2.get(), false));
}

void checkRealWindowOpensEveryInstrument()
{
    // Every instrument put in with the real window open, and with the window opened on it, then drawn.
    // One whose panel has no sockets (the LmDrum, the BMX) offers no jacks and takes no cable.
    for (const auto& type : omega::rack::instrumentTypes())
    {
        RackProcessor rack;
        rack.setCanSyncToHost (false);
        const auto closeWindow = [&rack] (std::unique_ptr<juce::AudioProcessorEditor>& window)
        {
            rack.editorBeingDeleted (window.get());
            window.reset();
        };
        std::unique_ptr<juce::AudioProcessorEditor> window (rack.createEditorAndMakeActive());
        rack.setInstrument (firstSlotFor (type.info->typeId), type.info->typeId);
        CHECK (window->createComponentSnapshot (window->getLocalBounds()).isValid());
        closeWindow (window);
        window.reset (rack.createEditorAndMakeActive());
        CHECK (window->createComponentSnapshot (window->getLocalBounds()).isValid());

        {
            const int slot = firstSlotFor (type.info->typeId);
            auto& instrument = *rack.instrument (slot);
            const RackCableModel model (rack);
            CHECK ((model.flatInput (slot, 0) >= 0) == instrument.hasSockets());
            CHECK ((model.flatOutput (slot, 0) >= 0) == instrument.hasSockets());
            const auto& bay = instrument.patchBay();
            int shown = 0;
            while (shown < bay.numOutputs() - 1 && bay.output (shown).hidden)
                ++shown;
            const juce::String from = bay.numOutputs() > 0 ? bay.output (shown).id : juce::String ("none"); // the BMX has no jacks at all
            CHECK (rack.addCable ({ slot, from, rackJacks, rack.rackJackLayout().input (0).id, juce::Colours::red })
                   == instrument.hasSockets());
        }
        closeWindow (window);
    }
}

void checkRealWindowCatchesUp()
{
    // The real rack window: once it has heard of a change it rebuilds (its cable model, then the
    // slots' panels, closing the old instrument's panel) and says it has caught up, so the instrument
    // taken out is freed. The message loop is run before looking, in case the window hears late.
    // Must run last (see runMessageLoopOnce).
    RackProcessor rack;
    rack.setCanSyncToHost (false);
    rack.setInstrument (0, "dfam");
    rack.setInstrument (1, "mother32");
    CHECK (rack.addCable ({ 0, "vcaEg", 1, "vco1VOct", juce::Colours::red }));
    std::unique_ptr<juce::AudioProcessorEditor> window (rack.createEditorAndMakeActive());
    CHECK (window != nullptr && rack.getActiveEditor() == window.get());

    // A project loaded on a host's own thread: a cable model hears of it here, once the loop runs.
    auto other = makeRack ({ "dfam" });
    auto& dfam = *other->instrument (0);
    omega::ui::ParameterCableModel model (dfam, dfam.patchBay(), "cable.");
    juce::MemoryBlock project;
    model.setColour (0, juce::Colours::blue);
    dfam.getStateInformation (project);
    model.setColour (0, juce::Colours::red);
    const auto messageThread = std::this_thread::get_id();
    int announcedHere = 0;
    std::atomic<int> announcedElsewhere { 0 };
    model.onAppearanceChanged = [&] { if (std::this_thread::get_id() == messageThread) ++announcedHere; else ++announcedElsewhere; };
    std::thread ([&] { dfam.setStateInformation (project.getData(), (int) project.getSize()); }).join();
    CHECK (announcedHere == 0);

    juce::ValueTree held = rack.instrument (0)->getState().state, heldLoad = rack.instrument (1)->getState().state;
    rack.setInstrument (0, "mother32");
    juce::MemoryBlock saved;
    makeRack ({ "dfam", "subharmonicon" })->getStateInformation (saved);
    rack.setStateInformation (saved.getData(), (int) saved.getSize());
    runMessageLoopOnce (1000);
    CHECK (announcedHere > 0 && announcedElsewhere == 0);
    std::printf ("  instruments taken out with the window open: %d and %d reference(s) left\n", held.getReferenceCount(),
                 heldLoad.getReferenceCount());
    CHECK (held.getReferenceCount() == 1);
    CHECK (heldLoad.getReferenceCount() == 1);
    CHECK (rack.instrumentType (1) == "subharmonicon");

    rack.editorBeingDeleted (window.get());
    window.reset();
}
// Every attribute in a saved state, with the element it is in.
void collectAttributes (juce::XmlElement& e, std::vector<std::pair<juce::XmlElement*, juce::String>>& all)
{
    for (int i = 0; i < e.getNumAttributes(); ++i)
        all.push_back ({ &e, e.getAttributeName (i) });
    for (auto* child : e.getChildIterator())
        collectAttributes (*child, all);
}

// A factory sound that brings no patterns of its own leaves the player's alone, on every instrument that keeps some.
void checkSoundsLeavePatternsAlone()
{
    int keepers = 0;
    for (const auto& type : omega::rack::instrumentTypes())
    {
        auto p = type.create();
        prepare (*p, defaultRate, defaultBlock);
        const auto own = p->playersOwn();
        if (own.isEmpty())
            continue;
        ++keepers;
        const auto kept = [&]
        {
            const auto state = p->stateAsXml();
            juce::String text;
            for (const auto& name : own)
            {
                text << state->getStringAttribute (name);
                if (const auto* child = state->getChildByName (name))
                    text << child->toString();
            }
            return text;
        };
        const auto fresh = kept();
        Channels out;
        process (*p, defaultBlock, 4, out);
        if (kept() != fresh)
            std::printf ("  %s starts with other patterns than it says\n", type.info->typeId);
        CHECK (fresh.isNotEmpty() && kept() == fresh);

        // One of them changed: the first pattern gone, or one of its numbers another.
        bool changed = false;
        for (int at = 4; at < 400 && ! changed; ++at)
        {
            auto state = p->stateAsXml();
            for (const auto& name : own)
                if (auto* child = state->getChildByName (name))
                {
                    if (child->getFirstChildElement() != nullptr)
                        child->removeChildElement (child->getFirstChildElement(), true);
                    else if (const int n = at - 4; n < child->getNumAttributes()) // nothing in it yet: one of its settings
                        child->setAttribute (child->getAttributeName (n), child->getAttributeValue (n) == "1" ? 0 : 1);
                }
                else if (juce::MemoryBlock data; data.fromBase64Encoding (state->getStringAttribute (name)) && at < (int) data.getSize())
                {
                    data[at] = data[at] == 1 ? 0 : 1;
                    state->setAttribute (name, data.toBase64Encoding());
                }
            p->restoreStateFromXml (*state);
            changed = kept() != fresh;
        }
        const auto mine = kept();
        CHECK (changed);
        for (int i = 0; i < std::min (3, p->getFactoryPresetNames().size()); ++i)
            p->getPresets().loadFactory (i);
        if (kept() != mine)
            std::printf ("  a sound changed the patterns of %s\n", type.info->typeId);
        CHECK (kept() == mine);
        p->getPresets().loadInit();
        CHECK (kept() == fresh);
    }
    CHECK (keepers >= 13);
}

void checkDamagedSavesDoNoHarm()
{
    // A save with numbers out of reach, words for numbers, and parts missing or twice: it loads, plays on without a bad
    // sample or a roar, and saves again.
    static const char* const bad[] = { "-1", "0", "17", "99999", "-2147483648", "2147483647", "99999999999999999999", "1e30", "-1e30", "nan", "inf", "x", "", ":", "0:", "ffff" };
    juce::Random random (11);
    for (const auto& type : omega::rack::instrumentTypes())
    {
        auto p = type.create();
        prepare (*p, defaultRate, defaultBlock);
        p->getPresets().loadFactory (0);
        Channels out;
        process (*p, defaultBlock, 4, out);
        const auto sound = p->stateAsXml();
        const int before = failures;
        for (int round = 0; round < 40; ++round)
        {
            juce::XmlElement damaged (*sound);
            juce::String done;
            for (int n = 1 + random.nextInt (6); n > 0; --n)
            {
                std::vector<std::pair<juce::XmlElement*, juce::String>> all;
                collectAttributes (damaged, all);
                const auto& [element, name] = all[(size_t) random.nextInt ((int) all.size())];
                if (const int kind = random.nextInt (8); kind == 0 && element != &damaged)
                {
                    done << " without " << element->getTagName();
                    damaged.findParentElementOf (element)->removeChildElement (element, true);
                }
                else if (kind == 1 && element != &damaged)
                {
                    done << " twice " << element->getTagName();
                    damaged.findParentElementOf (element)->addChildElement (new juce::XmlElement (*element));
                }
                else // one number of the value, or all of it
                {
                    auto words = juce::StringArray::fromTokens (element->getStringAttribute (name), " ", {});
                    const juce::String value (bad[random.nextInt (std::size (bad))]);
                    if (words.isEmpty())
                        words.add ({});
                    words.set (random.nextInt (words.size()), value);
                    element->setAttribute (name, words.joinIntoString (" "));
                    done << " " << element->getTagName() << "." << name << "=" << value;
                }
            }
            juce::MemoryBlock data, saved;
            juce::AudioProcessor::copyXmlToBinary (damaged, data);
            p->setStateInformation (data.getData(), (int) data.getSize());
            if (auto* run = p->getState().getParameter ("run"))
                run->setValueNotifyingHost (1.0f);
            process (*p, defaultBlock, 40, out, [] (int block, juce::MidiBuffer& m) { if (block == 1) m.addEvent (juce::MidiMessage::noteOn (1, 48, 1.0f), 3); });
            bool fine = true;
            for (const auto& channel : out)
                fine = fine && allFinite (channel) && peak (channel) < 8.0f;
            for (auto* parameter : p->getParameters())
                fine = fine && parameter->getValue() >= 0.0f && parameter->getValue() <= 1.0f;
            p->getStateInformation (saved);
            CHECK (fine && saved.getSize() > 0);
            if (! fine)
                std::printf ("  %s:%s\n", type.info->typeId, done.toRawUTF8());
        }
        if (failures > before)
            std::printf ("  %s: %d of 40\n", type.info->typeId, failures - before);
    }
}

} // namespace

// A host at 120 beats a minute, playing.
struct Song : juce::AudioPlayHead
{
    double ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (120.0);
        p.setIsPlaying (true);
        return p;
    }
};

// Not a test: how much of one processor core a full rack takes, each instrument playing in all eight slots.
//   omega-rack-tests cpu        (a Release build; Debug is many times slower)
void printCpuLoad()
{
    for (const auto& instrument : omega::rack::instrumentTypes())
    {
        const char* type = instrument.info->typeId;
        auto rack = makeRack ({ type, type, type, type, type, type, type, type });
        prepare (*rack, 48000.0, 256);
        const auto notes = [] (int block, juce::MidiBuffer& midi)
        {
            if (block % 24 == 0)
                for (int channel = 1; channel <= numChannels; ++channel)
                    midi.addEvent (juce::MidiMessage::noteOn (channel, 36 + block / 24 % 12, (juce::uint8) 100), 0);
        };
        Channels out;
        Song song; // the instruments' own patterns play too
        rack->setPlayHead (&song);
        const auto start = std::chrono::steady_clock::now();
        process (*rack, 256, 938, out, [&] (int block, juce::MidiBuffer& midi) // five seconds
        {
            song.ppq = block * 256 / 24000.0;
            notes (block, midi);
        });
        const double took = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();
        std::printf ("8 x %-14s %5.1f %% of one core\n", type, 100.0 * took / (938 * 256 / 48000.0));
        rack->setPlayHead (nullptr);
    }
}

// How loud a preset is, played for six seconds; volume under 0 leaves its own. In LUFS (at 48 kHz only), and as plain power
// in dB, leaving out what is too high to hear: all of it, and what lies above 4 kHz.
struct Loudness { double lufs; float peak, volume; double whole, high; };

Loudness measure (const omega::rack::InstrumentType& type, int preset, float volume = -1.0f, double rate = 48000.0, bool own = false) // own: its own tune, and no notes sent
{
    Song song;
    auto p = type.create();
    p->getPresets().loadFactory (preset);
    auto* knob = p->getState().getParameter ("volume");
    if (knob == nullptr)
        knob = p->getState().getParameter ("output");
    if (knob == nullptr) // one for each of its channels, which keep their balance
    {
        knob = p->getState().getParameter ("ch.1.output");
        if (volume >= 0.0f)
        {
            auto* other = p->getState().getParameter ("ch.2.output");
            other->setValueNotifyingHost (std::min (1.0f, other->getValue() * volume / knob->getValue()));
        }
    }
    if (volume >= 0.0f)
        knob->setValueNotifyingHost (volume);
    p->setCanSyncToHost (true);
    p->setPlayHead (&song);
    const int block = (int) (rate / 100.0);
    prepare (*p, rate, block);
    // Instruments that wait for notes get them; a drum machine's own pattern is its sound.
    const bool notes = dynamic_cast<omega::DrumMachineProcessor*> (p.get()) == nullptr && dynamic_cast<omega::RhythmBoxProcessor*> (p.get()) == nullptr && ! own;
    if (own)
        p->startSequencer();
    omega::test::LoudnessMeter meter;
    juce::IIRFilter above[2], below[2][3];
    for (auto& f : above)
        f.setCoefficients (juce::IIRCoefficients::makeHighPass (rate, 4000.0));
    for (auto& side : below)
        for (auto& f : side)
            f.setCoefficients (juce::IIRCoefficients::makeLowPass (rate, 11000.0));
    const auto heard = [&below] (int side, float v)
    {
        for (auto& f : below[side])
            v = f.processSingleSampleRaw (v);
        return v;
    };
    double whole = 0.0, high = 0.0;
    float highest = 0.0f;
    for (int b = 0; b < 600; ++b)
    {
        Channels out;
        process (*p, block, 1, out, [b, notes] (int, juce::MidiBuffer& midi) { if (notes && b % 50 == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 36 + b / 50 % 8 * 2, 1.0f), 0); });
        const auto& left = out[0];
        const auto& right = out.size() > 1 ? out[1] : out[0];
        for (size_t n = 0; n < left.size(); ++n)
        {
            meter.add (left[n], right[n]);
            const float leftHeard = heard (0, left[n]), rightHeard = heard (1, right[n]);
            const double l = above[0].processSingleSampleRaw (leftHeard), r = above[1].processSingleSampleRaw (rightHeard);
            whole += (double) leftHeard * leftHeard + (double) rightHeard * rightHeard;
            high += l * l + r * r;
        }
        highest = std::max ({ highest, peak (left), peak (right) });
        song.ppq += 0.02;
    }
    const auto inDb = [rate] (double sum) { return 10.0 * std::log10 (sum / rate + 1.0e-12); };
    return { meter.lufs(), highest, knob->getValue(), inDb (whole), inDb (high) };
}

// omega-rack-tests rates <type>: every factory preset is as loud, and as bright, at a host's lowest rate as at a high one
// (the engines run at twice the host's: 88.2 and 192 kHz).
void checkRates (const char* wanted)
{
    for (const auto& type : omega::rack::instrumentTypes())
    {
        if (std::strcmp (type.info->typeId, wanted) != 0)
            continue;
        const auto names = type.create()->getPresets().factoryNames();
        CHECK (names.size() > 0);
        for (int i = 0; i < names.size(); ++i)
        {
            const auto low = measure (type, i, -1.0f, 44100.0), high = measure (type, i, -1.0f, 96000.0);
            const double whole = high.whole - low.whole, top = high.high - low.high;
            // Noise and chance give a few hits a decibel or two; noise spread thinner by the rate is 3.4. Little up there says nothing.
            const bool right = std::fabs (whole) < 2.0 && (std::fabs (top) < 3.5 || std::max (low.high - low.whole, high.high - high.whole) < -25.0);
            std::printf ("%-14s %-30s %+5.1f dB, above 4 kHz %+5.1f dB (%.0f under the whole)%s\n", wanted, names[i].toRawUTF8(), whole, top, low.whole - low.high, right ? "" : "  WRONG");
            CHECK (right);
        }
    }
}

// omega-rack-tests levels <type> [tune]: every factory preset of one instrument is as loud as the family's, -20 LUFS within
// 2, or if it is all short hits and silence, as loud as its peaks allow; and none goes over full scale. With "tune", what
// VOLUME would do that.
void checkLevels (const char* wanted, bool tune)
{
    constexpr double target = -20.0;
    for (const auto& type : omega::rack::instrumentTypes())
    {
        if (std::strcmp (type.info->typeId, wanted) != 0)
            continue;
        const auto names = type.create()->getPresets().factoryNames();
        CHECK (names.size() > 0);
        // These play accents far above a note sent to them: their own tune is what must be as loud, and clean.
        const bool own = std::strcmp (wanted, "mc202") == 0 || std::strcmp (wanted, "drumtraks") == 0 || std::strcmp (wanted, "sp12") == 0;
        for (int i = 0; i < names.size(); ++i)
        {
            // Otherwise whichever is louder, notes sent or what it plays by itself.
            const auto louder = [&type, i, own] (float volume)
            {
                const auto tune = measure (type, i, volume, 48000.0, true);
                if (own)
                    return tune;
                const auto sent = measure (type, i, volume);
                return sent.lufs > tune.lufs ? sent : tune;
            };
            auto l = louder (-1.0f);
            for (int go = 0; tune && go < 5 && std::fabs (l.lufs - target) > 0.3; ++go)
            {
                double by = std::pow (10.0, (target - l.lufs) / 20.0);
                if (by > 1.0)
                    by = std::min (by, std::max (1.0, 0.85 / (double) l.peak));
                l = louder (std::min (1.0f, l.volume * (float) std::pow (by, 0.6))); // a step short: some VOLUME knobs do more than their share
            }
            const bool right = std::fabs (l.lufs - target) < 2.0 || (l.lufs < target && l.peak > 0.7f);
            std::printf ("%-14s %-30s %6.1f LUFS  peak %.2f  VOLUME %.2f%s\n", wanted, names[i].toRawUTF8(), l.lufs, (double) l.peak, (double) l.volume, right ? "" : "  WRONG");
            CHECK (right && l.peak <= (own ? 0.75f : 1.0f));
        }
    }
}

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);   // each line out at once, so a hang shows where it stopped
    juce::ScopedJuceInitialiser_GUI juceRuntime; // processors, parameter trees and the rack's timer need JUCE up

    if (argc > 1 && std::strcmp (argv[1], "cpu") == 0)
    {
        printCpuLoad();
        return 0;
    }
    if (argc > 2 && std::strcmp (argv[1], "levels") == 0)
    {
        checkLevels (argv[2], argc > 3);
        return failures == 0 ? 0 : 1;
    }
    if (argc > 2 && std::strcmp (argv[1], "rates") == 0)
    {
        checkRates (argv[2]);
        return failures == 0 ? 0 : 1;
    }

    const std::pair<const char*, void (*)()> tests[] = {
        { "slots sound on their own outputs", checkSlotsSoundOnTheirOwnOutputs },
        { "mixer", checkMixer },
        { "block sizes", checkBlockSizes },
        { "aux bus layouts: mono, stereo and off", checkAuxBusLayouts },
        { "own outputs are after the fader", checkOwnOutputsAreAfterTheFader },
        { "OWN OUT switches with a crossfade", checkOwnOutSwitchCrossfades },
        { "a stereo channel in the mixer", checkStereoChannelsKeepTheirSides },
        { "each effect's return arrives, sleeps and wakes", checkReturnsArriveSleepAndWake },
        { "a channel on its own output still feeds the effects", checkOwnOutStillFeedsTheEffects },
        { "effects changed while playing, in small blocks", checkEffectChangesInSmallBlocks },
        { "insert effects on channels and the master", checkInserts },
        { "a project from before the effects", checkEffectsOffIsTheOldRack },
        { "the mixer page's controls lie clear of each other", checkMixerPageLayout },
        { "cables refused", checkCablesRefused },
        { "a cable changes only its destination", checkCableChangesOnlyItsDestination },
        { "a rack cable unplugs the input's own cable", checkCableUnplugsOwnCable },
        { "cables stacked in one input add", checkStackedCablesAdd },
        { "feedback stays finite", checkFeedbackStaysFinite },
        { "DFAM clocks the Mother-32", checkDfamClocksMother32 },
        { "the 1601 and the BQ-10 play synths by cable", checkSequencersPlaySynthsByCable },
        { "every sequencer plays what has none", checkSequencersPlayWhatHasNone },
        { "a slot's channel is its instrument's first", checkASlotsChannelIsItsInstrumentsFirst },
        { "sequencers take no channel", checkSequencersTakeNoChannel },
        { "sequencer slots are saved", checkSequencerSlotsAreSaved },
        { "OUT jacks", checkOutJacks },
        { "MIDI by channel", checkMidiByChannel },
        { "MIDI clock reaches every slot", checkMidiClockReachesEverySlot },
        { "save and load render identically", checkSaveLoadRendersIdentically },
        { "the play state is the DAW's, first quarter", checkPlayStateIsTheDaws<0> },
        { "the play state is the DAW's, second quarter", checkPlayStateIsTheDaws<1> },
        { "the play state is the DAW's, third quarter", checkPlayStateIsTheDaws<2> },
        { "the play state is the DAW's, last quarter", checkPlayStateIsTheDaws<3> },
        { "the rack leads its devices", checkRackLeadsItsDevices },
        { "instrument state round trip", checkInstrumentStateRoundTrip },
        { "slot changes while playing", checkSlotChangesWhilePlaying },
        { "swaps and preset loads while playing do not click", checkSwapsAndLoadsWhilePlayingDoNotClick },
        { "bypass fades and lets held notes go", checkBypassFadesAndLetsGo },
        { "a save loaded and saved again is identical", checkSavingTwiceIsIdentical },
        { "a factory sound leaves the patterns alone", checkSoundsLeavePatternsAlone },
        { "a damaged save does no harm", checkDamagedSavesDoNoHarm },
        { "a host giving fewer channels than outputs", checkFewerChannelsThanOutputs },
        { "all notes off reaches the instruments", checkAllNotesOffReachesTheInstruments },
        { "second sample rate", checkSecondSampleRate },
        { "cable layer: numbering", checkCableModelNumbering },
        { "cable layer: one choice encoding", checkCableModelChoiceEncoding },
        { "cable layer: each cable in its store", checkCableModelStores },
        { "cable layer: links, order and colour", checkCableModelLinksAndLooks },
        { "cable layer: save and restore", checkCableModelSaveRestore },
        { "cable layer: what refresh announces", checkCableModelAnnouncements },
        { "a slot change drops its stack links and cables", checkSetInstrumentDropsItsLinks },
        { "an instrument taken out waits for the window", checkRetiredWaitsForTheWindow },
        { "a stack link leaves with its cable", checkStackLinkLeavesWithItsCable },
        { "a load during a window rebuild waits for the next", checkLoadDuringRebuildWaits },
        { "the window reads while a host loads", checkWindowReadsWhileHostLoads },
        { "three threads at once", checkThreeThreadsAtOnce },
        { "each instrument plays a host block bigger than prepared", checkInstrumentsPlayBigHostBlocks },
        { "a preset load while a host saves does not deadlock", checkPresetLoadWhileHostSaves },
        { "a host's save thread does not redraw cables", checkSaveThreadDoesNotRedrawCables },
        { "cable looks edited while a host saves and loads", checkCableLooksWhileHostSavesAndLoads },
        { "on/off parameters hold exactly 0 or 1", checkTogglesHoldExactValues },
        { "every control's text reads back as itself", checkTextsReadBackAsThemselves },
        { "cables only join an output to an input, and stack there", checkCablesOnlyJoinOutputsToInputs },
        { "the real rack window opens every instrument", checkRealWindowOpensEveryInstrument },
        { "the real rack window catches up", checkRealWindowCatchesUp },
    };
    // "part 2 3": every third test from the second, still in this order, so three run side by side. No arguments: all.
    const bool inParts = argc > 3 && std::strcmp (argv[1], "part") == 0;
    const int parts = inParts ? std::max (1, std::atoi (argv[3])) : 1, part = inParts ? std::atoi (argv[2]) : 1;
    if (part < 1 || part > parts)
        return 2;
    int index = 0;
    for (const auto& [name, test] : tests)
    {
        if (index++ % parts != part - 1)
            continue;
        std::printf ("%s\n", name);
        const int before = failures;
        test();
        if (failures > before)
            std::printf ("  ^ %d failure(s)\n", failures - before);
    }

    std::printf ("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
