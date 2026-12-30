// Unit tests for the Volca Beats driven as a host drives it. Run by CTest.

#include "Plugin/VolcaBeatsFactoryPresets.h"
#include "Plugin/VolcaBeatsProcessor.h"
#include "UI/VolcaBeatsPrint.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::volcabeats;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (VolcaBeatsProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}
int choice (VolcaBeatsProcessor& p, const juce::String& id)
{
    auto* parameter = p.getState().getParameter (id);
    return juce::roundToInt (parameter->convertFrom0to1 (parameter->getValue()));
}

float run (VolcaBeatsProcessor& p, int blocks = 1)
{
    float loudest = 0.0f;
    for (int i = 0; i < blocks; ++i)
    {
        juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi;
        p.processBlock (b, midi);
        loudest = std::max (loudest, b.getMagnitude (0, block));
    }
    return loudest;
}

std::unique_ptr<VolcaBeatsProcessor> make()
{
    auto p = std::make_unique<VolcaBeatsProcessor>();
    p->setCanSyncToHost (false);
    set (*p, "run", 0.0f);
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

// Everything a player can change comes back from a project.
void projectsKeepEverything()
{
    auto a = make();
    set (*a, "p7Time", 0.25f);
    set (*a, "allDepth", 0.75f);
    a->sequencer().setLength (5, 64);
    a->sequencer().setHit (5, openHat, 61, true);
    a->sequencer().setSkipped (5, 9, true);
    a->motion().setMove (5, crash, speed, 63, 90);
    a->motion().setMove (5, allParts, stutterTime, 40, 7);
    run (*a);
    juce::MemoryBlock saved, again;
    a->getStateInformation (saved);

    auto b = make();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    for (int s = 0; s < numSequences; ++s)
    {
        CHECK (b->sequencer().pattern (s) == a->sequencer().pattern (s));
        for (int v = 0; v < numStutters; ++v)
            for (int l = 0; l < a->motion().numLanes(); ++l)
                CHECK (b->motion().row (s, v, l) == a->motion().row (s, v, l));
    }
    CHECK (std::abs (b->getState().getParameter ("p7Time")->getValue() - 0.25f) < 1.0e-4f && std::abs (b->getState().getParameter ("allDepth")->getValue() - 0.75f) < 1.0e-4f);
    b->getStateInformation (again);
    CHECK (saved == again);
}

void notesPlayTheParts()
{
    auto p = make();
    static constexpr std::pair<int, int> chart[] = { { 36, kick }, { 38, snare }, { 43, loTom }, { 50, hiTom }, { 42, closedHat }, { 46, openHat }, { 39, clap }, { 75, claves }, { 67, agogo }, { 49, crash } };
    for (const auto& [note, part] : chart)
    {
        p->takeStruck();
        juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (10, note, 1.0f), 10);
        p->processBlock (b, midi);
        CHECK (p->takeStruck() == 1u << part);
    }
}

// A knob turned while recording is written down; one moved by a preset or while not recording is not.
void turnsAreRecorded()
{
    auto p = make();
    set (*p, "tempo", 300.0f);
    set (*p, "run", 1.0f);
    run (*p, 10);
    set (*p, "p9Speed", 0.2f);
    run (*p, 4);
    CHECK (! p->motion().hasMoves (0, agogo));
    set (*p, "record", 1.0f);
    run (*p, 4);
    set (*p, "p9Speed", 0.8f);
    set (*p, "p1Depth", 0.6f);
    run (*p, 100);
    CHECK (p->motion().hasMoves (0, agogo, speed) && p->motion().hasMoves (0, kick, stutterDepth) && ! p->motion().hasMoves (0, kick, stutterTime));
}

void everyPresetPlays()
{
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        auto p = make();
        const auto before = p->sequencer().pattern (0);
        p->getPresets().loadFactory (i);
        CHECK (! (p->sequencer().pattern (0) == before)); // its beat is there, under its name
        run (*p, 4);
        set (*p, "run", 1.0f);
        const float loudest = run (*p, 400);
        CHECK (loudest > 0.05f && loudest < 1.0f);
        if (loudest <= 0.05f || loudest >= 1.0f)
            std::printf ("  %s: %.3f\n", factoryPresets()[(size_t) i].name, (double) loudest);
    }
}

// The mouse on the panel: nothing overlaps, and the buttons and keys do what is printed on them.
void thePanelWorks()
{
    auto p = make();
    set (*p, "stepMode", 1.0f);
    std::unique_ptr<juce::AudioProcessorEditor> window (p->createEditor());
    auto* editor = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (editor != nullptr && editor->overlaps().isEmpty());
    if (editor == nullptr)
        return;
    for (const auto& o : editor->overlaps())
        std::printf ("overlap: %s\n", o.toRawUTF8());

    const auto click = [&] (float px, float py, bool right = false)
    {
        auto* content = window->getChildComponent (0);
        const auto at = picture.spot (px, py);
        auto* target = content->getComponentAt (at);
        CHECK (target != nullptr && target != content);
        if (target == nullptr)
            return;
        const auto local = target->getLocalPoint (content, at).toFloat();
        const auto time = juce::Time::getCurrentTime();
        const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), local, right ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, target, target, time, local, time, 1, false);
        target->mouseDown (e);
        target->mouseUp (e);
    };
    const auto key = [&] (int k) { click (place::keyX + place::keyStep * (float) k, place::keyY); };
    const auto func = [&] (int k) { click (place::right[3], place::buttonRows[0]); key (k); };

    func (clap); // chooses the part
    CHECK (choice (*p, "part") == clap);
    key (3);
    CHECK ((p->sequencer().pattern (0).hits[clap] >> 3 & 1) != 0);
    click (place::pages.lengthX, place::pages.y); // LENGTH, two pages on, its ninth key
    click (place::pages.keys[1], place::pages.y);
    click (place::pages.keys[1], place::pages.y);
    key (8);
    CHECK (p->sequencer().lengthOf (0) == 41);
    key (8);
    CHECK ((p->sequencer().pattern (0).hits[clap] >> 40 & 1) != 0);

    func (12);
    CHECK (choice (*p, "globalStutter") == 1);
    func (12);
    func (10);
    CHECK (choice (*p, "globalStutter") == 0 && choice (*p, "recordStutter") == 0);

    click (place::right[2], place::buttonRows[0]); // MUTE, the snare, MUTE again
    key (snare);
    click (place::right[2], place::buttonRows[0]);
    CHECK (choice (*p, "p2Mute") == 1);

    click (place::right[0], place::buttonRows[1], true); // WRITE to the sixth, which is then the one shown
    key (5);
    CHECK (choice (*p, "sequence") == 5 && p->sequencer().pattern (5) == p->sequencer().pattern (0));
    func (14); // CLEAR PART
    CHECK (p->sequencer().pattern (5).hits[clap] == 0 && p->sequencer().pattern (5).hits[kick] != 0);
    func (15);
    CHECK (p->sequencer().pattern (5).hits[kick] == 0 && p->sequencer().pattern (0).hits[kick] != 0);
}
} // namespace

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    projectsKeepEverything();
    notesPlayTheParts();
    turnsAreRecorded();
    everyPresetPlays();
    thePanelWorks();
    if (failures == 0)
        std::printf ("All Volca Beats processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
