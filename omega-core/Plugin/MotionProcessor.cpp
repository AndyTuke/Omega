#include "Plugin/MotionProcessor.h"

namespace omega
{
void MotionProcessor::addSequenceParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int numSequences, bool startsWithSteps)
{
    juce::StringArray numbers;
    for (int i = 1; i <= numSequences; ++i)
        numbers.add (juce::String (i));
    addChoice (layout, "sequence", "Sequence", numbers, 0);
    addToggle (layout, "run", "Play / Stop", true);
    addToggle (layout, "hostSync", "Sync To Host", true);
    addToggle (layout, "record", "Record", false);
    addToggle (layout, "stepMode", "Step Mode", startsWithSteps);
    addChoice (layout, "syncRate", "Sync Pulse Every", { "Step", "2 Steps" }, 1);
}

void MotionProcessor::addWarpParameter (juce::AudioProcessorValueTreeState::ParameterLayout& layout) { addToggle (layout, "warp", "Warp Active Step", false); }
void MotionProcessor::addFluxParameters (juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    addToggle (layout, "flux", "Flux", false);
    addToggle (layout, "smooth", "Motion Smooth", true);
    addChoice (layout, "tempoDivide", "Tempo Divide", { "1/1", "1/2", "1/4" }, 0);
}

void MotionProcessor::addChainParameter (juce::AudioProcessorValueTreeState::ParameterLayout& layout, int numSequences)
{
    juce::StringArray names { "Off" };
    for (int i = 1; i <= numSequences; ++i)
        names.add ("To " + juce::String (i));
    addChoice (layout, "chain", "Chain", names, 0);
}

void MotionProcessor::attach (MotionSequencer& s)
{
    machine = &s;
    sequence = parameterPointer ("sequence");
    run = parameterPointer ("run");
    hostSync = parameterPointer ("hostSync");
    record = parameterPointer ("record");
    syncRate = parameterPointer ("syncRate");
    if (apvts.getParameter ("chain") != nullptr)
        chainTo = parameterPointer ("chain");
    if (apvts.getParameter ("flux") != nullptr)
    {
        flux = parameterPointer ("flux");
        smooth = parameterPointer ("smooth");
        divide = parameterPointer ("tempoDivide");
    }
    if (apvts.getParameter ("warp") != nullptr)
        warp = parameterPointer ("warp");
}

int MotionProcessor::shownSequence() const noexcept { return chosenSequence(); }

MotionSequencer::Settings MotionProcessor::sequenceSettings() noexcept
{
    if (chainTo != nullptr)
        if (const int from = chosenSequence(), to = juce::roundToInt (chainTo->load()) - 1; from != chainFrom || to != chainEnd)
        {
            chainFrom = from;
            chainEnd = to;
            std::array<int, DrumSequencer::maxSongParts> order {};
            int count = 0;
            if (to >= 0 && to != from)
                for (int i = from; count < (int) order.size(); i += to > from ? 1 : -1)
                {
                    order[(size_t) count++] = i;
                    if (i == to)
                        break;
                }
            machine->patterns().setSong ({ order.data(), (size_t) count });
        }
    MotionSequencer::Settings s;
    s.hostSync = hostSync->load() > 0.5f && canSyncToHost();
    s.run = mayRun (run->load() > 0.5f, machine->transport().isMidiClockActive());
    s.recording = record->load() > 0.5f;
    s.syncEverySecondStep = syncRate->load() > 0.5f;
    s.erasing = isErasing();
    if (flux != nullptr)
    {
        s.asPlayed = flux->load() > 0.5f;
        s.smooth = smooth->load() > 0.5f;
        s.divide = 1 << juce::roundToInt (divide->load());
    }
    s.warp = warp != nullptr && warp->load() > 0.5f;
    return s;
}

void MotionProcessor::cacheMotionKnobs (const std::vector<MotionKnob>& wanted)
{
    for (const auto& k : wanted)
        knobs.push_back ({ apvts.getParameter (k.id), k.voice, k.knob, 0.0f });
}

// A knob that has moved since the last block has been turned, but not when a preset or a project moved it.
void MotionProcessor::recordTurns() noexcept
{
    const auto loads = loadsFinished.load();
    const bool isTurn = seenAny && loads == loadsSeen;
    loadsSeen = loads;
    seenAny = true;
    for (auto& k : knobs)
        if (const float share = k.parameter->getValue(); ! juce::exactlyEqual (share, k.seen))
        {
            k.seen = share;
            if (isTurn)
                machine->turn (k.voice, k.knob, share);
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
