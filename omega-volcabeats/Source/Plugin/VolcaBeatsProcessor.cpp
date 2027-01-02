#include "Plugin/VolcaBeatsProcessor.h"

#include "Plugin/VolcaBeatsBeats.h"
#include "Plugin/VolcaBeatsFactoryPresets.h"
#include "UI/VolcaBeatsEditor.h"

#include <Persistence/DrumPatternState.h>
#include <Persistence/MotionState.h>

namespace omega::volcabeats
{
namespace
{
const juce::Identifier stateType { "OmegaVolcaBeats" };
const juce::StringArray& laneNames()
{
    static const juce::StringArray names { "time", "depth", "speed", "speedEnd" };
    return names;
}

juce::String timeText (float v) { const float s = stutterSeconds (v); return s < 0.0995f ? juce::String (1000.0f * s, 0) + " ms" : juce::String (s, 2) + " s"; }
float timeValue (const juce::String& t) { const float s = t.getFloatValue() * (t.contains ("ms") ? 0.001f : 1.0f); return s <= 0.0f ? 0.0f : std::log (s / 0.012f) / std::log (60.0f); }
juce::String speedText (float v) { const float s = (2.0f * v - 1.0f) * speedRange; return (s > 0.05f ? "+" : "") + juce::String (s, 1) + " st"; }
} // namespace

juce::String partId (int part, const char* what) { return "p" + juce::String (part + 1) + what; }
juce::String stutterId (int whose, const char* what) { return whose == allParts ? juce::String ("all") + what : partId (whose, what); }

juce::AudioProcessorValueTreeState::ParameterLayout VolcaBeatsProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addSequenceParameters (layout, numSequences);

    using Text = juce::String (*) (float);
    using Value = float (*) (const juce::String&);
    const auto add = [&layout] (const juce::String& id, const juce::String& name, float initially, Text text, Value value)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), initially,
                                                                 juce::AudioParameterFloatAttributes().withStringFromValueFunction ([text] (float v, int) { return text (v); }).withValueFromStringFunction (value)));
    };
    juce::StringArray parts;
    for (const auto* name : partNames)
        parts.add (name);
    addChoice (layout, "part", "Selected Part", parts, 0);
    for (int i = 0; i < numRecorded; ++i)
        add (partId (clap + i, "Speed"), parts[clap + i] + " Speed", 0.5f, speedText, [] (const juce::String& t) { return 0.5f + 0.5f * t.getFloatValue() / speedRange; });
    for (int i = 0; i < numStutters; ++i)
    {
        const auto name = i == allParts ? juce::String ("Global Stutter") : parts[i] + " Stutter";
        add (stutterId (i, "Time"), name + " Time", 0.5f, timeText, timeValue);
        add (stutterId (i, "Depth"), name + " Depth", 0.0f, [] (float v) { return juce::String (juce::roundToInt (100.0f * v)) + "%"; }, [] (const juce::String& t) { return t.getFloatValue() / 100.0f; });
    }
    for (int i = 0; i < numParts; ++i)
        addToggle (layout, partId (i, "Mute").toRawUTF8(), (parts[i] + " Mute").toRawUTF8(), false);
    addToggle (layout, "globalStutter", "Global Stutter", false);
    addToggle (layout, "recordStutter", "Motion Record Stutter", true);
    addToggle (layout, "recordSpeed", "Motion Record Speed", true);
    addCableParameters (layout, VolcaBeatsEngine::makePatchBay());
    return layout;
}

