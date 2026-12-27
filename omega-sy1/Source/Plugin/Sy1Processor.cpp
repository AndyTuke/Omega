#include "Plugin/Sy1Processor.h"
#include "Plugin/Sy1FactoryPresets.h"
#include "UI/Sy1Editor.h"

namespace omega::sy1
{
namespace
{
const juce::Identifier stateType { "OmegaSy1" };
constexpr int decayController = 80; // channel 1's, channel 2's is the next
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Sy1Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    for (int c = 0; c < numChannels; ++c)
    {
        const auto id = [c] (const char* name) { return channelId (c, name); };
        const auto name = [c] (const char* text) { return "Channel " + juce::String (c + 1) + " " + text; };
        addChoice (layout, id ("mode").toRawUTF8(), name ("Osc Mode").toRawUTF8(), { "A", "B", "C", "D", "E", "F" }, c == 0 ? modeSingle : modeFmNoise);
        addChoice (layout, id ("sweep").toRawUTF8(), name ("Sweep").toRawUTF8(), { "Up", "Off", "Down" }, sweepDown);
        addChoice (layout, id ("lfo").toRawUTF8(), name ("LFO Wave").toRawUTF8(), { "Square", "Off", "Triangle" }, lfoOff);
        addToggle (layout, id ("sampleHold").toRawUTF8(), name ("Sample and Hold").toRawUTF8(), false);
        addToggle (layout, id ("trig").toRawUTF8(), name ("Trig (press)").toRawUTF8(), false);
    }
    addChoice (layout, "midiNotes", "MIDI Notes", { "Drums", "Pitch" }, 0);
    addCableParameters (layout, Sy1Engine::makePatchBay());
    return layout;
}

Sy1Processor::Sy1Processor() : SynthProcessor (product, stateType, createLayout())
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));
    for (int c = 0; c < numChannels; ++c)
    {
        const auto pointer = [this, c] (const char* name) { return parameterPointer (channelId (c, name)); };
        switches[(size_t) c] = { pointer ("mode"), pointer ("sweep"), pointer ("lfo"), pointer ("sampleHold") };
        cacheButton (channelId (c, "trig").toRawUTF8());
    }
    midiNotes = parameterPointer ("midiNotes");
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

juce::AudioProcessorEditor* Sy1Processor::createEditor() { return new Sy1Editor (*this); }

const std::vector<omega::FactoryPreset>& Sy1Processor::presetTable() const { return factoryPresets(); }

Settings Sy1Processor::readSettings() const
{
    const auto choice = [] (const std::atomic<float>* p) { return juce::roundToInt (p->load()); };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t c = 0; c < switches.size(); ++c)
        s.channels[c] = { choice (switches[c].mode), choice (switches[c].sweep), choice (switches[c].lfo), choice (switches[c].sampleHold) != 0 };
    s.notesSetPitch = choice (midiNotes) != 0;
    return s;
}

void Sy1Processor::readPanel()
{
    engine.setSettings (readSettings());
    applyCables (engine.patchBay());
    pollPresses ([this] (int channel) { engine.hit (channel, 1.0f); });
}

void Sy1Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        engine.noteOn (m.getChannel(), m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isAllSoundOff())
        engine.choke();
    else if (m.isController())
    {
        const int channel = m.getControllerNumber() - decayController;
        if (channel >= 0 && channel < numChannels)
            engine.setDecayOffset (channel, (float) (m.getControllerValue() - 64) / 127.0f);
    }
}

void Sy1Processor::endBlock()
{
    for (int c = 0; c < numChannels; ++c)
    {
        soundLights[(size_t) c].store (engine.loudness (c) > 0.05f, std::memory_order_relaxed);
        lfoLights[(size_t) c].store (engine.lfoIsHigh (c), std::memory_order_relaxed);
    }
}
} // namespace omega::sy1
