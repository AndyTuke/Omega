#include "Plugin/VolcaDrumProcessor.h"

#include "Plugin/VolcaDrumBeats.h"
#include "Plugin/VolcaDrumFactoryPresets.h"
#include "Plugin/VolcaDrumKits.h"
#include "UI/VolcaDrumEditor.h"

#include <Persistence/DrumPatternState.h>
#include <Persistence/MotionState.h>

namespace omega::volcadrum
{
namespace
{
const juce::Identifier stateType { "OmegaVolcaDrum" }, kitsType { "kits" }, kitType { "kit" }, numberProperty { "number" }, valuesProperty { "values" }, panelProperty { "onPanel" }, programsProperty { "programs" };
constexpr int firstPadNote = 36;
constexpr omega::KnobSpec globals[] = {
    { "tempo",  "Tempo",  10.0f, 600.0f, 120.0f, true,  omega::Display::bpm },
    { "swing",  "Swing",  -0.5f, 0.75f,  0.0f,   false, omega::Display::percent },
    { "volume", "Volume",  0.0f, 1.0f,   0.5f,   false, omega::Display::percent } };

const juce::StringArray& laneNames()
{
    static const juce::StringArray names { "a", "b", "c", "d", "e", "send", "chance", "slices", "accent" }; // a to e: a layer's knobs, or the resonator's
    return names;
}

using Text = juce::String (*) (float);
using Value = float (*) (const juce::String&);
juce::String percentText (float v) { return juce::String (juce::roundToInt (100.0f * v)) + "%"; }
float percentValue (const juce::String& t) { return 0.01f * t.getFloatValue(); }
float amountValue (const juce::String& t) { return 0.5f + 0.005f * t.getFloatValue(); }
juce::String pitchText (float v) { return juce::String (hertzOf (semitoneOf (v)), 1) + " Hz"; }
float pitchValue (const juce::String& t) { return 12.0f * std::log2 (std::max (1.0f, t.getFloatValue()) / lowestHertz) / semitonesOfPitch; }

// The name and words of every number in a Kit, in its order.
struct Item { juce::String id, name; float initially; Text text; Value value; enum Kind { knob, sound, toggle, model } kind; };
std::vector<Item> itemsOfKit()
{
    std::vector<Item> items;
    for (int p = 0; p < numParts; ++p)
    {
        const auto part = "Part " + juce::String (p + 1) + " ";
        for (int l = 0; l < layersPerPart; ++l)
        {
            const auto name = part + "Layer " + juce::String (l + 1) + " ";
            items.push_back ({ layerId (layerOf (p, l), "Sound"), name + "Sound", 0, nullptr, nullptr, Item::sound });
            for (int k = 0; k < numLayerKnobs; ++k)
                items.push_back ({ layerId (layerOf (p, l), layerKnobs[k].id), name + layerKnobs[k].name, layerKnobs[k].initially, k == pitch ? pitchText : k == amount ? amountText : percentText,
                                   k == pitch ? pitchValue : k == amount ? amountValue : percentValue, Item::knob });
        }
        for (int k = 0; k < numPartKnobs; ++k)
            items.push_back ({ partId (p, partKnobs[k].id), part + partKnobs[k].name, partKnobs[k].initially, k == pan ? amountText : percentText, k == pan ? amountValue : percentValue, Item::knob });
        items.push_back ({ partId (p, "Send"), part + "Send", 0.0f, percentText, percentValue, Item::knob });
        items.push_back ({ partId (p, "Semitones"), part + "Pitch In Semitones", 0.0f, nullptr, nullptr, Item::toggle });
        items.push_back ({ partId (p, "Choke"), part + "Choke", 0.0f, nullptr, nullptr, Item::toggle });
    }
    for (const auto& k : waveKnobs)
        items.push_back ({ k.id, k.name, k.initially, percentText, percentValue, Item::knob });
    items.push_back ({ "waveModel", "Wave Guide Model", 0.0f, nullptr, nullptr, Item::model });
    jassert ((int) items.size() == kitSize);
    return items;
}

juce::String textOf (const Kit& kit)
{
    juce::StringArray text;
    for (const float v : kit)
        text.add (juce::String (v, 5));
    return text.joinIntoString (" ");
}
} // namespace

juce::String partId (int part, const char* what) { return "p" + juce::String (part + 1) + what; }
juce::String layerId (int layer, const char* what) { return "p" + juce::String (layer % numParts + 1) + "l" + juce::String (layer / numParts + 1) + what; }
juce::String amountText (float v) { const int p = juce::roundToInt (200.0f * v) - 100; return (p > 0 ? "+" : "") + juce::String (p) + "%"; }

juce::AudioProcessorValueTreeState::ParameterLayout VolcaDrumProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, globals, (int) std::size (globals));
    addSequenceParameters (layout, numSequences);
    addChainParameter (layout, numSequences);
    juce::StringArray parts, sounds;
    for (int p = 1; p <= numParts; ++p)
        parts.add (juce::String (p));
    for (int s = 0; s < numSounds; ++s)
        sounds.add (juce::String (sourceNames[sourceOf (s)]) + ", " + modulatorNames[modulatorOf (s)] + ", " + shapeNames[shapeOf (s)]);
    addChoice (layout, "part", "Selected Part", parts, 0);
    addChoice (layout, "layer", "Selected Layer", { "1", "2", "1-2" }, 0);
    // Every default is the first kit's, which a new instrument starts with.
    auto first = ownKit (0).begin();
    for (const auto& item : itemsOfKit())
    {
        const float now = *first++;
        switch (item.kind)
        {
            case Item::sound:  addChoice (layout, item.id.toRawUTF8(), item.name.toRawUTF8(), sounds, juce::roundToInt (now)); break;
            case Item::toggle: addToggle (layout, item.id.toRawUTF8(), item.name.toRawUTF8(), now > 0.5f); break;
            case Item::model:  addChoice (layout, item.id.toRawUTF8(), item.name.toRawUTF8(), { "Tube", "String" }, juce::roundToInt (now)); break;
            case Item::knob:
                layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { item.id, 1 }, item.name, juce::NormalisableRange<float> (0.0f, 1.0f), now,
                                                                         juce::AudioParameterFloatAttributes().withStringFromValueFunction ([t = item.text] (float v, int) { return t (v); })
                                                                             .withValueFromStringFunction (item.value)));
                break;
        }
    }
    for (int p = 0; p < numParts; ++p)
        addToggle (layout, partId (p, "Mute").toRawUTF8(), ("Part " + juce::String (p + 1) + " Mute").toRawUTF8(), false);
    addCableParameters (layout, VolcaDrumEngine::makePatchBay());
    return layout;
}

