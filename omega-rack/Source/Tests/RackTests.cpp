// Omega Rack's engine, driven offline through processBlock as a host would, with no window.
//
// What it checks (docs/rack/design.md, "Behaviour", and stage R2's "done when"):
//   - instruments in slots sound, each slot on its own aux output, the main out is the mixer;
//   - cables between instruments: refused when a jack does not exist (or is hidden, or the slot is
//     empty), change the sound of the instrument they land on and of nothing else, unplug that
//     input's own cable, replace an earlier rack cable in the same input; a feedback loop between two
//     slots stays finite; a DFAM trigger clocks the Mother-32's sequencer;
//   - the rack's OUT jacks: a cable into OUT n replaces slot n's output on aux n (it is not added);
//   - MIDI: a channel message reaches only the slots listening on its channel (or on All); MIDI
//     clock reaches every slot;
//   - save and load: slots, MIDI channels, cables, mixer and each instrument's whole state come back,
//     and the loaded rack renders bit-identical samples;
//   - slot changes while playing don't crash, and the instrument taken out is freed once the audio
//     thread has moved on;
//   - a second sample rate, and a block size of 1 or bigger than prepared.
//
// Every render is deterministic: HOST SYNC off on the rack (prepareToPlay hands the rack's setting to
// every slot), fixed rate and block size, no wall clock. Exit code 0 = all passed, 1 = a check failed.

#include "Plugin/RackProcessor.h"

#include "Plugin/DfamProcessor.h"
#include "Plugin/Mother32Processor.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

namespace
{
using omega::rack::RackCable;
using omega::rack::RackProcessor;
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

// A rack with no host: HOST SYNC off so every sequencer runs from its own clock, every bus on so
// the aux outputs can be read.
std::unique_ptr<RackProcessor> makeRack (std::initializer_list<const char*> types = {})
{
    auto rack = std::make_unique<RackProcessor>();
    rack->setCanSyncToHost (false);
    rack->enableAllBuses();
    int slot = 0;
    for (const auto* type : types)
        rack->setInstrument (slot++, type);
    return rack;
}

// Every output channel of a render, one vector per channel.
using Channels = std::vector<std::vector<float>>;

// MIDI to add to one block: (block index, buffer to fill).
using MidiSource = std::function<void (int, juce::MidiBuffer&)>;

void prepare (RackProcessor& rack, double rate, int block)
{
    rack.setRateAndBufferSizeDetails (rate, block);
    rack.prepareToPlay (rate, block);
}

// Run numBlocks blocks through a rack already prepared, appending to out.
void process (RackProcessor& rack, int block, int numBlocks, Channels& out, const MidiSource& midi = {})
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

// ---------------------------------------------------------------- Slots and outputs

void checkSlotsSoundOnTheirOwnOutputs()
{
    auto rack = makeRack ({ "dfam", "mother32" });
    CHECK (rack->getTotalNumOutputChannels() == 2 + 2 * numSlots);
    CHECK (rack->instrumentType (0) == "dfam" && rack->instrumentType (1) == "mother32" && rack->instrument (2) == nullptr);
    CHECK (rack->getCables().empty());
    const auto out = render (*rack);

    for (const auto& ch : out)
        CHECK (allFinite (ch));
    std::printf ("  main peak %.3f, OUT 1 %.3f, OUT 2 %.3f\n", (double) peak (out[mainLeft]),
                 (double) peak (out[auxChannel (1)]), (double) peak (out[auxChannel (2)]));
    CHECK (peak (out[mainLeft]) > silenceThreshold);
    CHECK (peak (out[auxChannel (1)]) > silenceThreshold);
    CHECK (peak (out[auxChannel (2)]) > silenceThreshold);
    // Empty slots are silent on their aux outputs; each aux carries the mono signal on both sides.
    for (int n = 3; n <= numSlots; ++n)
        CHECK (peak (out[(size_t) auxChannel (n)]) == 0.0f);
    for (int n = 1; n <= numSlots; ++n)
        CHECK (maxDifference (out[(size_t) auxChannel (n)], out[(size_t) auxChannel (n) + 1]) == 0.0f);

    // Each aux output is that slot alone: the same instrument alone in the same slot renders the same.
    auto dfamOnly = makeRack ({ "dfam" });
    auto m32Only = makeRack();
    m32Only->setInstrument (1, "mother32");
    CHECK (maxDifference (out[auxChannel (1)], render (*dfamOnly)[auxChannel (1)]) == 0.0f);
    CHECK (maxDifference (out[auxChannel (2)], render (*m32Only)[auxChannel (2)]) == 0.0f);

    // The same render twice from a fresh rack: the comparisons in this file mean something.
    auto again = makeRack ({ "dfam", "mother32" });
    CHECK (maxDifference (out[mainLeft], render (*again)[mainLeft]) == 0.0f);
}

void checkMixer()
{
    // At default settings (0 dB, centre, master 0 dB) each side of the main out is the sum of the OUTs.
    auto rack = makeRack ({ "dfam", "mother32" });
    auto out = render (*rack);
    std::vector<float> sum (out[mainLeft].size());
    for (size_t i = 0; i < sum.size(); ++i)
        sum[i] = out[auxChannel (1)][i] + out[auxChannel (2)][i];
    CHECK (maxDifference (out[mainLeft], sum) < 1.0e-5f);
    CHECK (maxDifference (out[mainRight], sum) < 1.0e-5f);

    // Each render below plays on from where the last stopped, so it is compared with its own aux outputs.
    // Mute channel 1: the main out is channel 2 alone; the aux outputs are before the mixer, so still sound.
    setParameter (*rack, "mix.1.mute", 1.0f);
    auto muted = render (*rack);
    CHECK (maxDifference (muted[mainLeft], muted[auxChannel (2)]) < 1.0e-5f);
    CHECK (peak (muted[auxChannel (1)]) > silenceThreshold);

    // Solo channel 1 (still muted) and 2: a muted channel stays out even when soloed.
    setParameter (*rack, "mix.1.solo", 1.0f);
    setParameter (*rack, "mix.2.solo", 1.0f);
    auto mutedSolo = render (*rack);
    CHECK (maxDifference (mutedSolo[mainLeft], mutedSolo[auxChannel (2)]) < 1.0e-5f);

    // Solo channel 1 only, unmuted: channel 2 drops out.
    setParameter (*rack, "mix.1.mute", 0.0f);
    setParameter (*rack, "mix.2.solo", 0.0f);
    auto solo = render (*rack);
    CHECK (maxDifference (solo[mainLeft], solo[auxChannel (1)]) < 1.0e-5f);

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
}

// ---------------------------------------------------------------- Cables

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
    const auto plain = render (*plainRack);

