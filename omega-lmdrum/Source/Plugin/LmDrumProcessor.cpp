#include "Plugin/LmDrumProcessor.h"

#include "Plugin/LmDrumFactoryPresets.h"
#include "UI/LmDrumEditor.h"

#include <Persistence/DrumPatternState.h>

namespace omega::lmdrum
{
namespace
{
const juce::Identifier stateType { "OmegaLmDrum" };

// "bassMute" and its fellows.
juce::String switchId (int channel, const char* what) { return juce::String (channelNames[channel].id) + what; }
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout LmDrumProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);

    juce::StringArray patterns;
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        patterns.add (patternName (i));
    addChoice (layout, "pattern", "Pattern", patterns, 0);
    addToggle (layout, "run", "Play / Stop", false);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addToggle (layout, "record", "Record", false);
    addToggle (layout, "click", "Click", false);

    juce::StringArray voices;
    for (const auto* name : voiceNames)
        voices.add (name);
    addChoice (layout, "voice", "Voice", voices, bass);
    addChoice (layout, "mode", "Pads Do", { "Pattern", "Step", "Pads" }, 1);
    addChoice (layout, "stepRepeat", "Step Repeat", { "Off", "1", "2", "4", "8" }, 0);
    addChoice (layout, "noteRepeat", "Note Repeat", { "Off", "1", "2", "4", "8" }, 0);
    addToggle (layout, "trigger", "Trigger (hold)", false);
    addToggle (layout, "btnFill", "Autofill (press)", false);
    addToggle (layout, "filterOn", "Filter", false);
    addChoice (layout, "filterType", "Filter Type", { "Low Pass", "High Pass" }, 0);
    for (const char* what : { "Mute", "Solo", "Send" })
        for (int c = 0; c < numChannels; ++c)
            addToggle (layout, switchId (c, what).toRawUTF8(), (juce::String (channelNames[c].name) + " " + what).toRawUTF8(), false);

    return layout;
}

LmDrumProcessor::LmDrumProcessor() : SynthProcessor (product, stateType, createLayout())
{
    for (const auto& spec : knobSpecs)
        knobParameters.push_back (parameterPointer (spec.id));
    patternChoice = parameterPointer ("pattern");
    run = parameterPointer ("run");
    hostSync = parameterPointer ("hostSync");
    record = parameterPointer ("record");
    click = parameterPointer ("click");
    voice = parameterPointer ("voice");
    stepRepeat = parameterPointer ("stepRepeat");
    noteRepeat = parameterPointer ("noteRepeat");
    trigger = parameterPointer ("trigger");
    filterOn = parameterPointer ("filterOn");
    highPass = parameterPointer ("filterType");
    for (int c = 0; c < numChannels; ++c)
        channelSwitches.push_back ({ parameterPointer (switchId (c, "Mute").toRawUTF8()), parameterPointer (switchId (c, "Solo").toRawUTF8()),
                                     parameterPointer (switchId (c, "Send").toRawUTF8()) });
    cacheButton ("btnFill");
    captureDefaultState();
}

juce::AudioProcessorEditor* LmDrumProcessor::createEditor() { return new LmDrumEditor (*this); }

const std::vector<omega::FactoryPreset>& LmDrumProcessor::presetTable() const { return factoryPresets(); }

void LmDrumProcessor::readPanel()
{
    const auto on = [] (const std::atomic<float>* p) { return p->load() > 0.5f; };
    Settings s;
    for (size_t i = 0; i < knobParameters.size(); ++i)
        s.knobs[i] = knobParameters[i]->load();
    s.hostSync = on (hostSync) && canSyncToHost();
    s.run = mayRun (on (run), s.hostSync || engine.transport().isMidiClockActive());
    s.recording = on (record);
    s.click = on (click);
    s.filterOn = on (filterOn);
    s.highPass = on (highPass);
    s.trigger = on (trigger);
    s.chosen = juce::jlimit (0, numVoices - 1, juce::roundToInt (voice->load()));
    const auto repeats = [] (const std::atomic<float>* p)
    {
        const int choice = juce::jlimit (0, 4, juce::roundToInt (p->load()));
        return choice == 0 ? 0 : 1 << (choice - 1);
    };
    s.stepRepeat = repeats (stepRepeat);
    s.noteRepeat = repeats (noteRepeat);
    for (size_t c = 0; c < channelSwitches.size(); ++c)
    {
        s.muted |= (on (channelSwitches[c].mute) ? 1u : 0u) << c;
        s.soloed |= (on (channelSwitches[c].solo) ? 1u : 0u) << c;
        s.sent |= (on (channelSwitches[c].send) ? 1u : 0u) << c;
    }
    engine.sequencer().selectPattern (selectedPattern());
    engine.setSettings (s);
    pollPresses ([this] (int) { engine.fill(); });

    for (int hard = 0; hard < numStrengths; ++hard)
        if (const auto struck = pads[(size_t) hard].exchange (0, std::memory_order_relaxed); struck != 0)
            for (int v = 0; v < numVoices; ++v)
                if ((struck >> v & 1u) != 0)
                    engine.play (v, hard == loud ? 1.0f : hard == soft ? softVelocity : 0.28f); // -22 dB, as the loudness is its square
}

void LmDrumProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity()); // a drum rings until its memory ends, so note-offs mean nothing
    else if (m.isMidiClock())    engine.transport().midiClockPulse();
    else if (m.isMidiStart())    engine.midiStart();
    else if (m.isMidiContinue()) engine.transport().midiContinue();
    else if (m.isMidiStop())     engine.transport().midiStop();
}

void LmDrumProcessor::endBlock()
{
    stepView.store (engine.playingStep(), std::memory_order_relaxed);
    patternView.store (engine.sequencer().playingPattern(), std::memory_order_relaxed);
    sendView.store (engine.sentLevel() > 0.01f, std::memory_order_relaxed);
    fillView.store (engine.isFilling(), std::memory_order_relaxed);
}

// ---- Patterns

int LmDrumProcessor::selectedPattern() const noexcept
{
    return juce::jlimit (0, DrumSequencer::numPatterns - 1, juce::roundToInt (patternChoice->load()));
}

void LmDrumProcessor::setPattern (int index, const DrumPattern& p)
{
    engine.sequencer().setPattern (index, p);
    patternChanged();
}

void LmDrumProcessor::patternChanged()
{
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

juce::String LmDrumProcessor::patternName (int index)
{
    return juce::String (index < 16 ? "A-" : "B-") + juce::String (index % 16 + 1);
}

juce::String LmDrumProcessor::patternTitle (int index) const
{
    const auto now = engine.sequencer().pattern (index);
    for (const auto& b : beats)
        if (b.pattern == now)
            return patternName (index) + "  " + juce::String (b.name).toUpperCase();
    return patternName (index);
}

void LmDrumProcessor::writeExtraState (juce::ValueTree& state) const { writeDrumPatterns (state, engine.sequencer(), numVoices); }
void LmDrumProcessor::readExtraState (const juce::ValueTree& state) { readDrumPatterns (state, engine.sequencer(), numVoices); }
} // namespace omega::lmdrum
