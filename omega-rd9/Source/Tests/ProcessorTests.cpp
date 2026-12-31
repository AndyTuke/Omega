// Unit tests for the RD-9 driven as a host drives it: the song's position, saved patterns, the panel's keys under the mouse.
// Run by CTest.

#include "Plugin/Rd9Processor.h"
#include "UI/Rd9Print.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::rd9;
constexpr double rate = 48000.0;
constexpr int block = 512;

struct Host : juce::AudioPlayHead
{
    double ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (120.0);
        p.setIsPlaying (true);
        return p;
    }
};

void set (Rd9Processor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}
int read (Rd9Processor& p, const juce::String& id) { return (int) std::lround (p.getState().getRawParameterValue (id)->load()); }

std::unique_ptr<Rd9Processor> make()
{
    auto p = std::make_unique<Rd9Processor>();
    set (*p, "run", 0.0f);
    p->prepareToPlay (rate, block);
    return p;
}

// A note, then a quarter of a second: how loud it was.
float played (Rd9Processor& p, int note, float velocity = 0.7f)
{
    juce::AudioBuffer<float> all (2, 24 * block);
    for (int b = 0; b < 24; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0 && note > 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, note, velocity), 100);
        juce::AudioBuffer<float> piece (all.getArrayOfWritePointers(), 2, b * block, block);
        p.processBlock (piece, midi);
    }
    for (int i = 0; i < all.getNumSamples(); ++i)
        CHECK (juce::exactlyEqual (all.getSample (0, i), all.getSample (1, i)));
    return all.getRMSLevel (0, 0, all.getNumSamples());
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
    CHECK (stepAt (9.25) == 5); // step 38 of the song, of a pattern of 32
    CHECK (stepAt (1.75) == 7);
    p->setPlayHead (nullptr);
}

void patternsAreSaved()
{
    auto a = make();
    omega::DrumPattern mine;
    mine.length = 48;
    mine.stepsPerQuarter = 6;
    mine.hits[bassDrum] = 0x8000f00f0001ull;
    mine.hits[accent] = 0x10ull;
    mine.soft[bassDrum] = 0x1ull; // an accent of its own
    mine.maybe[bassDrum] = 0x1ull;
    mine.flam[bassDrum] = 0x8000ull;
    mine.often[bassDrum] = 0xf0000ull;
    mine.lengths[ride] = 7;
    a->sequencer().setPattern (20, mine);
    a->sequencer().setPattern (0, {});
    set (*a, "swing", 0.31f);
    set (*a, "bassPitch", 0.8f);
    set (*a, "fill", 2.0f);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = make();
    CHECK (b->patternTitle (0) == "A-1  WAREHOUSE");
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (b->sequencer().pattern (20) == mine);
    CHECK (b->sequencer().pattern (0) == omega::DrumPattern());
    CHECK (b->sequencer().pattern (1) == beats[1].pattern);
    CHECK (std::fabs (b->getState().getRawParameterValue ("swing")->load() - 0.31f) < 0.001f);
    CHECK (std::fabs (b->getState().getRawParameterValue ("bassPitch")->load() - 0.8f) < 0.001f && read (*b, "fill") == 2);
    CHECK (b->patternTitle (20) == "B-5");
}

void panelControlsReachTheSound()
{
    auto p = make();
    p->hitPad (snare, Rd9Processor::loud);
    const float plain = played (*p, 0);
    CHECK (plain > 0.003f);
    played (*p, 0);
    CHECK (played (*p, 0) < 0.01f * plain); // a click plays once
    set (*p, "snareMute", 1.0f);
    CHECK (played (*p, 38) < 0.01f * plain);
    set (*p, "snareMute", 0.0f);
    set (*p, "bassSolo", 1.0f);
    CHECK (played (*p, 38) < 0.01f * plain && played (*p, 36) > 0.003f);
    set (*p, "bassSolo", 0.0f);
    played (*p, 0);
    played (*p, 0);

    set (*p, "snareSend", 1.0f);
    set (*p, "filterOn", 1.0f);
    set (*p, "cutoff", 60.0f);
    played (*p, 0);
    CHECK (played (*p, 38) < 0.5f * plain);

    set (*p, "voice", (float) ride);
    set (*p, "trigger", 1.0f);
    CHECK (played (*p, 0) > 0.003f);

    std::unique_ptr<juce::AudioProcessorEditor> window (p->createEditor());
    auto* panel = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (panel != nullptr && panel->overlaps().isEmpty());
}

// The mouse on the panel, at a place measured on the owner's picture.
struct Panel
{
    explicit Panel (Rd9Processor& p) : window (p.createEditor()) {}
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
    void step (int which, bool right = false) { click (print::stepX (which), print::stepRow, right); }
    void select (int voice, bool right = false) { click (print::keys[(size_t) voice].x, print::keys[(size_t) voice].y, right); }

