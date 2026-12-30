#include "Plugin/RackProcessor.h"
#include <Plugin/ToggleParameter.h>
#include "Plugin/InstrumentRegistry.h"
#include "UI/RackEditor.h"

#include <algorithm>

namespace omega::rack
{
namespace
{
const juce::Identifier stateType { "OmegaRack" };
const juce::Identifier slotsTag { "Slots" }, slotTag { "Slot" }, cablesTag { "Cables" }, cableTag { "Cable" },
    linksTag { "StackLinks" }, linkTag { "StackLink" };
const juce::Identifier stackSlotProperty { "stackSlot" }, stackJackProperty { "stackJack" }, orderProperty { "order" };
const juce::Identifier indexProperty { "index" }, typeProperty { "type" }, midiProperty { "midi" };
const juce::Identifier fromSlotProperty { "fromSlot" }, fromJackProperty { "fromJack" },
    toSlotProperty { "toSlot" }, toJackProperty { "toJack" }, colourProperty { "colour" };

// How a saved rack names a slot: "s0" a sound source, "q0" a sequencer, "rack" the rack's own jacks. Never the slot's
// number here, which moves when numChannels is raised.
juce::String savedSlot (int slot)
{
    return slot == rackJacks ? juce::String ("rack") : isSequencerSlot (slot) ? "q" + juce::String (slot - numChannels) : "s" + juce::String (slot);
}

// The slot a saved name stands for, or -1. A rack saved while sequencers shared the eight slots has plain numbers, 8 for the
// rack's jacks: `places` says where each of those instruments went.
constexpr int numOldSlots = 8;
using OldPlaces = std::array<int, numOldSlots>;
int slotFromSaved (const juce::String& name, const OldPlaces& places)
{
    if (name == "rack")
        return rackJacks;
    const int n = name.retainCharacters ("0123456789").getIntValue();
    if (name.startsWithChar ('s'))
        return n < numChannels ? n : -1;
    if (name.startsWithChar ('q'))
        return n < numSequencerSlots ? numChannels + n : -1;
    return ! name.containsOnly ("0123456789") || name.isEmpty() ? -1 : n == numOldSlots ? rackJacks : n < numOldSlots ? places[(size_t) n] : -1;
}

// Where each instrument of an old saved rack goes: a sound source stays, a sequencer takes the next sequencer slot.
OldPlaces placesOfOldSlots (const juce::ValueTree& savedSlots)
{
    OldPlaces places {};
    for (int s = 0; s < numOldSlots; ++s)
        places[(size_t) s] = s;
    int next = numChannels;
    for (const auto& slot : savedSlots)
    {
        const auto name = slot.getProperty (indexProperty).toString();
        const auto* type = findInstrument (slot.getProperty (typeProperty).toString());
        if (type != nullptr && type->kind == InstrumentType::sequencers && name.length() == 1 && name[0] >= '0' && name[0] < '0' + numOldSlots)
            places[(size_t) name.getIntValue()] = next++;
    }
    return places;
}

bool fits (const InstrumentType& type, int slot) { return (type.kind == InstrumentType::sequencers) == isSequencerSlot (slot); }

int standardMidiChannel (int slot) { return slot % 16 + 1; }

juce::String slotParameter (int slot, const char* name) { return "mix." + juce::String (slot + 1) + "." + name; }

constexpr int numMacros = 16;

// The delay's divisions, fixed for good (a host keeps their numbers), and their length in quarter notes.
struct Division { const char* name; double beats; };
constexpr Division divisions[] = { { "1/32", 0.125 }, { "1/16T", 1.0 / 6.0 }, { "1/16", 0.25 }, { "1/8T", 1.0 / 3.0 }, { "1/16D", 0.375 },
                                   { "1/8", 0.5 }, { "1/4T", 2.0 / 3.0 }, { "1/8D", 0.75 }, { "1/4", 1.0 }, { "1/2T", 4.0 / 3.0 },
                                   { "1/4D", 1.5 }, { "1/2", 2.0 }, { "1/2D", 3.0 }, { "1/1", 4.0 } };
constexpr int standardDivision = 7;
constexpr float minDb = RackMixer::kSilentDb, maxDb = 6.0f;

juce::String dbText (float db, int) { return db <= minDb ? juce::String ("-inf dB") : juce::String (db, 1) + " dB"; }
float dbValue (const juce::String& text)
{
    return text.containsIgnoreCase ("inf") ? minDb : text.retainCharacters ("0123456789.-+").getFloatValue();
}
juce::String panText (float pan, int)
{
    const int percent = juce::roundToInt (pan * 100.0f);
    return percent == 0 ? juce::String ("C") : percent < 0 ? "L" + juce::String (-percent) : "R" + juce::String (percent);
}
// "L30", "R100", "C"; a plain number is a percentage, negative to the left.
float panValue (const juce::String& text)
{
    const auto t = text.trim().toUpperCase();
    const float number = t.retainCharacters ("0123456789.-+").getFloatValue() / 100.0f;
    if (t.startsWith ("L"))
        return -std::abs (number);
    if (t.startsWith ("R"))
        return std::abs (number);
    return t.startsWith ("C") ? 0.0f : number;
}

// A list that may grow: a whole number with room to spare and names for the ones there are, so that a type added later never
// shifts what a host has automated.
std::unique_ptr<juce::AudioParameterInt> typeParameter (const char* id, const char* name, juce::StringArray types, int standard)
{
    const auto text = [types] (int v, int) { return types[juce::jlimit (0, types.size() - 1, v)]; };
    const auto value = [types] (const juce::String& s)
    {
        const int i = types.indexOf (s.trim(), true);
        return i >= 0 ? i : juce::jlimit (0, 7, s.getIntValue());
    };
    return std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, 0, 7, standard,
                                                      juce::AudioParameterIntAttributes().withStringFromValueFunction (text).withValueFromStringFunction (value));
}
} // namespace

// ---------------------------------------------------------------- Construction

// The channels' inserts are 0 to 7, the master's 8 and 9: the start of their parameters' ids, and their name.
juce::String RackProcessor::insertPrefix (int i) { return i < numChannels ? slotParameter (i, "insert") : "master." + juce::String (i - numChannels + 1) + ".insert"; }
juce::String RackProcessor::insertName (int i)
{
    return i < numChannels ? "Channel " + juce::String (i + 1) + " Insert" : "Master Insert " + juce::String (i - numChannels + 1);
}

