// Unit tests for the LmDrum driven as a host drives it: stereo and mono outputs, the song's position, saved patterns.
// Also the family's only check of a stereo instrument in the shared plugin shell. Run by CTest.

#include "Plugin/LmDrumProcessor.h"
#include "UI/LmDrumPrint.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::lmdrum;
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

void set (LmDrumProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

int read (LmDrumProcessor& p, const juce::String& id) { return (int) std::lround (p.getState().getRawParameterValue (id)->load()); }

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

// The mouse on the panel, at a place measured on the owner's picture.
struct Panel
{
    explicit Panel (LmDrumProcessor& p) : window (p.createEditor()) {}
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
    void pad (int which, bool right = false) { click (print::padX (which), print::padY (which), right); }

    std::unique_ptr<juce::AudioProcessorEditor> window;
};

void keysEditThePattern()
{
    constexpr struct { float x, y; } copy { 217, 347 }, erase { 316, 347 }, save { 118, 347 }, patt { 615, 347 }, step { 715, 347 }, length { 118, 451 }, bank { 287, 451 },
        quantise { 372, 451 }, forward { 372, 530 }, back { 118, 530 }, no { 475, 660 }, yes { 682, 660 }, up { 870, 470 }, down { 870, 630 }, left { 780, 550 }, right { 960, 550 };
    auto p = make();
    auto& patterns = p->sequencer();
    const auto selected = [&] { return p->selectedPattern(); };
    set (*p, "pattern", 0.0f);
    set (*p, "voice", (float) bass);
    omega::DrumPattern empty;
    empty.length = 32;
    p->setPattern (0, empty);
    Panel panel (*p);
    const auto click = [&panel] (auto place, bool secondary = false) { panel.click (place.x, place.y, secondary); };
    const auto at = [&] (int voice, int s) { return stepOf (patterns.pattern (selected()), voice, s); };

    // STEP: loud, soft, and off again.
    click (step);
    panel.pad (4);
    CHECK (at (bass, 4) == Loudness::loud);
    panel.pad (4, true);
    CHECK (at (bass, 4) == Loudness::soft);
    panel.pad (4, true);
    CHECK (at (bass, 4) == Loudness::off);
    panel.pad (0);

    // The arrows, NO and YES. The arrows are where the last pad was.
    click (right);
    click (right);
    click (yes);
    CHECK (at (bass, 2) == Loudness::soft);
    click (yes);
    click (yes);
    CHECK (at (bass, 2) == Loudness::loud);
    click (no);
    CHECK (at (bass, 2) == Loudness::soft);
    click (no);
    click (no);
    CHECK (at (bass, 2) == Loudness::off);
    click (down);
    click (left);
    click (yes);
    CHECK (at (bass + 1, 1) == Loudness::soft && at (bass, 1) == Loudness::off);
    click (up);
    for (int i = 0; i < 2; ++i)
        click (left); // round to the last step
    click (yes);
    CHECK (at (bass, 31) == Loudness::soft);

    // LENGTH: shorter, then past the end with >>.
    click (length);
    click (back); // the arrows left it on steps 17 to 32
    panel.pad (11);
    CHECK (patterns.lengthOf (0) == 12);
    click (length);
    click (forward);
    click (forward);
    panel.pad (7);
    CHECK (patterns.lengthOf (0) == 40);
    panel.pad (7); // the pads show steps 33 to 48 now, of which 41 on are not in it
    CHECK (at (bass, 39) == Loudness::loud);
    const auto kept = patterns.pattern (0);
    panel.pad (8);
    CHECK (patterns.pattern (0) == kept);
    click (length);
    click (length); // pressed again: nothing changes
    CHECK (patterns.pattern (0) == kept);

    // QUAN goes round and back.
    click (quantise);
    CHECK (patterns.pattern (0).stepsPerQuarter != kept.stepsPerQuarter);
    click (quantise, true);
    CHECK (patterns.pattern (0) == kept);

    // COPY: to a pad, to the other bank, and back here with a right-click.
    const auto third = patterns.pattern (2);
    click (copy);
    panel.pad (1);
    CHECK (patterns.pattern (1) == kept && patterns.pattern (0) == kept && patterns.pattern (2) == third && selected() == 1);
    click (copy);
    click (bank);
    panel.pad (5);
    CHECK (selected() == 21 && patterns.pattern (21) == kept);
    click (bank);
    click (patt);
    panel.pad (2);
    CHECK (selected() == 2 && patterns.pattern (2) == third);
    click (copy, true);
    CHECK (patterns.pattern (2) == kept);
    click (copy);
    click (copy); // pressed again: the pad only chooses
    panel.pad (3);
    CHECK (selected() == 3 && ! (patterns.pattern (3) == kept));

    // ERASE: one drum, then twice for everything; the length stays, and other patterns do.
    panel.pad (1);
    click (erase);
    panel.click (print::sliderX (channelOf (bass)), print::voiceRow);
    CHECK (patterns.pattern (1).hits[bass] == 0 && patterns.pattern (1).hits[bass + 1] == kept.hits[bass + 1] && kept.hits[bass + 1] != 0 && kept.hits[bass] != 0);
    click (erase);
    click (erase);
    for (int v = 0; v < numVoices; ++v)
        CHECK (patterns.pattern (1).hits[(size_t) v] == 0);
    CHECK (patterns.lengthOf (1) == 40 && patterns.pattern (0) == kept);

    // While the page turns with the playing step, YES first shows the arrows' step, and only then changes it.
    Host host;
    host.ppq = 5.0; // step 20
    p->setPlayHead (&host);
    p->setPattern (4, kept);
    panel.pad (4);
    set (*p, "run", 1.0f);
    juce::AudioBuffer<float> b (2, block);
    juce::MidiBuffer midi;
    Panel fresh (*p); // a new window follows the playing step, with the arrows on step 1
    p->processBlock (b, midi);
    CHECK (p->playingStep() == 20 && p->playingPattern() == 4);
    fresh.click (step.x, step.y);
    const auto before = patterns.pattern (4);
    fresh.click (no.x, no.y);
    CHECK (patterns.pattern (4) == before);
    fresh.click (no.x, no.y);
    CHECK (stepOf (before, bass, 0) == Loudness::loud && at (bass, 0) == Loudness::soft);
    p->setPlayHead (nullptr);

    // SAVE asks for a name. Cancelled, it saves nothing.
    auto& modal = *juce::ModalComponentManager::getInstance();
    CHECK (modal.getNumModalComponents() == 0);
    click (save);
    CHECK (modal.getNumModalComponents() == 1 && dynamic_cast<juce::AlertWindow*> (modal.getModalComponent (0)) != nullptr);
    modal.cancelAllModalComponents();
    juce::Timer::callAfterDelay (200, [] { juce::MessageManager::getInstance()->stopDispatchLoop(); }); // lets it go; nothing after this can run a message loop
    juce::MessageManager::getInstance()->runDispatchLoop();
    CHECK (modal.getNumModalComponents() == 0);
}

// A song, written with the screen and the pads.
void songsAreWrittenAndPlayed()
{
    constexpr struct { float x, y; } erase { 316, 347 }, songKey { 516, 347 }, bank { 287, 451 }, yes { 682, 660 }, right { 960, 550 };
    auto p = make();
    omega::DrumPattern bar;
    p->setPattern (0, bar);
    p->setPattern (17, bar);
    set (*p, "pattern", 0.0f);
    Panel panel (*p);
    const auto click = [&panel] (auto place) { panel.click (place.x, place.y); };
    auto& songs = p->songs();
    click (songKey);
    click (yes);
    click (yes);
    CHECK (read (*p, "song") == 2);
    click (right);
    click (yes);
    CHECK (read (*p, "playSong") == 1);
    panel.pad (0);
    panel.pad (5);
    CHECK (songs.numParts (2) == 2 && songs.pattern (2, 0) == 0 && songs.pattern (2, 1) == 5);
    click (erase);
    CHECK (songs.length (2) == 1);
    for (int i = 0; i < 3; ++i)
        click (right); // TIMES
    click (yes);
    CHECK (songs.part (2, 0).times == 2);
    click (bank);
    panel.pad (1);
    CHECK (songs.length (2) == 3 && songs.pattern (2, 2) == 17);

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
    songsAreWrittenAndPlayed();
    std::printf (failures == 0 ? "All LmDrum processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
