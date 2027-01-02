#include "Plugin/Rd78Processor.h"
#include "Plugin/Rd78FactoryPresets.h"
#include "UI/Rd78Editor.h"

namespace omega::rd78
{
namespace
{
const juce::Identifier stateType { "OmegaRd78" };
constexpr const char* placeNames[numPlaces] = { "Bass Drum", "Snare Drum", "Rim Shot", "Clap", "Hi-Hat", "Cymbal", "Maracas", "Clave / Tambourine",
                                                "High Bongo / Guiro", "Low Bongo / Metallic Beat", "Low Conga / Cow Bell", "Accent" };
juce::String switchId (int i) { return "instrument" + juce::String (firstSwitched + i + 1); }
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout Rd78Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    juce::StringArray rhythmNames;
    for (const auto& r : rhythms)
        rhythmNames.add (r.name);
    addChoice (layout, "rhythm", "Rhythm", rhythmNames, 22);
    addChoice (layout, "mode", "Mode", { "Rhythm", "Pattern Play", "Pattern Write", "Track Play", "Track Write" }, playRhythm);
    addChoice (layout, "instrument", "Instrument", juce::StringArray (placeNames, numPlaces), 0);
    for (int i = 0; i < numInstrumentSwitches; ++i)
    {
        const auto& p = places[(size_t) (firstSwitched + i)];
        const auto name = "Instrument " + juce::String (firstSwitched + i + 1);
        addChoice (layout, switchId (i).toRawUTF8(), name.toRawUTF8(), { voiceName (p.voice), voiceName (p.other) }, 0);
    }
    addChoice (layout, "variation", "Variation",
               { "Off", "Rhythm", "Break", "Fill In 1", "Fill In 2", "Fill In 3", "Fill In 4", "Fill In 5", "Fill In 6", "Fill In 7", "Rolling High Bongo", "Rolling Snare" }, variationOff);
    addChoice (layout, "variationAuto", "Variation Switch", { "Manual", "Auto" }, 1);
    addChoice (layout, "variationEvery", "Variation Measure", { "2 bars", "4 bars", "8 bars", "12 bars", "16 bars" }, 1);
    addChoice (layout, "fadeIn", "Fade In", { "Off", "Short", "Long" }, fadeOff);
    addChoice (layout, "fadeOut", "Fade Out", { "Off", "Short", "Long" }, fadeOff);
    addStepParameters (layout);
    addToggle (layout, "btnManual", "Manual Variation (press)", false);
    for (int i = 0; i < numMutes; ++i)
        addToggle (layout, muteId (i).toRawUTF8(), ("Mute " + juce::String (voiceName (mutedBy[(size_t) i]))).toRawUTF8(), false);

    addCableParameters (layout, Rd78Engine::makePatchBay());
    return layout;
}

Rd78Processor::Rd78Processor() : RhythmBoxProcessor (product, stateType, createLayout(),
                                                       juce::StringArray { "Bass Drum", "Snare Drum", "Rim Shot", "Clap", "Hi-Hat", "Cymbal", "Maracas", "Claves", "Cow Bell", "High Bongo", "Low Bongo", "Low Conga", "Tambourine", "Guiro", "Metallic Beat", "Long Guiro" })
{
    for (size_t i = 0; i < knobParameters.size(); ++i)
        knobParameters[i] = parameterPointer (knobSpecs[i].id);
    for (int i = 0; i < numInstrumentSwitches; ++i)
        instrumentSwitches[(size_t) i] = parameterPointer (switchId (i).toRawUTF8());
    for (int i = 0; i < numMutes; ++i)
        mutes[(size_t) i] = parameterPointer (muteId (i).toRawUTF8());
    rhythm = parameterPointer ("rhythm");
    mode = parameterPointer ("mode");
    instrument = parameterPointer ("instrument");
    variation = parameterPointer ("variation");
    variationAuto = parameterPointer ("variationAuto");
    every = parameterPointer ("variationEvery");
    fadeIn = parameterPointer ("fadeIn");
    fadeOut = parameterPointer ("fadeOut");
    cacheStepParameters();
    cacheButton ("btnManual");
    cacheCableParameters (engine.patchBay());
    captureDefaultState();
}

juce::AudioProcessorEditor* Rd78Processor::createEditor() { return new Rd78Editor (*this); }

const std::vector<omega::FactoryPreset>& Rd78Processor::presetTable() const { return factoryPresets(); }

int Rd78Processor::chosen() const noexcept
{
    const int place = choiceIn (instrument, numPlaces), which = place - firstSwitched;
    const auto& p = places[(size_t) place];
    return which >= 0 && which < numInstrumentSwitches && isOn (instrumentSwitches[(size_t) which]) ? p.other : p.voice;
}

void Rd78Processor::readPanel()
{
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.mode = songMode() == SongMode::none ? choiceIn (mode, numModes) : (int) playPattern;
    s.rhythm = choiceIn (rhythm, numRhythms);
    s.pattern = selectedPattern();
    s.voice = chosen();
    for (size_t i = 0; i < mutes.size(); ++i)
        s.muted |= (isOn (mutes[i]) ? 1u : 0u) << i;
    s.variation = choiceIn (variation, numVariations);
    s.variationAuto = isOn (variationAuto);
    s.every = choiceIn (every, (int) variationBars.size());
    s.fadeIn = choiceIn (fadeIn, numFadeTimes);
    s.fadeOut = choiceIn (fadeOut, numFadeTimes);
    readSteps (s, engine.transport().isMidiClockActive());
    engine.setSettings (s);
    applyCables (engine.patchBay());
    pollPresses ([this] (int which) { which != 0 ? engine.vary() : songMode() == SongMode::none ? engine.tap() : leapToSign(); });
}

void Rd78Processor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        engine.noteOn (m.getNoteNumber(), m.getFloatVelocity()); // every voice dies away by itself, so note-offs mean nothing
    else
        sendClockTo (engine, m);
}

void Rd78Processor::endBlock()
{
    publish (engine);
    varyingView.store (engine.isVarying(), std::memory_order_relaxed);
}
} // namespace omega::rd78
