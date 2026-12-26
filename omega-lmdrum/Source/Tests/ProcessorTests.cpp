// Unit tests for the LmDrum driven as a host drives it: stereo and mono outputs, the song's position, saved patterns.
// Also the family's only check of a stereo instrument in the shared plugin shell. Run by CTest.

#include "Plugin/LmDrumProcessor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::lmdrum;
constexpr double rate = 48000.0;
constexpr int block = 512;

struct Host : juce::AudioPlayHead
{
    double ppq = 0.0;
    bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (120.0);
        p.setIsPlaying (playing);
        return p;
    }
};

void set (LmDrumProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

std::unique_ptr<LmDrumProcessor> make (bool stereoHost = true)
{
    auto p = std::make_unique<LmDrumProcessor>();
    auto layout = p->getBusesLayout();
    layout.outputBuses.getReference (0) = stereoHost ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::mono();
    CHECK (p->setBusesLayout (layout));
    set (*p, "run", 0.0f);
    p->prepareToPlay (rate, block);
    return p;
}

// A note, then a quarter of a second.
juce::AudioBuffer<float> played (LmDrumProcessor& p, int note)
{
    juce::AudioBuffer<float> all (p.getTotalNumOutputChannels(), 24 * block);
    for (int b = 0; b < 24; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0 && note > 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, note, 1.0f), 100);
        juce::AudioBuffer<float> piece (all.getArrayOfWritePointers(), all.getNumChannels(), b * block, block);
        p.processBlock (piece, midi);
    }
    return all;
}

float level (const juce::AudioBuffer<float>& b, int channel) { return b.getRMSLevel (channel, 0, b.getNumSamples()); }

void panReachesTheHostsTwoSides()
{
    auto p = make();
    const auto middle = played (*p, 36);
    CHECK (level (middle, 0) > 0.01f);
    for (int i = 0; i < middle.getNumSamples(); ++i)
        CHECK (std::fabs (middle.getSample (0, i) - middle.getSample (1, i)) < 1.0e-6f);

    set (*p, "bassPan", -1.0f);
    played (*p, 0); // the slider glides over
    const auto left = played (*p, 36);
    CHECK (level (left, 0) > 1.1f * level (middle, 0) && level (left, 1) < 1.0e-4f * level (left, 0));
    set (*p, "bassPan", 1.0f);
    played (*p, 0);
    const auto right = played (*p, 36);
    CHECK (level (right, 1) > 1.1f * level (middle, 0) && level (right, 0) < 1.0e-4f * level (right, 1));

    // A mono output hears both sides, a drum in the middle at its own level.
    auto m = make (false);
    const auto mono = played (*m, 36);
    CHECK (mono.getNumChannels() == 1 && std::fabs (level (mono, 0) / level (middle, 0) - 1.0f) < 0.001f);
    set (*m, "bassPan", 1.0f);
    played (*m, 0);
    CHECK (std::fabs (level (played (*m, 36), 0) / (0.5f * level (right, 1)) - 1.0f) < 0.01f);
}

void followsTheSong()
{
    auto p = make();
    Host host;
    p->setPlayHead (&host);
    set (*p, "run", 1.0f);
    const auto stepAt = [&] (double ppq)
    {
        host.ppq = ppq;
        juce::AudioBuffer<float> b (2, block);
        juce::MidiBuffer midi;
        p->processBlock (b, midi);
        return p->playingStep();
    };
    CHECK (stepAt (0.0) == 0);
    CHECK (stepAt (9.25) == 5);  // step 38 of the song, of a pattern of 32
    CHECK (stepAt (1.75) == 7);
    p->setPlayHead (nullptr);
}

void patternsAreSaved()
{
    auto a = make();
    omega::DrumPattern mine;
    mine.length = 48;
    mine.stepsPerQuarter = 6;
    mine.hits[bass] = 0x8000f00f0001ull;
    mine.hits[claps] = 0x10ull;
    mine.soft[bass] = 0x1ull;
    a->sequencer().setPattern (20, mine);
    a->sequencer().setPattern (0, {});
    set (*a, "swing", 0.62f);
    set (*a, "clapsPan", 0.5f);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = make();
    CHECK (b->patternTitle (0) == "A-1  STUDIO POP");
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (b->sequencer().pattern (20) == mine);
    CHECK (b->sequencer().pattern (0) == omega::DrumPattern());
    CHECK (b->sequencer().pattern (1) == beats[1].pattern);
    CHECK (std::fabs (b->getState().getRawParameterValue ("swing")->load() - 0.62f) < 0.001f);
    CHECK (std::fabs (b->getState().getRawParameterValue ("clapsPan")->load() - 0.5f) < 0.001f);
    CHECK (b->patternTitle (20) == "B-5");
}
// The panel's own controls, and its window.
void panelControlsReachTheSound()
{
    auto p = make();
    p->hitPad (snare, LmDrumProcessor::loud);
    const float loud = level (played (*p, 0), 0);
    p->hitPad (snare, LmDrumProcessor::soft);
    const float soft = level (played (*p, 0), 0);
    CHECK (loud > 0.01f && soft > 0.1f * loud && soft < 0.4f * loud);
    CHECK (level (played (*p, 0), 0) < 0.01f * loud); // a click plays once
    p->hitPad (snare, LmDrumProcessor::faint);
    const float faint = level (played (*p, 0), 0);
    CHECK (faint > 0.02f * loud && faint < 0.6f * soft); // the snare's third level
    played (*p, 0);

    set (*p, "snareMute", 1.0f);
    CHECK (level (played (*p, 40), 0) < 0.01f * loud);
    set (*p, "snareMute", 0.0f);
    set (*p, "bassSolo", 1.0f);
    CHECK (level (played (*p, 40), 0) < 0.01f * loud && level (played (*p, 36), 0) > 0.01f);
    set (*p, "bassSolo", 0.0f);
    played (*p, 0);

    set (*p, "snareSend", 1.0f);
    set (*p, "filterOn", 1.0f);
    set (*p, "cutoff", 60.0f);
    played (*p, 0);
    CHECK (level (played (*p, 40), 0) < 0.3f * loud);

    set (*p, "voice", (float) cowbell);
    set (*p, "trigger", 1.0f);
    CHECK (level (played (*p, 0), 0) > 0.005f);

    std::unique_ptr<juce::AudioProcessorEditor> window (p->createEditor());
    auto* panel = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (panel != nullptr && panel->overlaps().isEmpty());
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    panReachesTheHostsTwoSides();
    followsTheSong();
    patternsAreSaved();
    panelControlsReachTheSound();
    std::printf (failures == 0 ? "All LmDrum processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