    // DFAM's VCA envelope into the Mother-32's pitch (at default knobs EXT AUDIO and GATE are inaudible
    // on the Mother-32, so a pitch input it is).
    auto rack = makeRack ({ "dfam", "mother32" });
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
    CHECK (maxDifference (plain[mainLeft], render (*pulled)[mainLeft]) == 0.0f);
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
        auto& m32 = *rack->instrument (1);
        setParameter (m32, "tempo", 0.0f);                // 40 BPM, 2.7 steps a second
        setPlainValue (*rack->instrument (0), "tempo", 10.0f); // DFAM: 10 steps a second
        setParameter (m32, "tempoInput", 1.0f); // Clock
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

void checkOutJacks()
{
    // DFAM's VCO 1 into OUT 2: aux 2 carries it in place of slot 2's own output, not added to it, so
    // it is the same whether slot 2 holds a Mother-32 or nothing.
    auto withM32 = makeRack ({ "dfam", "mother32" });
    auto withEmpty = makeRack ({ "dfam" });
    for (auto* rack : { withM32.get(), withEmpty.get() })
        CHECK (rack->addCable ({ 0, "vco1", rackJacks, "out2", {} }));
    const auto a = render (*withM32), b = render (*withEmpty);
    CHECK (peak (a[auxChannel (2)]) > silenceThreshold);
    CHECK (maxDifference (a[auxChannel (2)], b[auxChannel (2)]) == 0.0f);
    CHECK (maxDifference (a[mainLeft], b[mainLeft]) < 1.0e-5f); // and on mixer channel 2
    CHECK (maxDifference (a[auxChannel (1)], b[auxChannel (1)]) == 0.0f);

    // OUT 2 differs from the Mother-32's own output.
    auto plain = makeRack ({ "dfam", "mother32" });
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
    CHECK (peak (render (*withM32)[mainLeft]) == 0.0f);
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

    auto quiet = makeRack ({ "mother32", "mother32" });
    CHECK (quiet->midiChannel (0) == 1 && quiet->midiChannel (1) == 2);
    const auto reference = render (*quiet);
    CHECK (maxDifference (reference[auxChannel (1)], reference[auxChannel (2)]) == 0.0f);

    auto onTwo = makeRack ({ "mother32", "mother32" });
    const auto two = render (*onTwo, 3.0, noteOn (2));
    CHECK (maxDifference (two[auxChannel (1)], reference[auxChannel (1)]) == 0.0f);
    CHECK (maxDifference (two[auxChannel (2)], reference[auxChannel (2)]) > 0.01f);

    // Slot 1 on All: both hear channel 2, and play it the same.
    auto all = makeRack ({ "mother32", "mother32" });
    all->setMidiChannel (0, RackProcessor::midiAllChannels);
    const auto both = render (*all, 3.0, noteOn (2));
    CHECK (maxDifference (both[auxChannel (1)], reference[auxChannel (1)]) > 0.01f);
    CHECK (maxDifference (both[auxChannel (1)], both[auxChannel (2)]) == 0.0f);

    // Channel 5: nobody listens.
    auto onFive = makeRack ({ "mother32", "mother32" });
    const auto five = render (*onFive, 3.0, noteOn (5));
    CHECK (maxDifference (five[mainLeft], reference[mainLeft]) == 0.0f);

    // SysEx carries no channel either, but it is no clock: no slot is handed it, nothing changes.
    auto sysex = makeRack ({ "mother32", "mother32" });
    const juce::uint8 bytes[] = { 0x7d, 0x01, 0x02, 0x03 };
    const auto withSysex = render (*sysex, 3.0, [&bytes] (int block, juce::MidiBuffer& m)
    {
        if (block == 20)
            m.addEvent (juce::MidiMessage::createSysExMessage (bytes, (int) sizeof (bytes)), 100);
    });
    CHECK (maxDifference (withSysex[mainLeft], reference[mainLeft]) == 0.0f);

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
    for (const auto* id : { "mix.2.level", "mix.1.pan" })
        CHECK (std::abs (loaded->getState().getParameter (id)->getValue() - rack->getState().getParameter (id)->getValue()) < 1.0e-6f);

    // Both restarted from the same state: the same samples.
    rack->setStateInformation (saved.getData(), (int) saved.getSize());
    const auto a = render (*rack), b = render (*loaded);
    CHECK (peak (a[mainLeft]) > silenceThreshold);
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
// here, give its timer up to two seconds, calling due timers by hand, until only `held` is left.
void waitForRackTimer (const juce::ValueTree& held)
{
    for (int wait = 0; wait < 40 && held.getReferenceCount() > 1; ++wait)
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
        rack->setInstrument (round % 2, types[round % 6]);
        rack->addCable ({ 0, "vca", 1, "extAudio", {} }); // may be refused: depends on what is in the slots
        process (*rack, defaultBlock, 3, out);
    }
    for (const auto& ch : out)
        CHECK (allFinite (ch));

    Channels after;
    rack->setInstrument (0, "dfam");
    process (*rack, defaultBlock, 100, after);
    CHECK (peak (after[auxChannel (1)]) > silenceThreshold);

    // The instrument taken out is freed once the audio thread has moved past it. Seen from outside
    // through its parameter tree: this test holds one reference; while the instrument lives it holds
    // another.
    juce::ValueTree held = rack->instrument (0)->getState().state;
    CHECK (held.getReferenceCount() > 1);
    rack->setInstrument (0, "mother32");
    process (*rack, defaultBlock, 1, after); // the audio thread takes the new contents
    // Freed by the rack's own timer, within a second, with nothing else happening.
    waitForRackTimer (held);
    std::printf ("  taken-out instrument: %d reference(s) left after playing on\n", held.getReferenceCount());
    CHECK (held.getReferenceCount() == 1);

    // With playback stopped, the instrument taken out goes at once.
    rack->releaseResources();
    juce::ValueTree heldStopped = rack->instrument (0)->getState().state;
    rack->setInstrument (0, "dfam");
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
    const double reference = pitch (render (*at48, 3.0, holdNote, 48000.0, 512), 48000.0);

    // The same rack prepared again at 96 kHz and 44.1 kHz, with another block size.
    const double at96 = pitch (render (*at48, 3.0, holdNote, 96000.0, 480), 96000.0);
    const double at44 = pitch (render (*at48, 3.0, holdNote, 44100.0, 300), 44100.0);

    // An instrument put in while the rack is already prepared at 96 kHz.
    auto late = makeRack();
    prepare (*late, 96000.0, 480);
    late->setInstrument (0, "mother32");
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
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceRuntime; // processors, parameter trees and the rack's timer need JUCE up

    const std::pair<const char*, void (*)()> tests[] = {
        { "slots sound on their own outputs", checkSlotsSoundOnTheirOwnOutputs },
        { "mixer", checkMixer },
        { "block sizes", checkBlockSizes },
        { "cables refused", checkCablesRefused },
        { "a cable changes only its destination", checkCableChangesOnlyItsDestination },
        { "a rack cable unplugs the input's own cable", checkCableUnplugsOwnCable },
        { "feedback stays finite", checkFeedbackStaysFinite },
        { "DFAM clocks the Mother-32", checkDfamClocksMother32 },
        { "OUT jacks", checkOutJacks },
        { "MIDI by channel", checkMidiByChannel },
        { "MIDI clock reaches every slot", checkMidiClockReachesEverySlot },
        { "save and load render identically", checkSaveLoadRendersIdentically },
        { "instrument state round trip", checkInstrumentStateRoundTrip },
        { "slot changes while playing", checkSlotChangesWhilePlaying },
        { "second sample rate", checkSecondSampleRate },
    };
    for (const auto& [name, test] : tests)
    {
        std::printf ("%s\n", name);
        const int before = failures;
        test();
        if (failures > before)
            std::printf ("  ^ %d failure(s)\n", failures - before);
    }

    std::printf ("%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