juce::AudioProcessorValueTreeState::ParameterLayout RackProcessor::createLayout()
{
    // A fixed list that never depends on what is in the slots: the host reads it once, at load.
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto level = [&layout] (const juce::String& id, const juce::String& name)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (minDb, maxDb, 0.1f, 2.5f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (dbText).withValueFromStringFunction (dbValue).withLabel ("dB")));
    };

    for (int s = 0; s < numChannels; ++s)
    {
        const auto n = juce::String (s + 1);
        level (slotParameter (s, "level"), "Channel " + n + " Level");
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { slotParameter (s, "pan"), 1 }, "Channel " + n + " Pan", juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (panText).withValueFromStringFunction (panValue)));
        layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { slotParameter (s, "mute"), 1 }, "Channel " + n + " Mute", false));
        layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { slotParameter (s, "solo"), 1 }, "Channel " + n + " Solo", false));
        layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { slotParameter (s, "ownOut"), 1 }, "Channel " + n + " Own Out", false));
    }
    level ("master.level", "Master Level");

    // A knob from 0 to 1 without steps. (Given only its two ends, JUCE's parameter moves in steps of 0.01.)
    const auto zeroToOne = [&layout] (const juce::String& id, const juce::String& name, float standard)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), standard,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 3); })));
    };

    // Declared from the first build so a saved project never sees the list change; they do nothing
    // until macros are built (docs/rack/design.md, "Later").
    for (int m = 1; m <= numMacros; ++m)
        zeroToOne ("macro." + juce::String (m), "Macro " + juce::String (m), 0.0f);

    // The mixer page (docs/design-plugin-family.md, "Effects, and the rack's mixer page"). New parameters only ever go at
    // the end, and every default here does nothing, so a rack saved before them sounds as it did.
    const auto send = [&layout] (const juce::String& id, const juce::String& name)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (minDb, maxDb, 0.1f, 2.5f), minDb,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (dbText).withValueFromStringFunction (dbValue).withLabel ("dB")));
    };
    // middle: the value half way round the knob; digits after the point.
    const auto knob = [&layout] (const char* id, const char* name, float from, float to, float middle, float standard, const char* unit, int digits)
    {
        juce::NormalisableRange<float> range (from, to);
        if (middle > from)
            range.setSkewForCentre (middle);
        range.interval = digits == 0 ? 1.0f : digits == 1 ? 0.1f : 0.01f;
        const juce::String u (unit);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, standard,
            juce::AudioParameterFloatAttributes().withLabel (u).withStringFromValueFunction ([u, digits] (float v, int)
                { return (digits == 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, digits)) + (u.isEmpty() ? u : " " + u); })));
    };
    const auto strip = [&] (const juce::String& id, const juce::String& name)
    {
        level (id + ".level", name + " Return Level");
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id + ".pan", 1 }, name + " Return Pan", juce::NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (panText).withValueFromStringFunction (panValue)));
        layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { id + ".mute", 1 }, name + " Return Mute", false));
    };

    for (int s = 0; s < numChannels; ++s)
        for (const auto* to : { "Mod", "Delay", "Reverb" })
            send (slotParameter (s, "send") + to, "Channel " + juce::String (s + 1) + " Send " + to);

    strip ("return.mod", "Mod");
    layout.add (typeParameter ("return.mod.type", "Mod Type", { "Chorus", "Flanger", "Phaser", "Echo" }, omega::ModulationEffect::chorus));
    knob ("return.mod.rate", "Mod Rate", 0.01f, 20.0f, 1.0f, 0.5f, "Hz", 2);
    knob ("return.mod.depth", "Mod Depth", 0.0f, 100.0f, 0.0f, 50.0f, "%", 0);
    knob ("return.mod.feedback", "Mod Feedback", -100.0f, 100.0f, -100.0f, 0.0f, "%", 0);
    knob ("return.mod.spread", "Mod Spread", 0.0f, 100.0f, 0.0f, 50.0f, "%", 0);
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "return.mod.voices", 1 }, "Mod Voices", 2, 4, 2));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "return.mod.stages", 1 }, "Mod Stages", juce::NormalisableRange<float> (2.0f, 12.0f, 2.0f), 6.0f,
                                                             juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)); })));
    knob ("return.mod.time", "Mod Time", 1.0f, 500.0f, 80.0f, 250.0f, "ms", 0);
    send ("return.mod.sendDelay", "Mod Send Delay");
    send ("return.mod.sendReverb", "Mod Send Reverb");

    strip ("return.delay", "Delay");
    layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { "return.delay.sync", 1 }, "Delay Sync", true));
    juce::StringArray names;
    for (const auto& d : divisions)
        names.add (d.name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "return.delay.division", 1 }, "Delay Division", names, standardDivision));
    knob ("return.delay.time", "Delay Time", 1.0f, 2000.0f, 375.0f, 375.0f, "ms", 0);
    knob ("return.delay.feedback", "Delay Feedback", 0.0f, 98.0f, 0.0f, 45.0f, "%", 0);
    knob ("return.delay.spread", "Delay Spread", 0.0f, 100.0f, 0.0f, 0.0f, "%", 0);
    knob ("return.delay.dirt", "Delay Dirt", 0.0f, 100.0f, 0.0f, 0.0f, "%", 0);
    knob ("return.delay.tone", "Delay Tone", 500.0f, 20000.0f, 4000.0f, 20000.0f, "Hz", 0);
    layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { "return.delay.pingPong", 1 }, "Delay Ping-Pong", false));
    send ("return.delay.sendReverb", "Delay Send Reverb");

    strip ("return.reverb", "Reverb");
    layout.add (typeParameter ("return.reverb.type", "Reverb Type", { "Room", "Hall", "Plate", "Spring" }, omega::Reverb::hall));
    knob ("return.reverb.size", "Reverb Size", 0.0f, 100.0f, 0.0f, 75.0f, "%", 0);
    knob ("return.reverb.decay", "Reverb Decay", 0.1f, 10.0f, 2.0f, 2.5f, "s", 1);
    knob ("return.reverb.preDelay", "Reverb Pre-Delay", 0.0f, 100.0f, 25.0f, 25.0f, "ms", 0);
    knob ("return.reverb.diffusion", "Reverb Diffusion", 0.0f, 100.0f, 0.0f, 80.0f, "%", 0);
    knob ("return.reverb.damp", "Reverb Damp", 0.0f, 100.0f, 0.0f, 30.0f, "%", 0);
    knob ("return.reverb.mod", "Reverb Mod", 0.0f, 100.0f, 0.0f, 15.0f, "%", 0);
    knob ("return.reverb.dirt", "Reverb Dirt", 0.0f, 100.0f, 0.0f, 0.0f, "%", 0);

    layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { "master.ceiling", 1 }, "Master Ceiling", false));

    // The inserts: which effect, and its four knobs as places from 0 to 1, since what they are depends on the effect
    // (InsertTypes.h). Room for more effects than there are.
    for (int i = 0; i < numChannels + RackMixer::numMasterInserts; ++i)
    {
        const auto id = insertPrefix (i), name = insertName (i);
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id + "Type", 1 }, name, 0, 31, 0,
            juce::AudioParameterIntAttributes()
                .withStringFromValueFunction ([] (int v, int) { return juce::String (omega::insertType (v).name); })
                .withValueFromStringFunction ([] (const juce::String& s)
                {
                    for (int t = 0; t < omega::numInsertTypes; ++t)
                        if (s.trim().equalsIgnoreCase (omega::insertType (t).name))
                            return t;
                    return juce::jlimit (0, 31, s.getIntValue());
                })));
        layout.add (std::make_unique<omega::ToggleParameter> (juce::ParameterID { id + "On", 1 }, name + " On", true));
        for (int k = 1; k <= omega::InsertEffect::numKnobs; ++k)
            zeroToOne (id + "Knob" + juce::String (k), name + " Knob " + juce::String (k), 0.5f);
    }

    // Followed while no DAW gives one.
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { tempoId, 1 }, "Tempo", juce::NormalisableRange<float> (30.0f, 300.0f, 0.1f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel ("BPM").withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " BPM"; })));
    return layout;
}

