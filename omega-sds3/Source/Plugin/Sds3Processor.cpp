#include "Plugin/Sds3Processor.h"
#include "Plugin/Sds3FactoryPresets.h"
#include "UI/Sds3Editor.h"

namespace omega::sds3
{
namespace
{
const juce::Identifier stateType { "OmegaSds3" };
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Sds3Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    for (int d = 0; d < numDrums; ++d)
    {
        const auto id = [d] (const char* name) { return drumId (d, name); };
        const auto name = [d] (const char* text) { return "Channel " + juce::String (d + 1) + " " + text; };
        addToggle (layout, id ("mic").toRawUTF8(), name ("Mic Trigger").toRawUTF8(), true);
        addChoice (layout, id ("bendDirection").toRawUTF8(), name ("Bend").toRawUTF8(), { "Up", "Down" }, 1);
        addToggle (layout, id ("lfo").toRawUTF8(), name ("LFO").toRawUTF8(), false);
        addToggle (layout, id ("run").toRawUTF8(), name ("Run").toRawUTF8(), false);
        addToggle (layout, id ("hit").toRawUTF8(), name ("Hit (press)").toRawUTF8(), false);
    }
    addChoice (layout, "lfoRange", "LFO Range", { "Slow", "Fast" }, 0);
    addChoice (layout, "lfoShape", "LFO Shape", { "Square", "Sine" }, 1);
    addToggle (layout, "lfoOn", "LFO", true);
    addToggle (layout, "runOn", "Run", true);

    addCableParameters (layout, Sds3Engine::makePatchBay());
    return layout;
}

Sds3Processor::Sds3Processor() : SynthProcessor (product, stateType, createLayout(), juce::StringArray { "Channel 1", "Channel 2", "Channel 3", "Channel 4" })
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));
    for (int d = 0; d < numDrums; ++d)
    {
        const auto pointer = [this, d] (const char* name) { return parameterPointer (drumId (d, name)); };
        drums[(size_t) d] = { pointer ("mic"), pointer ("bendDirection"), pointer ("lfo"), pointer ("run") };
        cacheButton (drumId (d, "hit").toRawUTF8());
    }
    lfoRange = parameterPointer ("lfoRange");
    lfoShape = parameterPointer ("lfoShape");
    lfoOn = parameterPointer ("lfoOn");
    runOn = parameterPointer ("runOn");
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

juce::AudioProcessorEditor* Sds3Processor::createEditor() { return new Sds3Editor (*this); }

const std::vector<omega::FactoryPreset>& Sds3Processor::presetTable() const { return factoryPresets(); }

Settings Sds3Processor::readSettings() const
{
    const auto on = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    for (size_t d = 0; d < drums.size(); ++d)
        s.drums[d] = { on (drums[d].mic), on (drums[d].bendDirection), on (drums[d].lfo), on (drums[d].run) };
    s.lfoFast = on (lfoRange);
    s.lfoSine = on (lfoShape);
    s.lfoOn = on (lfoOn);
    s.runOn = on (runOn);
    return s;
}

void Sds3Processor::readPanel()
{
    engine.setSettings (readSettings());
    applyCables (engine.patchBay());
    pollPresses ([this] (int drum) { engine.hit (drum, 1.0f); });
}

void Sds3Processor::handleMidi (const juce::MidiMessage& message)
{
    if (message.isNoteOn())                     engine.noteOn (message.getNoteNumber(), message.getFloatVelocity());
    else if (message.isSustainPedalOn())        engine.setDecayKill (true);
    else if (message.isSustainPedalOff())       engine.setDecayKill (false);
    else if (message.isAllSoundOff())           engine.choke();
}

void Sds3Processor::endBlock()
{
    for (int d = 0; d < numDrums; ++d)
        drumLights[(size_t) d].store (engine.drumLevel (d) > 0.05f, std::memory_order_relaxed);
    lfoLight.store (engine.lfoValue() > 0.0f, std::memory_order_relaxed);
}
} // namespace omega::sds3