    std::unique_ptr<juce::AudioProcessorEditor> window;
};

void keysEditThePattern()
{
    struct Key { float x, y; };
    constexpr Key copy { 216, 518 }, erase { 300, 518 }, patternMode { 258, 611 }, stepMode { 369, 611 }, sync { 131, 694 }, dataMode { 646, 819 }, back { 944, 819 }, length { 1038, 819 },
        forward { 1132, 819 }, two { 1313, 819 }, four { 1390, 819 }, noteRepeat { 1621, 819 }, mute { 1853, 772 }, settings { 1853, 899 };
    enum { poly = 6, rand = 7, prob = 8, flamKey = 9, rpt = 10, eighthTriplets = 12, sixteenths = 13 };
    auto p = make();
    auto& patterns = p->sequencer();
    set (*p, "pattern", 0.0f);
    omega::DrumPattern empty;
    empty.length = 32;
    p->setPattern (0, empty);
    Panel panel (*p);
    const auto click = [&panel] (Key k, bool secondary = false) { panel.click (k.x, k.y, secondary); };
    const auto now = [&] { return patterns.pattern (p->selectedPattern()); };

    // Every drum's key chooses its own drum, and plays it with the other button.
    for (int v = 0; v < numVoices; ++v)
    {
        panel.select (v);
        CHECK (read (*p, "voice") == v);
    }
    CHECK (played (*p, 0) < 1.0e-4f);
    panel.select (bassDrum, true);
    CHECK (played (*p, 0) > 0.003f);

    // Steps: on, accented, off, and on the second page.
    panel.step (0);
    panel.step (4);
    CHECK (now().hits[bassDrum] == 0x11ull && now().soft[bassDrum] == 0);
    panel.step (4);
    CHECK (now().hits[bassDrum] == 0x11ull && now().soft[bassDrum] == 0x10ull);
    panel.step (4);
    CHECK (now().hits[bassDrum] == 0x1ull && now().soft[bassDrum] == 0);
    click (forward);
    panel.step (15);
    CHECK (now().hits[bassDrum] == 0x80000001ull);
    click (forward); // round to the first page again
    panel.select (accent);
    panel.step (8);
    CHECK (now().hits[accent] == 0x100ull);
    panel.step (8);
    CHECK (now().hits[accent] == 0); // ACCENT's own steps are only on or off

    // LENGTH can go beyond what there is.
    click (length);
    click (forward);
    click (forward);
    panel.step (7);
    CHECK (now().length == 40);
    click (length);
    click (back);
    click (back);
    panel.step (15);
    CHECK (now().length == 16);

    // SETTINGS: marks stay until it is pressed again, on the drum chosen, and put a hit where there was none.
    panel.select (snare);
    click (settings);
    panel.step (prob);
    panel.step (2);
    CHECK (now().hits[snare] == 0x4ull && now().maybe[snare] == 0x4ull);
    panel.select (ride);
    panel.step (3);
    CHECK (now().maybe[ride] == 0x8ull);
    panel.step (3);
    CHECK (now().maybe[ride] == 0 && now().hits[ride] == 0x8ull);
    click (settings);
    panel.step (3); // a plain step again: accented, then off
    panel.step (3);
    CHECK (now().hits[ride] == 0);
    click (settings);
    panel.step (flamKey);
    panel.step (5);
    CHECK (now().flam[ride] == 0x20ull);
    click (settings);
    click (settings);
    panel.step (rpt);
    click (four);
    panel.step (5);
    CHECK (now().often[ride] == 0x20ull && now().twice[ride] == 0 && read (*p, "stepRepeat") == 0);
    click (settings);
    click (settings);
    panel.step (poly);
    panel.step (6);
    CHECK (now().lengths[ride] == 7 && now().length == 16);
    click (settings);
    panel.step (9); // beyond the drum's own round
    CHECK (now().hits[ride] == 0x20ull);
    click (settings);
    panel.step (eighthTriplets);
    CHECK (now().stepsPerQuarter == 3);
    click (settings);
    panel.step (sixteenths);
    CHECK (now().stepsPerQuarter == 4);
    panel.select (closedHat);
    click (settings);
    panel.step (rand);
    CHECK (now().hits[closedHat] != 0 && now().hits[ride] == 0x20ull);

    // The 1 2 4 8 keys set the repeat whose key was pressed last.
    click (two);
    CHECK (read (*p, "stepRepeat") == 2 && read (*p, "noteRepeat") == 0);
    click (noteRepeat);
    click (four);
    CHECK (read (*p, "stepRepeat") == 2 && read (*p, "noteRepeat") == 3);
    click (four);
    CHECK (read (*p, "noteRepeat") == 0);

    // PATTERN mode, the other bank, COPY, and which fill plays.
    const auto mine = now();
    click (copy);
    click (forward);
    panel.step (3);
    CHECK (p->selectedPattern() == 19 && now() == mine && patterns.pattern (3) == beats[3].pattern);
    click (patternMode);
    panel.step (5);
    CHECK (p->selectedPattern() == 21);
    panel.step (14, true);
    CHECK (p->selectedPattern() == 21 && read (*p, "fill") == 2);
    click (back);
    CHECK (p->selectedPattern() == 5);
    click (stepMode);

    // MUTE borrows the SELECT keys; ERASE takes one drum, or everything.
    p->setPattern (5, mine);
    click (mute);
    panel.select (snare);
    CHECK (read (*p, "snareMute") == 1 && read (*p, "voice") == closedHat);
    click (mute);
    click (erase);
    panel.select (ride);
    CHECK (now().hits[ride] == 0 && now().lengths[ride] == 0 && now().hits[snare] != 0);
    click (erase);
    click (erase);
    CHECK (now().hits[snare] == 0 && now().length == 16);

    const int synced = read (*p, "hostSync");
    click (sync);
    CHECK (read (*p, "hostSync") == 1 - synced);
    click (dataMode);
}