omega::PatchBay RackProcessor::makeRackJacks()
{
    // Hidden outputs carry each slot's main output; OUT 1 to 8 are normalled to them.
    std::vector<omega::JackDef> outputs, inputs;
    for (int s = 0; s < numChannels; ++s)
    {
        const auto n = std::to_string (s + 1);
        outputs.push_back ({ "slot" + n, "SLOT " + n, omega::JackKind::audio, true });
        inputs.push_back ({ "out" + n, "OUT " + n, omega::JackKind::audio, false });
    }
    omega::PatchBay bay (std::move (outputs), std::move (inputs));
    for (int s = 0; s < numChannels; ++s)
        bay.setNormalSource (s, omega::PatchBay::sourceOfOutput (s));
    return bay;
}

RackProcessor::RackProcessor()
    : ProcessorBase (product,
                     [] {
                         auto buses = BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true);
                         for (int s = 1; s <= numChannels; ++s)
                             buses = buses.withOutput ("OUT " + juce::String (s), juce::AudioChannelSet::stereo(), false);
                         return buses;
                     }(),
                     stateType, createLayout())
{
    for (int s = 0; s < numChannels; ++s)
        mixerParameters[(size_t) s] = { parameterPointer (slotParameter (s, "level")), parameterPointer (slotParameter (s, "pan")),
                                        parameterPointer (slotParameter (s, "mute")), parameterPointer (slotParameter (s, "solo")),
                                        parameterPointer (slotParameter (s, "ownOut")) };
    masterLevel = parameterPointer ("master.level");
    masterCeiling = parameterPointer ("master.ceiling");
    ownTempo = parameterPointer (tempoId);
    rackTransport.expectDaw (canSyncToHost());
    for (int s = 0; s < numChannels; ++s)
        mixerParameters[(size_t) s].sends = { parameterPointer (slotParameter (s, "sendMod")), parameterPointer (slotParameter (s, "sendDelay")),
                                              parameterPointer (slotParameter (s, "sendReverb")) };
    size_t r = 0;
    for (const juce::String id : { "return.mod.", "return.delay.", "return.reverb." })
        returnStrips[r++] = { parameterPointer (id + "level"), parameterPointer (id + "pan"), parameterPointer (id + "mute") };
    const auto fill = [this] (auto& into, const juce::String& start, std::initializer_list<const char*> ids)
    {
        size_t i = 0;
        for (const auto* id : ids)
            into[i++] = parameterPointer (start + id);
    };
    fill (modParameters, "return.mod.", { "type", "rate", "depth", "feedback", "spread", "voices", "stages", "time", "sendDelay", "sendReverb" });
    fill (delayParameters, "return.delay.", { "sync", "division", "time", "feedback", "spread", "dirt", "tone", "pingPong", "sendReverb" });
    fill (reverbParameters, "return.reverb.", { "type", "size", "decay", "preDelay", "diffusion", "damp", "mod", "dirt" });

    for (int i = 0; i < (int) insertParameters.size(); ++i)
    {
        auto& p = insertParameters[(size_t) i];
        p.type = parameterPointer (insertPrefix (i) + "Type");
        p.on = parameterPointer (insertPrefix (i) + "On");
        for (size_t k = 0; k < p.knobs.size(); ++k)
            p.knobs[k] = parameterPointer (insertPrefix (i) + "Knob" + juce::String ((int) k + 1));
    }

    for (int s = 0; s < numSlots; ++s)
        slots[(size_t) s].midiChannel = standardMidiChannel (s);

    publish();
    captureDefaultState();
    startTimerHz (4);
}

RackProcessor::~RackProcessor()
{
    stopTimer();
}

// ---------------------------------------------------------------- Message thread: contents

juce::String RackProcessor::instrumentType (int slot) const
{
    const auto* p = instrument (slot);
    return p != nullptr ? juce::String (p->getProductInfo().typeId) : juce::String();
}

void RackProcessor::prepareInstance (omega::SynthProcessor& p) const
{
    p.setCanSyncToHost (true); // its host is the rack, which always has a transport
    p.prepareLockstep (hostRate, maxBlock);
}

juce::String RackProcessor::slotName (int slot)
{
    return isSequencerSlot (slot) ? juce::String::charToString ((juce::juce_wchar) ('A' + slot - numChannels)) : juce::String (slot + 1);
}

int RackProcessor::freeSlotFor (bool sequencer) const
{
    const juce::ScopedLock sl (contentsLock);
    for (int s = 0; s < numSlots; ++s)
        if (isSequencerSlot (s) == sequencer && slots[(size_t) s].instance == nullptr)
            return s;
    return -1;
}