VolcaBeatsProcessor::VolcaBeatsProcessor() : MotionProcessor (product, stateType, createLayout(), juce::StringArray (partNames, (int) numParts))
{
    attach (engine.motionSequencer());
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    std::vector<MotionKnob> turned;
    for (int i = 0; i < numStutters; ++i)
    {
        times[(size_t) i] = parameterPointer (stutterId (i, "Time"));
        depths[(size_t) i] = parameterPointer (stutterId (i, "Depth"));
        turned.push_back ({ stutterId (i, "Time"), i, stutterTime });
        turned.push_back ({ stutterId (i, "Depth"), i, stutterDepth });
    }
    for (int i = 0; i < numRecorded; ++i)
    {
        speeds[(size_t) i] = parameterPointer (partId (clap + i, "Speed"));
        turned.push_back ({ partId (clap + i, "Speed"), clap + i, speed });
    }
    cacheMotionKnobs (turned);
    for (int i = 0; i < numParts; ++i)
        mutes[(size_t) i] = parameterPointer (partId (i, "Mute"));
    globalStutter = parameterPointer ("globalStutter");
    recordsStutter = parameterPointer ("recordStutter");
    recordsSpeed = parameterPointer ("recordSpeed");
    cacheCableParameters (engine.patchBay());
    playBeat ("Init", sequencer(), motion());
    captureDefaultState();
}

juce::AudioProcessorEditor* VolcaBeatsProcessor::createEditor() { return new VolcaBeatsEditor (*this); }
const std::vector<omega::FactoryPreset>& VolcaBeatsProcessor::presetTable() const { return factoryPresets(); }

// ---- Audio thread

void VolcaBeatsProcessor::readPanel()
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t i = 0; i < times.size(); ++i)
    {
        s.times[i] = times[i]->load();
        s.depths[i] = depths[i]->load();
    }
    for (size_t i = 0; i < speeds.size(); ++i)
        s.speeds[i] = speeds[i]->load();
    for (size_t i = 0; i < mutes.size(); ++i)
        s.muted |= mutes[i]->load() > 0.5f ? 1u << i : 0u;
    s.sequence = juce::jmin (chosenSequence(), numSequences - 1);
    s.stutterAll = globalStutter->load() > 0.5f;
    s.steps = sequenceSettings();
    s.steps.recordedKnobs = (recordsStutter->load() > 0.5f ? 1u << stutterTime | 1u << stutterDepth : 0u) | (recordsSpeed->load() > 0.5f ? 1u << speed : 0u);

    engine.setSettings (s);
    recordTurns();
    applyCables (engine.patchBay());
    if (const auto pressed = takePads(); pressed != 0)
        for (int p = 0; p < numParts; ++p)
            if ((pressed >> p & 1u) != 0)
                engine.play (p);
}

// The notes of the original's MIDI chart, and those most drum kits have for the same.
void VolcaBeatsProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (handleClock (m))
        return;
    if (m.isAllNotesOff() || m.isAllSoundOff())
        return engine.stopStutter();
    if (! m.isNoteOn())
        return;
    const int part = [note = m.getNoteNumber()]
    {
        switch (note)
        {
            case 35: case 36: return (int) kick;
            case 38: case 40: return (int) snare;
            case 41: case 43: case 45: return (int) loTom;
            case 47: case 48: case 50: return (int) hiTom;
            case 42: case 44: return (int) closedHat;
            case 46: return (int) openHat;
            case 39: return (int) clap;
            case 75: return (int) claves;
            case 67: case 68: return (int) agogo;
            case 49: case 57: return (int) crash;
            default: return -1;
        }
    }();
    engine.play (part, 0.25f + 0.75f * m.getFloatVelocity());
}

void VolcaBeatsProcessor::endBlock()
{
    MotionProcessor::endBlock();
    struckView.fetch_or (engine.takeStruck(), std::memory_order_relaxed);
}

// ---- States and presets

void VolcaBeatsProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), numParts);
    writeMotion (state, motion(), laneNames());
}

void VolcaBeatsProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, sequencer(), numParts);
    readMotion (state, motion(), laneNames());
}

void VolcaBeatsProcessor::applyPresetExtras (const omega::FactoryPreset& preset) { playBeat (preset.name, sequencer(), motion()); }
} // namespace omega::volcabeats