VolcaDrumProcessor::VolcaDrumProcessor() : MotionProcessor (product, stateType, createLayout(), juce::StringArray { "Part 1", "Part 2", "Part 3", "Part 4", "Part 5", "Part 6" })
{
    attach (engine.motionSequencer());
    std::vector<MotionKnob> turned;
    int next = 0;
    for (const auto& item : itemsOfKit())
    {
        kitValues[(size_t) next] = parameterPointer (item.id);
        kitParameters[(size_t) next++] = apvts.getParameter (item.id);
    }
    for (int l = 0; l < numLayers; ++l)
        for (int k = 0; k < numLayerKnobs; ++k)
            turned.push_back ({ layerId (l, layerKnobs[k].id), l, k });
    for (int p = 0; p < numParts; ++p)
    {
        turned.push_back ({ partId (p, "Send"), p, send });
        mutes[(size_t) p] = parameterPointer (partId (p, "Mute"));
    }
    for (int k = 0; k < numWaveKnobs; ++k)
        turned.push_back ({ waveKnobs[k].id, waveVoice, k });
    cacheMotionKnobs (turned);
    tempo = parameterPointer ("tempo");
    swing = parameterPointer ("swing");
    volume = parameterPointer ("volume");
    cacheCableParameters (engine.patchBay());

    for (int i = 0; i < numKits; ++i)
        kits[(size_t) i] = ownKit (i);
    playBeat ("Init", sequencer(), motion());
    for (int i = 0; i < numSequences; ++i)
        kitOf[(size_t) i] = i;
    for (auto& p : placesView)
        p = -1;
    showKit (kits[0]);
    captureDefaultState();
}