void RackProcessor::setInstrument (int slot, const juce::String& typeId)
{
    jassert (juce::isPositiveAndBelow (slot, numSlots));
    if (const auto* type = findInstrument (typeId); type != nullptr && ! fits (*type, slot))
        return; // the window offers each slot only what goes in it
    {
        const juce::ScopedLock sl (contentsLock);
        auto& s = slots[(size_t) slot];

        cables.erase (std::remove_if (cables.begin(), cables.end(),
                                      [slot] (const RackCable& c) { return c.fromSlot == slot || c.toSlot == slot; }),
                      cables.end());
        stackLinks.erase (std::remove_if (stackLinks.begin(), stackLinks.end(),
                                          [slot] (const RackStackLink& l) { return l.toSlot == slot || l.onSlot == slot; }),
                          stackLinks.end());

        std::unique_ptr<omega::SynthProcessor> fresh;
        if (const auto* type = findInstrument (typeId))
        {
            fresh = type->create();
            if (audioActive.load())
                prepareInstance (*fresh);
        }

        auto old = std::move (s.instance);
        s.instance = std::move (fresh);
        publish();
        retire (std::move (old));
    }
    contentsChanged.sendSynchronousChangeMessage();
}

void RackProcessor::setMidiChannel (int slot, int channel)
{
    {
        const juce::ScopedLock sl (contentsLock);
        slots[(size_t) slot].midiChannel = juce::jlimit (0, 16, channel);
        publish();
    }
    contentsChanged.sendSynchronousChangeMessage();
}

bool RackProcessor::resolve (const RackCable& c, ResolvedCable& out) const
{
    if (! juce::isPositiveAndBelow (c.fromSlot, numSlots) || ! juce::isPositiveAndBelow (c.toSlot, numSlots + 1))
        return false;
    auto* from = instrument (c.fromSlot);
    if (from == nullptr || ! from->hasSockets())
        return false;

    auto& fromBay = from->patchBay();
    const int output = fromBay.findOutput (c.fromJack.toStdString());
    if (output < 0 || fromBay.output (output).hidden)
        return false;

    int lead = -1;
    if (c.toSlot == rackJacks)
        lead = jackLayout.findLead (c.toJack.toStdString());
    else if (auto* to = instrument (c.toSlot); to != nullptr && to->hasSockets())
        lead = to->patchBay().findLead (c.toJack.toStdString());
    if (lead < 0)
        return false;

    const int numInputs = c.toSlot == rackJacks ? jackLayout.numInputs() : instrument (c.toSlot)->patchBay().numInputs();
    out = { c.fromSlot, output, c.toSlot, lead % numInputs };
    return true;
}

bool RackProcessor::addCable (const RackCable& cable)
{
    {
        const juce::ScopedLock sl (contentsLock);
        ResolvedCable resolved {};
        if (! resolve (cable, resolved))
            return false;

        removeCableLocked (cable.toSlot, cable.toJack);

        // One place, one cable: the instrument's own cable in that place comes out.
        if (cable.toSlot != rackJacks)
            if (auto* p = instrument (cable.toSlot)->getState().getParameter ("cable." + cable.toJack))
                p->setValueNotifyingHost (0.0f);

        cables.push_back (cable);
        publish();
    }
    contentsChanged.sendSynchronousChangeMessage();
    return true;
}

void RackProcessor::removeCable (int toSlot, const juce::String& toJack)
{
    bool removed = false;
    {
        const juce::ScopedLock sl (contentsLock);
        removed = removeCableLocked (toSlot, toJack);
        if (removed)
            publish();
    }
    if (removed)
        contentsChanged.sendSynchronousChangeMessage();
}

std::optional<RackCable> RackProcessor::findCable (int toSlot, const juce::String& toJack) const
{
    const juce::ScopedLock sl (contentsLock);
    for (const auto& c : cables)
        if (c.toSlot == toSlot && c.toJack == toJack)
            return c;
    return std::nullopt;
}

void RackProcessor::setCableLook (int toSlot, const juce::String& toJack, juce::Colour colour, int stackSlot,
                                  const juce::String& stackJack, int order)
{
    const juce::ScopedLock sl (contentsLock);
    for (auto& c : cables)
        if (c.toSlot == toSlot && c.toJack == toJack)
        {
            c.colour = colour;
            c.stackSlot = stackJack.isEmpty() ? -1 : stackSlot;
            c.stackJack = stackJack;
            c.order = order;
        }
}

std::optional<RackStackLink> RackProcessor::findStackLink (int toSlot, const juce::String& toJack) const
{
    const juce::ScopedLock sl (contentsLock);
    for (const auto& l : stackLinks)
        if (l.toSlot == toSlot && l.toJack == toJack)
            return l;
    return std::nullopt;
}

void RackProcessor::setStackLink (int toSlot, const juce::String& toJack, int onSlot, const juce::String& onJack)
{
    const juce::ScopedLock sl (contentsLock);
    stackLinks.erase (std::remove_if (stackLinks.begin(), stackLinks.end(),
                                      [&] (const RackStackLink& l) { return l.toSlot == toSlot && l.toJack == toJack; }),
                      stackLinks.end());
    if (onJack.isNotEmpty())
        stackLinks.push_back ({ toSlot, toJack, onSlot, onJack });
}

bool RackProcessor::removeCableLocked (int toSlot, const juce::String& toJack)
{
    const auto before = cables.size();
    cables.erase (std::remove_if (cables.begin(), cables.end(),
                                  [&] (const RackCable& c) { return c.toSlot == toSlot && c.toJack == toJack; }),
                  cables.end());
    return cables.size() != before;
}

// ---------------------------------------------------------------- Hand-over to the audio thread