// A song as the original writes one: PATTERN, AUTO SCROLL, RECORD, then a step key for each pattern.
void songsAreWrittenAndPlayed()
{
    struct Key { float x, y; };
    constexpr Key copy { 216, 518 }, erase { 300, 518 }, songMode { 147, 611 }, patternMode { 258, 611 }, scroll { 850, 794 }, back { 944, 819 }, forward { 1132, 819 }, record { 145, 927 };
    auto p = make();
    omega::DrumPattern bar;
    p->setPattern (17, bar);
    Panel panel (*p);
    const auto click = [&panel] (Key k, bool secondary = false) { panel.click (k.x, k.y, secondary); };
    auto& songs = p->songs();
    click (songMode);
    panel.step (2);
    CHECK (read (*p, "song") == 2);
    click (patternMode);
    set (*p, "pattern", 0.0f);
    click (scroll);
    click (record);
    CHECK (read (*p, "playSong") == 1);
    panel.step (0);
    panel.step (0); // the same again: twice
    panel.step (5);
    CHECK (songs.numParts (2) == 2 && songs.length (2) == 3 && songs.part (2, 0).times == 2 && songs.pattern (2, 2) == 5);
    click (erase);
    CHECK (songs.length (2) == 2);
    click (forward, true); // the other sixteen
    panel.step (1);
    CHECK (songs.length (2) == 3 && songs.pattern (2, 2) == 17);
    click (back);
    CHECK (p->selectedPattern() == 0);
    click (forward);
    CHECK (p->selectedPattern() == 17);
    click (record);
    click (songMode);
    click (copy);
    panel.step (4);
    CHECK (read (*p, "song") == 4 && songs.length (4) == 3 && songs.pattern (4, 2) == 17);
    click (erase);
    click (erase);
    CHECK (songs.length (4) == 0 && songs.length (2) == 3);
    panel.step (2);

    Host host;
    p->setPlayHead (&host);
    set (*p, "run", 1.0f);
    juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
    juce::MidiBuffer none;
    // Patterns of a bar each: 0 twice, then 17.
    for (const auto& [ppq, pattern] : { std::pair { 0.0, 0 }, { 5.0, 0 }, { 9.0, 17 }, { 13.0, 0 } })
    {
        host.ppq = ppq;
        p->processBlock (b, none);
        CHECK (p->playingPattern() == pattern && p->playingBar() == (int) (ppq / 4.0) % 3);
    }
    p->setPlayHead (nullptr);
    juce::MemoryBlock saved;
    p->getStateInformation (saved);
    auto q = make();
    q->setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (q->songs().length (2) == 3 && q->songs().pattern (2, 2) == 17);
    q->getPresets().loadFactory (1);
    CHECK (q->songs().length (2) == 3);

    // Taking a preset away leaves alone what is in use, which may be kept nowhere else.
    const auto folder = juce::File::createTempFile ("presets");
    q->getPresets().setFolder (folder);
    CHECK (q->getPresets().save ("Mine") && q->getPresets().currentName() == "Mine");
    set (*q, "tempo", 0.7f);
    const int tempo = read (*q, "tempo");
    CHECK (q->getPresets().remove (q->getPresets().fileFor ("Mine")) && q->getPresets().currentName() == omega::PresetManager::initName);
    CHECK (q->songs().length (2) == 3 && read (*q, "tempo") == tempo);
    folder.deleteRecursively();
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    followsTheSong();
    patternsAreSaved();
    panelControlsReachTheSound();
    keysEditThePattern();
    songsAreWrittenAndPlayed();
    std::printf (failures == 0 ? "All RD-9 processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