juce::AudioProcessorEditor* VolcaDrumProcessor::createEditor() { return new VolcaDrumEditor (*this); }
const std::vector<omega::FactoryPreset>& VolcaDrumProcessor::presetTable() const { return factoryPresets(); }

// ---- Audio thread

void VolcaDrumProcessor::readPanel()
{
    Settings s;
    Kit kit;
    for (size_t i = 0; i < kit.size(); ++i)
        kit[i] = kitValues[i]->load();
    s.setKit (kit);
    for (int p = 0; p < numParts; ++p)
        s.muted |= mutes[(size_t) p]->load() > 0.5f ? 1u << p : 0u;
    s.tempo = tempo->load();
    s.volume = volume->load();
    s.sequence = juce::jmin (chosenSequence(), numSequences - 1);
    s.steps = sequenceSettings();
    s.steps.shuffle = swing->load();
    s.steps.recordedKnobs = motion().isOn (s.sequence, 0) ? (1u << chance) - 1u : 0u; // MOTION OFF: nothing is written down either

    engine.setSettings (s);
    recordTurns();
    applyCables (engine.patchBay());
    if (const auto pressed = takePads(); pressed != 0)
        for (int p = 0; p < numParts; ++p)
            if ((pressed >> p & 1u) != 0)
                engine.play (p);
}

// The keys from C2 up play the six parts on any channel; as on the original, any other key plays its channel's part.
void VolcaDrumProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (handleClock (m))
        return;
    if (m.isAllNotesOff() || m.isAllSoundOff())
        return engine.silence();
    if (! m.isNoteOn())
        return;
    const int key = m.getNoteNumber() - firstPadNote;
    engine.play (juce::isPositiveAndBelow (key, numParts) ? key : m.getChannel() - 1, 0.25f + 0.75f * m.getFloatVelocity());
}

void VolcaDrumProcessor::endBlock()
{
    MotionProcessor::endBlock();
    struckView.fetch_or (engine.takeStruck(), std::memory_order_relaxed);
    const bool isPlaying = playingStep() >= 0;
    for (int p = 0; p < numParts; ++p)
        placesView[(size_t) p].store (isPlaying ? engine.sequencer().placeNow (p) : -1, std::memory_order_relaxed);
}

// ---- Kits and programs

Kit VolcaDrumProcessor::kitOnThePanel() const
{
    Kit kit;
    for (size_t i = 0; i < kit.size(); ++i)
        kit[i] = kitValues[i]->load();
    return kit;
}

void VolcaDrumProcessor::showKit (const Kit& kit)
{
    const ScopedLoad isNoTurn (*this);
    for (size_t i = 0; i < kit.size(); ++i)
        if (const float share = kitParameters[i]->convertTo0to1 (kit[i]); std::abs (share - kitParameters[i]->getValue()) > 1.0e-6f)
            kitParameters[i]->setValueNotifyingHost (share);
}

void VolcaDrumProcessor::loadKit (int index)
{
    Kit kit;
    {
        const juce::ScopedLock l (kitsLock);
        kit = kits[(size_t) index];
    }
    showKit (kit);
    kitOnPanel = index;
}

void VolcaDrumProcessor::saveKit (int index)
{
    const auto kit = kitOnThePanel();
    {
        const juce::ScopedLock l (kitsLock);
        kits[(size_t) index] = kit;
    }
    kitOnPanel = index;
    edited();
}