void RackProcessor::publish()
{
    auto snapshot = std::make_unique<Snapshot>();
    snapshot->sequence = nextSequence++;
    for (int s = 0; s < numSlots; ++s)
    {
        snapshot->slots[(size_t) s] = slots[(size_t) s].instance.get();
        snapshot->midiChannel[(size_t) s] = slots[(size_t) s].midiChannel;
    }
    for (const auto& c : cables)
    {
        ResolvedCable r {};
        if (snapshot->cables.count < CableTable::capacity && resolve (c, r))
        {
            // Resolved here so the audio thread makes no virtual call per cable per sample.
            r.fromBay = &slots[(size_t) c.fromSlot].instance->patchBay();
            // The same output twice in one input counts once, as inside an instrument.
            const auto rows = snapshot->cables.rows.begin();
            const auto sameInput = [&r] (const ResolvedCable& other) { return other.toSlot == r.toSlot && other.toInput == r.toInput; };
            if (std::any_of (rows, rows + snapshot->cables.count, [&] (const ResolvedCable& other)
                             { return sameInput (other) && other.fromSlot == r.fromSlot && other.fromOutput == r.fromOutput; }))
                continue;
            r.addsToEarlier = std::any_of (rows, rows + snapshot->cables.count, sameInput);
            r.toBay = c.toSlot == rackJacks ? &outJacks : &slots[(size_t) c.toSlot].instance->patchBay();
            snapshot->cables.rows[(size_t) snapshot->cables.count++] = r;
        }
    }

    auto* raw = snapshot.get();
    snapshots.push_back (std::move (snapshot));

    if (audioActive.load())
        pending.store (raw);
    else
    {
        // No audio is running: take it straight away.
        pending.store (raw);
        takeNewSnapshot();
    }
    freeWhatAudioHasLeft();
}

void RackProcessor::retire (std::unique_ptr<omega::SynthProcessor> instance)
{
    if (instance != nullptr)
        retired.push_back ({ std::move (instance), snapshots.back()->sequence, ++contentsGeneration });
    freeWhatAudioHasLeft();
}

juce::ValueTree RackProcessor::getWindowSettings() const
{
    const juce::ScopedLock sl (contentsLock);
    return windowSettings.createCopy();
}

void RackProcessor::setWindowSetting (const juce::Identifier& name, const juce::var& value)
{
    const juce::ScopedLock sl (contentsLock);
    windowSettings.setProperty (name, value, nullptr);
}

std::uint64_t RackProcessor::contentsGenerationNow() const
{
    const juce::ScopedLock sl (contentsLock);
    return contentsGeneration;
}

void RackProcessor::windowCaughtUp (std::uint64_t seen)
{
    const juce::ScopedLock sl (contentsLock);
    windowSeenGeneration = std::max (windowSeenGeneration, seen);
    freeWhatAudioHasLeft();
}

void RackProcessor::windowOpened()
{
    const juce::ScopedLock sl (contentsLock);
    windowOpen = true;
}

void RackProcessor::windowClosed()
{
    const juce::ScopedLock sl (contentsLock);
    windowOpen = false;
    freeWhatAudioHasLeft();
}

void RackProcessor::timerCallback()
{
    // Never wait on a host's background load: the next tick frees what this one could not.
    const juce::ScopedTryLock sl (contentsLock);
    if (sl.isLocked())
        freeWhatAudioHasLeft();
}

void RackProcessor::freeWhatAudioHasLeft()
{
    // Instruments are destroyed only on the message thread (their editors live there); after a load on
    // a host's worker thread, the timer frees the old ones.
    if (! juce::MessageManager::existsAndIsCurrentThread())
        return;

    // Everything older than the snapshot the audio thread is playing from can go. An instrument whose
    // panel is still open waits until the editor has closed it.
    const auto playing = inUse.load();
    snapshots.erase (std::remove_if (snapshots.begin(), snapshots.end() - 1,
                                     [playing] (const std::unique_ptr<Snapshot>& s) { return s->sequence < playing; }),
                     snapshots.end() - 1);
    retired.erase (std::remove_if (retired.begin(), retired.end(),
                                   [this, playing] (const Retired& r)
                                   {
                                       // The rack's window may still hold the instrument's parameters
                                       // (its cable layer) until it has caught up with the change.
                                       const bool windowShown = windowOpen || getActiveEditor() != nullptr;
                                       const bool windowDone = ! windowShown || windowSeenGeneration >= r.generation;
                                       return r.safeAfter <= playing && r.instance->getActiveEditor() == nullptr && windowDone;
                                   }),
                   retired.end());
}

// ---------------------------------------------------------------- Audio

void RackProcessor::prepareToPlay (double sampleRate, int maxBlockSize)
{
    maxBlockSize = std::max (1, maxBlockSize); // a block of pieces 0 long would never end
    const juce::ScopedLock sl (contentsLock);
    audioActive.store (false);
    hostRate = sampleRate;
    maxBlock = maxBlockSize;

    for (auto& s : slots)
        if (s.instance != nullptr)
            prepareInstance (*s.instance);

    for (auto* side : { &decimators, &rightDecimators })
        for (auto& d : *side)
        {
            static_assert (omega::SynthProcessor::kEngineOversampling == 2); // one 2x half-band stage
            d = std::make_unique<juce::dsp::Oversampling<float>> (1, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
            d->initProcessing ((size_t) maxBlockSize);
        }
    silence.setSize (1, maxBlockSize);
    silence.clear();
    outs.setSize (numChannels, maxBlockSize);
    outs.clear();
    rightOuts.setSize (numChannels, maxBlockSize);
    rightOuts.clear();
    mixer.prepare (sampleRate, maxBlockSize);
    outJacks.clear();
    rackTransport.prepare();
    prepareBypass (sampleRate);

    readMixer();
    mixer.skipGlides();
    takeNewSnapshot();
    audioActive.store (true);
}

void RackProcessor::releaseResources()
{
    const juce::ScopedLock sl (contentsLock);
    audioActive.store (false);
}

bool RackProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    for (int b = 1; b < layouts.outputBuses.size(); ++b)
    {
        const auto& set = layouts.outputBuses.getReference (b);
        if (! set.isDisabled() && set != juce::AudioChannelSet::stereo() && set != juce::AudioChannelSet::mono())
            return false;
    }
    return layouts.inputBuses.isEmpty();
}

void RackProcessor::takeNewSnapshot() noexcept
{
    if (auto* next = pending.exchange (nullptr))
        playSnapshot (*next);
}

void RackProcessor::takeNewSnapshotWhenSilent() noexcept
{
    // Safe to read before it is taken: only snapshots older than the one in use are ever freed.
    auto* next = pending.load();
    if (next == nullptr)
        return;

    if (current != nullptr)
    {
        bool silent = true;
        for (size_t s = 0; s < current->slots.size(); ++s)
            if (auto* old = current->slots[s]; old != nullptr && old != next->slots[s])
            {
                old->fadeOutToLeave();
                silent = silent && old->isSilenced();
            }
        if (! silent)
            return;
    }

    const auto* before = current;
    if (! pending.compare_exchange_strong (next, nullptr))
        return; // the rack changed again meanwhile: look at the newer one next block
    for (size_t s = 0; s < next->slots.size(); ++s)
        if (auto* fresh = next->slots[s]; fresh != nullptr && before != nullptr && fresh != before->slots[s])
            fresh->fadeIn();
    playSnapshot (*next);
}

