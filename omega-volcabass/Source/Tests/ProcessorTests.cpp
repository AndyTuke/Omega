// Unit tests for the Volca Bass driven as a host drives it. Run by CTest.

#include "Plugin/VolcaBassFactoryPresets.h"
#include "Plugin/VolcaBassProcessor.h"
#include "UI/VolcaBassPrint.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::volcabass;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (VolcaBassProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}
int choice (VolcaBassProcessor& p, const juce::String& id)
{
    auto* parameter = p.getState().getParameter (id);
    return juce::roundToInt (parameter->convertFrom0to1 (parameter->getValue()));
}

float run (VolcaBassProcessor& p, int blocks = 1)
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

std::unique_ptr<VolcaBassProcessor> make()
{
    auto p = std::make_unique<VolcaBassProcessor>();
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
    set (*a, "pitch2", 0.25f);
    set (*a, "group", 0.0f);
    set (*a, "wave3", 1.0f);
    a->sequencer().setLength (5, 64);
    a->sequencer().setHit (5, 2, 61, true);
    omega::StepNote n;
    n.note = 52;
    n.velocity = 90;
    n.length = 777;
    n.slide = n.accent = true;
    a->notes().setNote (5, 2, 61, n);
    a->motion().setMove (5, 0, cutoff, 63, 90);
    a->motion().setMove (5, 0, a->endLaneOf (egInt), 40, 7);
    run (*a);
    juce::MemoryBlock saved, again;
    a->getStateInformation (saved);

    auto b = make();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    for (int s = 0; s < numSequences; ++s)
    {
        CHECK (b->sequencer().pattern (s) == a->sequencer().pattern (s));
        for (int l = 0; l < a->motion().numLanes(); ++l)
            CHECK (b->motion().row (s, 0, l) == a->motion().row (s, 0, l));
        for (int l = 0; l < numOscillators; ++l)
            for (int i = 0; i < stepCount; ++i)
                CHECK (b->notes().note (s, l, i) == a->notes().note (s, l, i));
    }
    CHECK (b->notes().note (5, 2, 61) == n);
    CHECK (std::abs (b->getState().getParameter ("pitch2")->getValue() - 0.25f) < 1.0e-4f && choice (*b, "group") == 0 && choice (*b, "wave3") == 1);
    b->getStateInformation (again);
    CHECK (saved == again);
}

void notesPlay()
{
    auto p = make();
    juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (3, 40, 1.0f), 10);
    p->processBlock (b, midi);
    CHECK (p->isSounding (40) && ! p->isSounding (41));
    CHECK (run (*p, 20) > 0.05f);
    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOff (3, 40), 10);
    p->processBlock (b, midi);
    CHECK (! p->isSounding (40));
    run (*p, 10);
    CHECK (run (*p, 4) < 1.0e-3f);
}

// A knob turned while recording is written down; one moved while not recording is not.
void turnsAreRecorded()
{
    auto p = make();
    set (*p, "tempo", 300.0f);
    set (*p, "run", 1.0f);
    run (*p, 10);
    set (*p, "cutoff", 0.2f);
    run (*p, 4);
    CHECK (! p->motion().hasMoves (0, 0));
    set (*p, "record", 1.0f);
    run (*p, 4);
    set (*p, "cutoff", 0.8f);
    set (*p, "octave", 0.6f);
    run (*p, 100);
    CHECK (p->motion().hasMoves (0, 0, cutoff) && p->motion().hasMoves (0, 0, octave) && ! p->motion().hasMoves (0, 0, peak));
}

void everyPresetPlays()
{
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        auto p = make();
        p->notes().clear (0, 0);
        p->getPresets().loadFactory (i);
        CHECK (p->notes().hasNotes (0, 0)); // its line is there, under its name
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
    using namespace place;
    const auto key = [&] (int k) { click (keyX + keyStep * (float) k, keyY); };
    const auto func = [&] (int k) { click (columns[7], buttonY); key (k); };
    const auto isOn = [&] (int sequence, int line, int step) { return (p->sequencer().pattern (sequence).hits[(size_t) line] >> step & 1) != 0; };

    func (0); // VCO GROUP: separate, and the second's own sequence
    click (columns[5], buttonY);
    CHECK (choice (*p, "group") == separate && choice (*p, "vco") == 1);
    set (*p, "stepMode", 0.0f);
    key (4); // C#2
    run (*p, 1);
    set (*p, "stepMode", 1.0f);
    key (3); // a step with no note gets the key played last
    CHECK (isOn (0, 1, 3) && p->notes().note (0, 1, 3).note == 37 && ! isOn (0, 2, 3));
    click (pages.lengthX, pages.y); // LENGTH, two pages on, its ninth key
    click (pages.keys[1], pages.y);
    click (pages.keys[1], pages.y);
    key (8);
    CHECK (p->sequencer().lengthOf (0) == 41);
    key (8);
    CHECK (isOn (0, 1, 40));

    click (columns[1], buttonY, true); // SLIDE EDIT
    key (8);
    CHECK (p->notes().note (0, 1, 40).slide);
    click (columns[1], buttonY);
    func (12); // CLEAR SLIDE
    CHECK (! p->notes().note (0, 1, 40).slide);

    click (columns[6], buttonY, true); // MUTE the third
    CHECK (choice (*p, "mute3") == 1);
    func (4);
    func (8);
    func (11);
    CHECK (choice (*p, "lfoPitch") == 1 && choice (*p, "wave2") == 1 && choice (*p, "ampEg") == 1);

    click (columns[0], buttonY, true); // WRITE to the sixth, which is then the one shown
    key (5);
    CHECK (choice (*p, "sequence") == 5 && p->sequencer().pattern (5) == p->sequencer().pattern (0) && p->notes().note (5, 1, 3).note == 37);
    func (14); // CLEAR PART
    CHECK (! p->notes().hasNotes (5, 1) && p->notes().hasNotes (5, 0));
    func (15);
    CHECK (! p->notes().hasNotes (5, 0) && p->notes().hasNotes (0, 0));

    click (columns[3], buttonY, true); // STEP REC: two notes, one after another
    key (0);
    key (15);
    CHECK (p->notes().note (5, 1, 0).note == 33 && p->notes().note (5, 1, 1).note == 48 && isOn (5, 1, 1));
}
} // namespace

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    projectsKeepEverything();
    notesPlay();
    turnsAreRecorded();
    everyPresetPlays();
    thePanelWorks();
    if (failures == 0)
        std::printf ("All Volca Bass processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
