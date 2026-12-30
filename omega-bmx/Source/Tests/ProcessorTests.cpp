// Unit tests for the Bmx driven as a host drives it: stereo and mono outputs, the song's position, saved patterns.
// Run by CTest.

#include "Plugin/BmxProcessor.h"
#include "UI/BmxPrint.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::bmx;
using omega::Loudness;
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

void set (BmxProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

std::unique_ptr<BmxProcessor> make (bool stereoHost = true)
{
    auto p = std::make_unique<BmxProcessor>();
    auto layout = p->getBusesLayout();
    layout.outputBuses.getReference (0) = stereoHost ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::mono();
    CHECK (p->setBusesLayout (layout));
    set (*p, "run", 0.0f);
    p->prepareToPlay (rate, block);
    return p;
}

// A note, then a quarter of a second.
juce::AudioBuffer<float> played (BmxProcessor& p, int note)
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
    mine.hits[bass3] = 0x8000f00f0001ull;
    mine.hits[claps] = 0x10ull;
    mine.soft[bass3] = 0x1ull;
    a->sequencer().setPattern (20, mine);
    a->sequencer().setPattern (0, {});
    set (*a, "swing", 0.62f);
    set (*a, "perc2Pan", 0.5f);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = make();
    CHECK (b->patternTitle (0) == "A-1  BLOCK PARTY");
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (b->sequencer().pattern (20) == mine);
    CHECK (b->sequencer().pattern (0) == omega::DrumPattern());
    CHECK (b->sequencer().pattern (1) == beats[1].pattern);
    CHECK (std::fabs (b->getState().getRawParameterValue ("swing")->load() - 0.62f) < 0.001f);
    CHECK (std::fabs (b->getState().getRawParameterValue ("perc2Pan")->load() - 0.5f) < 0.001f);
    CHECK (b->patternTitle (20) == "B-5");
}
// The panel's own controls, and its window.
void panelControlsReachTheSound()
{
    auto p = make();
    p->hitPad (snare3, BmxProcessor::loud);
    const float loud = level (played (*p, 0), 0);
    p->hitPad (snare3, BmxProcessor::soft);
    const float soft = level (played (*p, 0), 0);
    CHECK (loud > 0.01f && soft > 0.1f * loud && soft < 0.4f * loud);
    CHECK (level (played (*p, 0), 0) < 0.01f * loud); // a click plays once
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

    set (*p, "voice", (float) claps);
    set (*p, "trigger", 1.0f);
    CHECK (level (played (*p, 0), 1) > 0.005f); // the claps are on the right

    std::unique_ptr<juce::AudioProcessorEditor> window (p->createEditor());
    auto* panel = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (panel != nullptr && panel->overlaps().isEmpty());
}

// The mouse on the panel, at a place measured on the owner's picture.
struct Panel
{
    explicit Panel (BmxProcessor& p) : window (p.createEditor()) {}
    void click (float px, float py, bool right = false)
    {
        auto* content = window->getChildComponent (0);
        const auto at = print::spot (px, py);
        auto* target = content->getComponentAt (at);
        CHECK (target != nullptr && target != content);
        if (target == nullptr)
            return;
        const auto local = target->getLocalPoint (content, at).toFloat();
        const auto time = juce::Time::getCurrentTime();
        const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), local,
                                  right ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, target, target, time, local, time, 1, false);
        target->mouseDown (e);
        target->mouseUp (e);
    }
    void pad (int which, bool right = false) { click (print::columnX (which % 8), print::padRows[(size_t) (which / 8)], right); }

    std::unique_ptr<juce::AudioProcessorEditor> window;
};