void RackProcessor::playSnapshot (Snapshot& next) noexcept
{
    current = &next;

    // External inputs: on exactly where a cable from another instrument (or to an OUT jack) lands.
    for (auto* p : current->slots)
        if (p != nullptr)
            for (int i = 0; i < p->patchBay().numInputs(); ++i)
                p->patchBay().setExternal (i, 0);
    for (int i = 0; i < outJacks.numInputs(); ++i)
        outJacks.setExternal (i, 0);

    for (int r = 0; r < current->cables.count; ++r)
    {
        const auto& c = current->cables.rows[(size_t) r];
        c.toBay->setExternal (c.toInput, c.toBay->externalCables (c.toInput) + 1);
    }
    outJacks.resolveIfChanged(); // the only place the OUT jacks' external inputs change

    // A slot's own sound is stereo if its instrument is; a cable in the OUT jack replaces it with one signal.
    for (int out = 0; out < numChannels; ++out)
    {
        const auto* p = current->slots[(size_t) out];
        const bool stereo = p != nullptr && p->isStereo() && ! outJacks.isCabled (out);
        if (stereo && ! stereoChannel[(size_t) out] && rightDecimators[(size_t) out] != nullptr)
            rightDecimators[(size_t) out]->reset(); // it stood still with an older sound in it
        stereoChannel[(size_t) out] = stereo;
    }
    inUse.store (current->sequence);
}

void RackProcessor::readMixer() noexcept
{
    std::array<RackMixer::ChannelSettings, numChannels> channels {};
    for (size_t s = 0; s < channels.size(); ++s)
    {
        const auto& p = mixerParameters[s];
        channels[s] = { p.level->load(), p.pan->load(), p.mute->load() > 0.5f, p.solo->load() > 0.5f,
                        { p.sends[0]->load(), p.sends[1]->load(), p.sends[2]->load() } };
    }
    mixer.setSettings (channels, masterLevel->load());
    mixer.setCeiling (masterCeiling->load() > 0.5f);
    for (size_t i = 0; i < insertParameters.size(); ++i)
    {
        const auto& p = insertParameters[i];
        auto& place = i < (size_t) numChannels ? mixer.channelInserts[i] : mixer.masterInserts[i - (size_t) numChannels];
        place.set (juce::roundToInt (p.type->load()), p.on->load() > 0.5f, { p.knobs[0]->load(), p.knobs[1]->load(), p.knobs[2]->load(), p.knobs[3]->load() });
    }

    // The effects, in the order of the lists in the constructor.
    const auto share = [] (const std::atomic<float>* p) { return p->load() * 0.01f; };
    RackReturns::Settings e;
    for (size_t i = 0; i < returnStrips.size(); ++i)
        e.strips[i] = { returnStrips[i].level->load(), returnStrips[i].pan->load(), returnStrips[i].mute->load() > 0.5f };
    const auto& m = modParameters;
    e.modulation = { juce::roundToInt (m[0]->load()), m[1]->load(), share (m[2]), share (m[3]), share (m[4]),
                     juce::roundToInt (m[5]->load()), juce::roundToInt (m[6]->load()), m[7]->load() };
    e.modulationToDelayDb = m[8]->load();
    e.modulationToReverbDb = m[9]->load();
    const auto& d = delayParameters;
    // Synced, it follows the rack's tempo; in a DAW that gives none it keeps to the TIME knob.
    const double tempo = rackTransport.tempoNow();
    const auto& division = divisions[(size_t) juce::jlimit (0, (int) std::size (divisions) - 1, juce::roundToInt (d[1]->load()))];
    const bool synced = d[0]->load() > 0.5f && tempo > 0.0;
    e.delay = { synced ? (float) (division.beats * 60000.0 / tempo) : d[2]->load(), share (d[3]), share (d[4]), share (d[5]), d[6]->load(), d[7]->load() > 0.5f };
    e.delayToReverbDb = d[8]->load();
    const auto& v = reverbParameters;
    e.reverb = { juce::roundToInt (v[0]->load()), share (v[1]), v[2]->load(), v[3]->load(), share (v[4]), share (v[5]), share (v[6]), share (v[7]) };
    mixer.returns.set (e);
}

void RackProcessor::tickAll (int i) noexcept
{
    const auto& s = *current;

    // Cables first, from the outputs as the previous sample left them, so slot order never matters.
    for (int r = 0; r < s.cables.count; ++r)
    {
        const auto& c = s.cables.rows[(size_t) r];
        const float volts = c.fromBay->readOutput (c.fromOutput);
        if (c.addsToEarlier)
            c.toBay->addExternal (c.toInput, volts);
        else
            c.toBay->writeExternal (c.toInput, volts);
    }

    for (int slot = 0; slot < numSlots; ++slot)
    {
        auto* p = s.slots[(size_t) slot];
        const auto sample = p != nullptr ? p->nextSample() : omega::StereoSample();
        if (isSequencerSlot (slot))
            continue; // no sound, so no channel
        const bool stereo = stereoChannel[(size_t) slot];
        outJacks.write (slot, stereo ? sample.left : sample.mono());
        if (stereo)
            highRateRight[(size_t) slot][i] = sample.right;
    }

    for (int out = 0; out < numChannels; ++out)
        highRate[(size_t) out][i] = outJacks.read (out);
}

void RackProcessor::sendToAll (const juce::MidiMessage& message) noexcept
{
    for (auto* p : current->slots)
        if (p != nullptr)
            p->handleMidi (message);
}

void RackProcessor::sendMidi (const juce::MidiMessage& message) noexcept
{
    const bool forClocks = message.isMidiClock() || message.isMidiStart() || message.isMidiContinue() || message.isMidiStop();
    if (forClocks)
    {
        const auto pass = rackTransport.takeClockMessage (message, hostRate);
        if (pass == RackTransport::Pass::no)
            return;
        if (pass == RackTransport::Pass::afterStarting)
            for (auto* p : current->slots)
                if (p != nullptr)
                    p->beginBlock (0);
    }
    // Channel messages go to the slots listening on that channel, which hear them as channel 1: an instrument that tells
    // channels apart must play the same in every slot. A slot that listens to all of them gets them as they are. Clock,
    // start and stop go to every slot.
    const int channel = message.getChannel();
    auto first = message;
    if (channel > 0)
        first.setChannel (1);
    for (int slot = 0; slot < numSlots; ++slot)
        if (auto* p = current->slots[(size_t) slot])
        {
            const int listening = current->midiChannel[(size_t) slot];
            if (channel == 0 || listening == midiAllChannels || listening == channel)
                p->handleMidi (listening == midiAllChannels ? message : first);
        }
}

