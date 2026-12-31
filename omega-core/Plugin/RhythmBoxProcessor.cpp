#include "Plugin/RhythmBoxProcessor.h"

#include <Persistence/DrumPatternState.h>

namespace omega
{
void RhythmBoxProcessor::addStepParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    juce::StringArray patterns;
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        patterns.add (patternName (i));
    addChoice (layout, "pattern", "Pattern", patterns, 0);
    addToggle (layout, "run", "Start / Stop", true);
    addChoice (layout, "sync", "Sync", { "Internal", "MIDI", "USB", "Trigger" }, syncMidi);
    addChoice (layout, "syncRate", "Sync In Rate", { "1 a step", "2 a quarter", "24 a quarter", "48 a quarter" }, 0);
    addToggle (layout, "btnTap", "Tap (press)", false);
}

void RhythmBoxProcessor::cacheStepParameters()
{
    patternChoice = parameterPointer ("pattern");
    run = parameterPointer ("run");
    sync = parameterPointer ("sync");
    syncRate = parameterPointer ("syncRate");
    cacheButton ("btnTap");
}

int RhythmBoxProcessor::selectedPattern() const noexcept { return choiceIn (patternChoice, DrumSequencer::numPatterns); }

void RhythmBoxProcessor::setPattern (int index, const DrumPattern& p)
{
    sequencer().setPattern (index, p);
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

void RhythmBoxProcessor::toggleStep (int index, int step)
{
    setChosenStep (index, step, (chosenSteps (pattern (index)) >> step & 1) == 0);
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

juce::String RhythmBoxProcessor::patternName (int index)
{
    return juce::String (index < 16 ? "I-" : "II-") + juce::String (index % 16 + 1);
}

juce::String RhythmBoxProcessor::patternTitle (int index) const
{
    const auto rhythm = rhythmName (pattern (index));
    return rhythm.isEmpty() ? patternName (index) : patternName (index) + "  " + rhythm.toUpperCase();
}

void RhythmBoxProcessor::leapToSign() noexcept
{
    if (const int sign = allSongs.sign (songNow()); sign >= 0 && songMode() == SongMode::play)
        sequencer().leapToSongPart (sign);
}

void RhythmBoxProcessor::writeExtraState (juce::ValueTree& state) const
{
    writeDrumPatterns (state, sequencer(), numVoices());
    writeDrumSongs (state, allSongs);
}

void RhythmBoxProcessor::readExtraState (const juce::ValueTree& state)
{
    readDrumPatterns (state, sequencer(), numVoices());
    readDrumSongs (state, allSongs);
}
} // namespace omega
