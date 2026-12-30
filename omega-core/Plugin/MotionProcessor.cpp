#include "Plugin/MotionProcessor.h"

namespace omega
{
void MotionProcessor::addSequenceParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int numSequences)
{
    juce::StringArray numbers;
    for (int i = 1; i <= numSequences; ++i)
        numbers.add (juce::String (i));
    addChoice (layout, "sequence", "Sequence", numbers, 0);
    addToggle (layout, "run", "Play / Stop", true);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addToggle (layout, "record", "Record", false);
    addToggle (layout, "stepMode", "Step Mode", true);
    addChoice (layout, "syncRate", "Sync Pulse Every", { "Step", "2 Steps" }, 1);
}

void MotionProcessor::attach (MotionSequencer& s)
{
    machine = &s;
    sequence = parameterPointer ("sequence");
    run = parameterPointer ("run");
    hostSync = parameterPointer ("hostSync");
    record = parameterPointer ("record");
    syncRate = parameterPointer ("syncRate");
}

int MotionProcessor::shownSequence() const noexcept { return chosenSequence(); }

MotionSequencer::Settings MotionProcessor::sequenceSettings() noexcept
{
    MotionSequencer::Settings s;
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.run = mayRun (run->load() > 0.5f, machine->transport().isMidiClockActive());
    s.recording = record->load() > 0.5f;
    s.syncEverySecondStep = syncRate->load() > 0.5f;
    return s;
}

void MotionProcessor::cacheMotionKnobs (const juce::StringArray& ids)
{
    for (const auto& id : ids)
        knobs.push_back (apvts.getParameter (id));
    sharesSeen.assign (knobs.size(), 0.0f);
}

// A knob that has moved since the last block has been turned, but not when a preset or a project moved it.
void MotionProcessor::recordTurns() noexcept
{
    const auto loads = loadsFinished.load();
    const bool isTurn = seenAny && loads == loadsSeen;
    loadsSeen = loads;
    seenAny = true;
    for (std::size_t k = 0; k < knobs.size(); ++k)
        if (const float share = knobs[k]->getValue(); ! juce::exactlyEqual (share, sharesSeen[k]))
        {
            sharesSeen[k] = share;
            if (isTurn)
                machine->turn (0, (int) k, share);
        }
}

bool MotionProcessor::handleClock (const juce::MidiMessage& m) noexcept
{
    if (m.isMidiClock())         machine->transport().midiClockPulse();
    else if (m.isMidiStart())    machine->drums().midiStart();
    else if (m.isMidiContinue()) machine->transport().midiContinue();
    else if (m.isMidiStop())     machine->transport().midiStop();
    else return false;
    return true;
}
} // namespace omega