// SysEx has no channel that a slot's setting could mean; each instrument knows its own from the others'.
void RackProcessor::sendLongMidi (const juce::uint8* bytes, int length) noexcept
{
    for (auto* p : current->slots)
        if (p != nullptr)
            p->handleLongMidi (bytes, length);
}

void RackProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    takeNewSnapshotWhenSilent();
    if (current == nullptr || decimators[0] == nullptr)
    {
        midi.clear();
        return;
    }

    // Once per host block, so each instrument reads the transport for this block's start.
    rackTransport.beginBlock (canSyncToHost() ? getPlayHead() : nullptr, ownTempo->load(), numSamples, hostRate);
    using Tell = RackTransport::Tell;
    if (const auto tell = rackTransport.takeSwitch (hostRate); tell != Tell::nothing)
        sendToAll (tell == Tell::stop ? juce::MidiMessage::midiStop() : tell == Tell::start ? juce::MidiMessage::midiStart() : juce::MidiMessage::midiContinue());
    for (auto* p : current->slots)
        if (p != nullptr)
        {
            p->setPlayHead (&rackTransport);
            p->beginBlock (numSamples);
        }

    // A host may send more samples than it promised at prepare (offline renders, some hosts): play
    // them in pieces no longer than the buffers, rather than dropping the block and its MIDI.
    readMixer();
    if (numSamples == 0) // a host flushing MIDI: a note-off here must still arrive
        for (const auto metadata : midi)
            if (metadata.numBytes <= 3)
                sendMidi (metadata.getMessage());
            else
                sendLongMidi (metadata.data, metadata.numBytes);
    for (int start = 0; start < numSamples; start += maxBlock)
        processChunk (buffer, start, std::min (maxBlock, numSamples - start), midi);
    midi.clear();

    for (auto* p : current->slots)
        if (p != nullptr)
            p->endBlock();
    fadeAfterBypass (buffer);
}

void RackProcessor::releaseHeldNotes() noexcept
{
    if (current != nullptr)
        for (int channel = 1; channel <= 16; ++channel)
            sendMidi (juce::MidiMessage::allNotesOff (channel));
}

void RackProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int numSamples, const juce::MidiBuffer& midi) noexcept
{
    juce::dsp::AudioBlock<float> input (silence);
    for (int out = 0; out < numChannels; ++out)
    {
        highRate[(size_t) out] = decimators[(size_t) out]->processSamplesUp (input.getSubBlock (0, (size_t) numSamples)).getChannelPointer (0);
        if (stereoChannel[(size_t) out])
            highRateRight[(size_t) out] = rightDecimators[(size_t) out]->processSamplesUp (input.getSubBlock (0, (size_t) numSamples)).getChannelPointer (0);
    }

    constexpr int k = omega::SynthProcessor::kEngineOversampling;
    int position = 0;
    const auto generateUpTo = [&] (int end)
    {
        end = std::max (end, position); // an event out of order never runs time backwards
        for (int i = position * k; i < end * k; ++i)
            tickAll (i);
        position = end;
    };
    for (auto it = midi.findNextSamplePosition (start); it != midi.cend(); ++it)
    {
        const auto metadata = *it;
        const bool lastChunk = start + numSamples >= buffer.getNumSamples();
        if (metadata.samplePosition >= start + numSamples && ! lastChunk)
            break; // the next piece plays it; an event at or past the block's end plays at the end
        generateUpTo (std::min (metadata.samplePosition - start, numSamples));
        // Only short messages matter to the instruments; a longer one (SysEx) would allocate here.
        if (metadata.numBytes <= 3)
            sendMidi (metadata.getMessage());
        else
            sendLongMidi (metadata.data, metadata.numBytes);
    }
    generateUpTo (numSamples);

    juce::dsp::AudioBlock<float> decimated (outs), decimatedRight (rightOuts);
    std::array<RackMixer::ChannelInput, numChannels> channels {};
    for (int out = 0; out < numChannels; ++out)
    {
        auto block = decimated.getSingleChannelBlock ((size_t) out).getSubBlock (0, (size_t) numSamples);
        decimators[(size_t) out]->processSamplesDown (block);
        channels[(size_t) out] = { outs.getReadPointer (out), outs.getReadPointer (out) };
        if (stereoChannel[(size_t) out])
        {
            auto right = decimatedRight.getSingleChannelBlock ((size_t) out).getSubBlock (0, (size_t) numSamples);
            rightDecimators[(size_t) out]->processSamplesDown (right);
            channels[(size_t) out].right = rightOuts.getReadPointer (out);
        }
    }

    // Main out: the mixer. Aux out n: channel n alone, after its level, pan, mute and solo, when its
    // OWN OUT is on, and then it is not in the main out; silent otherwise. A channel whose aux output
    // the host has off stays in the main out whatever OWN OUT says (a disabled bus gives a buffer
    // with no channels).
    std::array<RackMixer::OwnOutput, numChannels> own {};
    std::array<bool, numChannels> ownOut {};
    const auto given = [&] (int bus) // a host may hand over fewer channels than the outputs it left on
    {
        const int channels = getChannelCountOfBus (false, bus);
        return channels == 0 || getChannelIndexInProcessBlockBuffer (false, bus, channels - 1) < buffer.getNumChannels();
    };
    for (int out = 0; out < numChannels && out + 1 < getBusCount (false) && given (out + 1); ++out)
    {
        auto aux = getBusBuffer (buffer, false, out + 1);
        if (aux.getNumChannels() == 0)
            continue;
        own[(size_t) out] = { aux.getWritePointer (0, start), aux.getNumChannels() > 1 ? aux.getWritePointer (1, start) : nullptr };
        ownOut[(size_t) out] = mixerParameters[(size_t) out].ownOut->load() > 0.5f;
    }
    mixer.setRoutes (ownOut);
    auto main = given (0) ? getBusBuffer (buffer, false, 0) : juce::AudioBuffer<float>();
    const bool hasMain = main.getNumChannels() >= 2;
    mixer.process (channels, hasMain ? main.getWritePointer (0, start) : nullptr, hasMain ? main.getWritePointer (1, start) : nullptr,
                   own, numSamples);
}

