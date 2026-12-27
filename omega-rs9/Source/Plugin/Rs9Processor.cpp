#include "Plugin/Rs9Processor.h"

#include "Plugin/Rs9FactoryPresets.h"
#include "UI/Rs9Editor.h"

namespace omega::rs9
{
namespace
{
constexpr int plainVelocity = 100, accentVelocity = 127;
}

juce::AudioProcessorValueTreeState::ParameterLayout Rs9Processor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    addKnobParameters (layout, knobSpecs, numKnobs);
    addDrumParameters (layout, machineInfo);
    addChoice (layout, "fill", "Auto Fill Plays", { "1", "2", "3", "4" }, 0);
    addChoice (layout, "syncRate", "Sync In Rate", { "1 a Step", "2 PPQ", "24 PPQ", "48 PPQ" }, 0);
    juce::StringArray times, channels;
    for (const auto& t : triggerTimes)
        times.add (t.name);
    addChoice (layout, "triggerTime", "Trigger Time", times, usualTriggerTime);
    addToggle (layout, "cvPlay", "Play Recorded CV", true);
    for (int c = 1; c <= 16; ++c)
        channels.add (juce::String (c));
    addChoice (layout, "midiChannel", "MIDI Out Channel", channels, 9);
    addCableParameters (layout, Rs9Engine::makePatchBay());
    return layout;
}

Rs9Processor::Rs9Processor() : DrumMachineProcessor (product, "OmegaRs9", machineInfo, knobSpecs, numKnobs, createLayout())
{
    fillChoice = parameterPointer ("fill");
    syncRate = parameterPointer ("syncRate");
    triggerTime = parameterPointer ("triggerTime");
    cvPlay = parameterPointer ("cvPlay");
    midiChannel = parameterPointer ("midiChannel");
    cacheCableParameters (engine.patchBay());
    for (int i = 0; i < DrumSequencer::numPatterns; ++i)
        sequencer().setPattern (i, startingPattern (i));
    captureDefaultState();
}

void Rs9Processor::prepareEngine (double engineSampleRate)
{
    engine.prepare (engineSampleRate);
    playing.fill ({});
}

void Rs9Processor::readPanel()
{
    const auto choice = [] (const std::atomic<float>* p, int last) { return juce::jlimit (0, last, juce::roundToInt (p->load())); };
    Settings s;
    s.fill = choice (fillChoice, 3);
    s.syncRate = choice (syncRate, 3);
    s.triggerTime = choice (triggerTime, (int) triggerTimes.size() - 1);
    s.playsCv = choice (cvPlay, 1) != 0;
    channel = choice (midiChannel, 15) + 1;
    applyCables (engine.patchBay());
    readPanelInto (engine, s);
}

omega::StereoSample Rs9Processor::tickEngine() noexcept
{
    engine.tick();
    for (int t = 0; t < numTracks; ++t)
    {
        const auto& sent = engine.sent (t);
        auto& now = playing[(size_t) t];
        const bool isNew = sent.strike != now.strike;
        if (now.note >= 0 && (isNew || ! engine.isHigh (t)))
        {
            sendNote (now.channel, now.note, false);
            now.note = -1;
        }
        if (isNew)
        {
            now = { sent.note, channel, sent.strike };
            if (sent.note >= 0)
                sendNote (channel, sent.note, true, sent.accented ? accentVelocity : plainVelocity);
        }
    }
    return {};
}

void Rs9Processor::endBlock()
{
    publish (engine);
    triggerView.store (engine.isFollowingTrigger(), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* Rs9Processor::createEditor() { return new Rs9Editor (*this); }

const std::vector<omega::FactoryPreset>& Rs9Processor::presetTable() const { return factoryPresets(); }

juce::String Rs9Processor::beatName (const DrumPattern& p) const
{
    for (const auto& b : beats)
        if (b.pattern == p)
            return b.name;
    return {};
}
} // namespace omega::rs9