void VolcaDrumProcessor::loadProgram (int index)
{
    auto* p = apvts.getParameter ("sequence");
    p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
    loadKit (kitOfProgram (index));
}

void VolcaDrumProcessor::saveProgram (int index)
{
    if (index != shownSequence())
        copySequence (shownSequence(), index);
    kitOf[(size_t) index] = kitNow();
    auto* p = apvts.getParameter ("sequence");
    p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
    edited();
}

void VolcaDrumProcessor::copyPart (int from, int to)
{
    if (from == to)
        return;
    auto kit = kitOnThePanel();
    std::copy_n (kit.begin() + from * partSize, partSize, kit.begin() + to * partSize);
    showKit (kit);

    const int now = shownSequence();
    auto steps = sequencer().pattern (now);
    steps.hits[(size_t) to] = steps.hits[(size_t) from];
    steps.leftOut[(size_t) to] = steps.leftOut[(size_t) from];
    sequencer().setPattern (now, steps);
    for (int l = 0; l < layersPerPart; ++l)
        for (int lane = 0; lane < motion().numLanes(); ++lane)
            motion().setRow (now, layerOf (to, l), lane, motion().row (now, layerOf (from, l), lane));
    edited();
}

// ---- States and presets

void VolcaDrumProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), numParts);
    writeMotion (state, motion(), laneNames());

    // The kits that are not as a new instrument has them, and which one goes with each sequence.
    state.removeChild (state.getChildWithName (kitsType), nullptr);
    juce::ValueTree all (kitsType);
    all.setProperty (panelProperty, kitNow() + 1, nullptr);
    juce::StringArray programs;
    for (const auto& k : kitOf)
        programs.add (juce::String (k.load() + 1));
    all.setProperty (programsProperty, programs.joinIntoString (" "), nullptr);
    const juce::ScopedLock l (kitsLock);
    for (int i = 0; i < numKits; ++i)
        if (const auto text = textOf (kits[(size_t) i]); text != textOf (ownKit (i)))
        {
            juce::ValueTree one (kitType);
            one.setProperty (numberProperty, i + 1, nullptr);
            one.setProperty (valuesProperty, text, nullptr);
            all.appendChild (one, nullptr);
        }
    state.appendChild (all, nullptr);
}

void VolcaDrumProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, sequencer(), numParts);
    readMotion (state, motion(), laneNames());

    const auto all = state.getChildWithName (kitsType);
    kitOnPanel = juce::jlimit (0, numKits - 1, (int) all.getProperty (panelProperty, 1) - 1);
    const auto programs = juce::StringArray::fromTokens (all[programsProperty].toString(), " ", {});
    for (int i = 0; i < numSequences; ++i)
        kitOf[(size_t) i] = i < programs.size() ? juce::jlimit (0, numKits - 1, programs[i].getIntValue() - 1) : i;
    const juce::ScopedLock l (kitsLock);
    for (int i = 0; i < numKits; ++i)
        kits[(size_t) i] = ownKit (i);
    for (const auto& one : all)
    {
        const int index = (int) one[numberProperty] - 1;
        const auto values = juce::StringArray::fromTokens (one[valuesProperty].toString(), " ", {});
        if (juce::isPositiveAndBelow (index, numKits) && values.size() == kitSize)
            for (int v = 0; v < kitSize; ++v)
                kits[(size_t) index][(size_t) v] = kitParameters[(size_t) v]->convertFrom0to1 (kitParameters[(size_t) v]->convertTo0to1 (values[v].getFloatValue())); // within its range
    }
}

// Our presets are a kit and a beat; their numbers are the same.
void VolcaDrumProcessor::applyPresetExtras (const omega::FactoryPreset& preset)
{
    playBeat (preset.name, sequencer(), motion());
    for (int i = 0; i < numKits; ++i)
        if (juce::String (preset.name) == ownKitName (i))
        {
            showKit (ownKit (i));
            kitOnPanel = i;
            for (auto& k : kitOf)
                k = i;
        }
}
} // namespace omega::volcadrum