juce::AudioProcessorEditor* RackProcessor::createEditor()
{
    return new RackEditor (*this);
}

// ---------------------------------------------------------------- State

void RackProcessor::writeExtraState (juce::ValueTree& state) const
{
    const juce::ScopedLock sl (contentsLock); // hosts autosave from background threads

    // The tree being saved may still hold the children a load put there; write them afresh.
    state.removeChild (state.getChildWithName (slotsTag), nullptr);
    state.removeChild (state.getChildWithName (cablesTag), nullptr);
    state.removeChild (state.getChildWithName (linksTag), nullptr);
    state.removeChild (state.getChildWithName (windowSettings.getType()), nullptr);
    state.appendChild (windowSettings.createCopy(), nullptr);

    juce::ValueTree slotList (slotsTag);
    for (int s = 0; s < numSlots; ++s)
    {
        juce::ValueTree slot (slotTag);
        slot.setProperty (indexProperty, savedSlot (s), nullptr);
        slot.setProperty (midiProperty, slots[(size_t) s].midiChannel, nullptr);
        if (auto* p = instrument (s))
        {
            slot.setProperty (typeProperty, juce::String (p->getProductInfo().typeId), nullptr);
            if (auto xml = p->stateAsXml())
                slot.appendChild (juce::ValueTree::fromXml (*xml), nullptr);
        }
        slotList.appendChild (slot, nullptr);
    }
    state.appendChild (slotList, nullptr);

    juce::ValueTree cableList (cablesTag);
    for (const auto& c : cables)
    {
        juce::ValueTree cable (cableTag);
        cable.setProperty (fromSlotProperty, savedSlot (c.fromSlot), nullptr);
        cable.setProperty (fromJackProperty, c.fromJack, nullptr);
        cable.setProperty (toSlotProperty, savedSlot (c.toSlot), nullptr);
        cable.setProperty (toJackProperty, c.toJack, nullptr);
        cable.setProperty (colourProperty, c.colour.toString(), nullptr);
        if (c.stackJack.isNotEmpty())
        {
            cable.setProperty (stackSlotProperty, savedSlot (c.stackSlot), nullptr);
            cable.setProperty (stackJackProperty, c.stackJack, nullptr);
        }
        cable.setProperty (orderProperty, c.order, nullptr);
        cableList.appendChild (cable, nullptr);
    }
    state.appendChild (cableList, nullptr);

    juce::ValueTree linkList (linksTag);
    for (const auto& l : stackLinks)
    {
        juce::ValueTree link (linkTag);
        link.setProperty (toSlotProperty, savedSlot (l.toSlot), nullptr);
        link.setProperty (toJackProperty, l.toJack, nullptr);
        link.setProperty (stackSlotProperty, savedSlot (l.onSlot), nullptr);
        link.setProperty (stackJackProperty, l.onJack, nullptr);
        linkList.appendChild (link, nullptr);
    }
    state.appendChild (linkList, nullptr);
}

void RackProcessor::readExtraState (const juce::ValueTree& state)
{
    {
        // Hosts may load from a background thread; the lock keeps the timer and the editor's edits out.
        const juce::ScopedLock sl (contentsLock);
        std::array<std::unique_ptr<omega::SynthProcessor>, numSlots> old;
        for (int s = 0; s < numSlots; ++s)
        {
            old[(size_t) s] = std::move (slots[(size_t) s].instance);
            slots[(size_t) s].midiChannel = standardMidiChannel (s);
        }
        cables.clear();
        stackLinks.clear();
        if (const auto saved = state.getChildWithName (windowSettings.getType()); saved.isValid())
            windowSettings.copyPropertiesAndChildrenFrom (saved, nullptr);

        // A state with no slots (Init, an empty rack) leaves every slot empty.
        const auto savedSlots = state.getChildWithName (slotsTag);
        const auto places = placesOfOldSlots (savedSlots);
        const auto slotIn = [&places] (const juce::ValueTree& t, const juce::Identifier& property) { return slotFromSaved (t.getProperty (property).toString(), places); };
        for (const auto& slot : savedSlots)
        {
            const int s = slotIn (slot, indexProperty);
            if (! juce::isPositiveAndBelow (s, numSlots))
                continue;
            slots[(size_t) s].midiChannel = juce::jlimit (0, 16, (int) slot.getProperty (midiProperty, standardMidiChannel (s)));
            if (const auto* type = findInstrument (slot.getProperty (typeProperty).toString()); type != nullptr && fits (*type, s))
            {
                auto fresh = type->create();
                if (slot.getNumChildren() > 0)
                    if (auto xml = slot.getChild (0).createXml())
                        fresh->restoreStateFromXml (*xml);
                if (audioActive.load())
                    prepareInstance (*fresh);
                slots[(size_t) s].instance = std::move (fresh);
            }
        }

        // Cables last, once every instrument exists; one naming a jack that is not there is dropped.
        for (const auto& c : state.getChildWithName (cablesTag))
        {
            RackCable cable { slotIn (c, fromSlotProperty), c.getProperty (fromJackProperty).toString(),
                              slotIn (c, toSlotProperty), c.getProperty (toJackProperty).toString(),
                              juce::Colour::fromString (c.getProperty (colourProperty).toString()) };
            cable.stackJack = c.getProperty (stackJackProperty).toString();
            cable.stackSlot = cable.stackJack.isEmpty() ? -1 : slotIn (c, stackSlotProperty);
            cable.order = c.getProperty (orderProperty, 0);
            ResolvedCable r {};
            if (resolve (cable, r))
                cables.push_back (cable);
        }

        // A link naming a jack that is not there is dropped when drawn: links are only drawing.
        for (const auto& l : state.getChildWithName (linksTag))
            stackLinks.push_back ({ slotIn (l, toSlotProperty), l.getProperty (toJackProperty).toString(),
                                    slotIn (l, stackSlotProperty), l.getProperty (stackJackProperty).toString() });

        publish();
        for (auto& p : old)
            retire (std::move (p));
    }

    // After the lock is released, as every other change does: the window rebuilds through locked
    // copies, and a host thread saving meanwhile is not kept waiting for the rebuild.
    if (juce::MessageManager::existsAndIsCurrentThread())
        contentsChanged.sendSynchronousChangeMessage();
    else
        contentsChanged.sendChangeMessage();
}
} // namespace omega::rack