void keysEditThePattern()
{
    constexpr float columns[] = { print::keyColumnX (0), print::keyColumnX (1), print::keyColumnX (2), print::keyColumnX (3), print::keyColumnX (4), print::keyColumnX (5),
                                  print::keyColumnX (6), print::keyColumnX (7) };
    struct Key { float x, y; };
    constexpr Key copy { columns[1], 526 }, erase { columns[2], 526 }, patt { columns[5], 526 }, step { columns[6], 526 }, padsMode { columns[7], 526 }, length { columns[4], 875 },
        sound { columns[5], 875 }, bank { columns[6], 875 }, forward { columns[7], 970 }, mute { columns[5], 970 }, down { 1708, 782 }, yes { 1404, 841 };
    auto p = make();
    auto& patterns = p->sequencer();
    const auto chosen = [&] { return (int) std::lround (p->getState().getRawParameterValue ("voice")->load()); };
    const auto isOn = [&] (const char* id) { return p->getState().getRawParameterValue (id)->load() > 0.5f; };
    set (*p, "pattern", 0.0f);
    omega::DrumPattern empty;
    empty.length = 40;
    p->setPattern (0, empty);
    Panel panel (*p);
    const auto click = [&panel] (Key k, bool secondary = false) { panel.click (k.x, k.y, secondary); };
    const auto at = [&] (int voice, int s) { return stepOf (patterns.pattern (p->selectedPattern()), voice, s); };

    // PADS: every pad plays, and chooses, the drum printed under it.
    click (padsMode);
    for (int row = 0; row < 3; ++row)
        for (int card = 0; card < numCards; ++card)
        {
            panel.pad (8 * row + card);
            CHECK (chosen() == padsPerCard * card + row);
        }
    CHECK (level (played (*p, 0), 0) > 0.01f);

    // SAMP and a pad choose a drum in STEP mode, without writing a step; the pads are steps again after it.
    click (step);
    const auto untouched = patterns.pattern (0);
    click (sound);
    panel.pad (16);
    CHECK (chosen() == bass3 && patterns.pattern (0) == untouched);
    panel.pad (23);
    CHECK (at (bass3, 23) == Loudness::loud);
    panel.pad (22, true);
    CHECK (at (bass3, 22) == Loudness::soft);

    // Another drum of the same card takes the step over; the arrows' step is where the last pad was.
    click (sound); // back to the steps
    click (down);  // the snare's first
    CHECK (chosen() == snare1);
    click (sound);
    panel.pad (8);
    CHECK (chosen() == bass2);
    panel.pad (23);
    CHECK (at (bass2, 23) == Loudness::loud && at (bass3, 23) == Loudness::off);
    click (sound);

    // The second page has steps 25 to 40.
    click (forward);
    panel.pad (0);
    CHECK (at (bass2, 24) == Loudness::loud);
    const auto kept = patterns.pattern (0);
    panel.pad (16); // step 41 is not in it
    CHECK (patterns.pattern (0) == kept);
    click (yes);
    CHECK (patterns.pattern (0) == kept); // as loud as it gets
    click (length);
    panel.pad (7);
    CHECK (patterns.lengthOf (0) == 32);

    // LENGTH reaches the third page, whose last pads are past the longest pattern there is.
    click (length);
    click (forward);
    panel.pad (3);
    CHECK (patterns.lengthOf (0) == 52);
    click (length);
    panel.pad (23);
    CHECK (patterns.lengthOf (0) == omega::DrumSequencer::maxSteps);
    click (length);
    click (forward); // round to the first page
    click (forward);
    panel.pad (7);
    CHECK (patterns.lengthOf (0) == 32);

    // A bank has 16 patterns: the third row of pads does nothing in PATT, and COPY waits for a pad that can take it.
    const auto mine = patterns.pattern (0);
    click (patt);
    panel.pad (20);
    CHECK (p->selectedPattern() == 0);
    click (copy);
    panel.pad (20);
    panel.pad (3);
    CHECK (p->selectedPattern() == 3 && patterns.pattern (3) == mine && patterns.pattern (4) == beats[4].pattern);
    click (bank);
    CHECK (p->selectedPattern() == 19);
    panel.pad (0);
    CHECK (p->selectedPattern() == 16);
    click (bank);
    panel.pad (3);

    // ERASE and a pad take one drum out, ERASE and a small key a whole card, ERASE twice everything.
    p->setStep (3, bass1, 1, Loudness::loud);
    p->setStep (3, claps, 2, Loudness::loud);
    click (erase);
    panel.pad (8);
    CHECK (patterns.pattern (3).hits[bass2] == 0 && patterns.pattern (3).hits[bass3] != 0 && patterns.pattern (3).hits[bass1] != 0);
    click (erase);
    panel.click (print::columnX (bassCard), print::assignKeyRow);
    CHECK (patterns.pattern (3).hits[bass1] == 0 && patterns.pattern (3).hits[bass3] == 0 && patterns.pattern (3).hits[claps] != 0);
    click (erase);
    click (erase);
    CHECK (patterns.pattern (3).hits[claps] == 0 && patterns.pattern (0) == mine);

    // A small key steps its knob through what it can turn, and back with a right-click. MUTE borrows it.
    const auto assigned = [&] { return (int) std::lround (p->getState().getRawParameterValue ("toms1Assign")->load()); };
    const Key small { print::columnX (toms1Card), print::assignKeyRow };
    for (const int want : { 1, 2, 3, 0 })
    {
        click (small);
        CHECK (assigned() == want);
    }
    click (small, true);
    CHECK (assigned() == 3);
    click (mute);
    click (small);
    CHECK (isOn ("toms1Mute") && assigned() == 3);
    click (small);
    click (mute);
    CHECK (! isOn ("toms1Mute"));
}

// The knob a small key has chosen is the one under the mouse, and it is the only one shown there.
void assignedKnobIsTheOneShown()
{
    auto p = make();
    Panel panel (*p);
    auto* content = panel.window->getChildComponent (0);
    juce::Component* before = nullptr;
    for (int i = 0; i < 4; ++i)
    {
        set (*p, "snareAssign", (float) i);
        const auto place = print::spot (print::columnX (snareCard), print::assignRow);
        int shown = 0;
        juce::Component* knob = nullptr;
        for (auto* child : content->getChildren())
            if (child->isVisible() && child->getBounds().contains (place) && child->getWidth() < 100)
            {
                ++shown;
                knob = child;
            }
        CHECK (shown == 1 && knob != before);
        before = knob;
    }
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    panReachesTheHostsTwoSides();
    followsTheSong();
    patternsAreSaved();
    panelControlsReachTheSound();
    keysEditThePattern();
    assignedKnobIsTheOneShown();
    std::printf (failures == 0 ? "All Bmx processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
