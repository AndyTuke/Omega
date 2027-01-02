#include "Plugin/DrumMachineProcessor.h"

#include <Persistence/DrumPatternState.h>

namespace omega
{
namespace
{
// "bassMute" and its fellows.
juce::String switchId (const DrumChannel& c, const char* what) { return juce::String (c.id) + what; }

// An output for each of the mixer's channels that sounds.
juce::StringArray soundNames (const DrumMachineInfo& info)
{
    juce::StringArray names;
    for (int c = info.accentFirst ? 1 : 0; c < info.numChannels && info.sounds; ++c)
        names.add (info.channels[c].name);
    return names;
}
} // namespace

void DrumMachineProcessor::addDrumParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, const DrumMachineInfo& info)
{
    juce::StringArray patterns;
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        patterns.add (patternName (i));
    addChoice (layout, "pattern", "Pattern", patterns, 0);
    addToggle (layout, "run", "Play / Stop", true);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addToggle (layout, "record", "Record", false);
    if (info.playsPads)
        addToggle (layout, "click", "Click", false);
    addChoice (layout, "voice", "Voice", juce::StringArray (info.voiceNames, info.numVoices), info.firstVoice);
    addChoice (layout, "mode", info.playsPads ? "Pads Do" : "Keys Do", info.playsPads ? juce::StringArray { "Pattern", "Step", "Pads" } : juce::StringArray { "Pattern", "Step", "Song" }, 1);
    addChoice (layout, "stepRepeat", "Step Repeat", { "Off", "1", "2", "4", "8" }, 0);
    addChoice (layout, "noteRepeat", "Note Repeat", { "Off", "1", "2", "4", "8" }, 0);
    addToggle (layout, "trigger", "Trigger (hold)", false);
    addToggle (layout, "btnFill", "Autofill (press)", false);
    if (info.sounds)
    {
        addToggle (layout, "filterOn", "Filter", false);
        addChoice (layout, "filterType", "Filter Type", { "Low Pass", "High Pass" }, 0);
    }
    for (const char* what : { "Mute", "Solo", "Send" })
        for (int c = 0; c < info.numChannels && (info.sounds || what[1] != 'e'); ++c) // no Send
            addToggle (layout, switchId (info.channels[c], what).toRawUTF8(), (juce::String (info.channels[c].name) + " " + what).toRawUTF8(), false);
    juce::StringArray songNames;
    for (int i = 0; i < DrumSongs::maxSongs; ++i)
        songNames.add (juce::String (i + 1));
    addChoice (layout, "song", "Song", songNames, 0);
    addToggle (layout, "playSong", "Play Song", false);
}

DrumMachineProcessor::DrumMachineProcessor (const ProductInfo& product, const juce::Identifier& stateType, const DrumMachineInfo& machineInfo,
                                            const KnobSpec* knobSpecs, int numKnobs, juce::AudioProcessorValueTreeState::ParameterLayout layout)
    : SynthProcessor (product, stateType, std::move (layout), soundNames (machineInfo)), info (machineInfo)
{
    for (int i = 0; i < numKnobs; ++i)
        knobParameters.push_back (parameterPointer (knobSpecs[i].id));
    patternChoice = parameterPointer ("pattern");
    run = parameterPointer ("run");
    hostSync = parameterPointer ("hostSync");
    record = parameterPointer ("record");
    if (info.playsPads)
        click = parameterPointer ("click");
    chosenVoice = parameterPointer ("voice");
    stepRepeat = parameterPointer ("stepRepeat");
    noteRepeat = parameterPointer ("noteRepeat");
    trigger = parameterPointer ("trigger");
    song = parameterPointer ("song");
    playSong = parameterPointer ("playSong");
    if (info.sounds)
    {
        filterOn = parameterPointer ("filterOn");
        highPass = parameterPointer ("filterType");
    }
    for (int c = 0; c < info.numChannels; ++c)
    {
        const auto pointer = [&] (const char* what) { return parameterPointer (switchId (info.channels[c], what).toRawUTF8()); };
        channelSwitches.push_back ({ pointer ("Mute"), pointer ("Solo"), info.sounds ? pointer ("Send") : nullptr });
    }
    cacheButton ("btnFill");
}

int DrumMachineProcessor::selectedPattern() const noexcept { return choiceIn (patternChoice, DrumSequencer::numPatterns); }

void DrumMachineProcessor::setPattern (int index, const DrumPattern& p)
{
    sequencer().setPattern (index, p);
    patternChanged();
}

void DrumMachineProcessor::patternChanged()
{
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

juce::String DrumMachineProcessor::patternName (int index)
{
    return juce::String (index < 16 ? "A-" : "B-") + juce::String (index % 16 + 1);
}

juce::String DrumMachineProcessor::patternTitle (int index) const
{
    const auto beat = beatName (sequencer().pattern (index));
    return beat.isEmpty() ? patternName (index) : patternName (index) + "  " + beat.toUpperCase();
}

void DrumMachineProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), info.numVoices);
    writeDrumSongs (state, allSongs);
}

void DrumMachineProcessor::readExtraState (const juce::ValueTree& state) 
{
    readDrumPatterns (state, sequencer(), info.numVoices);
    readDrumSongs (state, allSongs);
}
} // namespace omega
