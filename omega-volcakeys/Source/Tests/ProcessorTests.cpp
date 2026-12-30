// Unit tests for the Volca Keys driven as a host drives it. Run by CTest.

#include "Plugin/VolcaKeysFactoryPresets.h"
#include "Plugin/VolcaKeysProcessor.h"
#include "UI/VolcaKeysPrint.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <array>
#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::volcakeys;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (VolcaKeysProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}
int choice (VolcaKeysProcessor& p, const juce::String& id)
{
    auto* parameter = p.getState().getParameter (id);
    return juce::roundToInt (parameter->convertFrom0to1 (parameter->getValue()));
}

float run (VolcaKeysProcessor& p, int blocks = 1)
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

std::unique_ptr<VolcaKeysProcessor> make()
{
    auto p = std::make_unique<VolcaKeysProcessor>();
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
    set (*a, "peak", 0.25f);
    set (*a, "voice", 4.0f);
    set (*a, "flux", 1.0f);
    a->sequencer().setLength (5, 64);
    a->sequencer().setHit (5, 0, 61, true);
    omega::StepNote n;
    n.note = 52;
    n.velocity = 90;
    n.length = 777;
    n.slide = n.accent = true;
    a->notes().setNote (5, 0, 61, n);
    a->motion().setMove (5, 0, cutoff, 63, 90);
    a->motion().setMove (5, 0, a->endLaneOf (sustain), 40, 7);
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
        for (int i = 0; i < stepCount; ++i)
            for (int n0 = 0; n0 < numOscillators; ++n0)
                CHECK (b->notes().note (s, 0, i, n0) == a->notes().note (s, 0, i, n0));
    }
    CHECK (b->notes().note (5, 0, 61) == n);
    CHECK (std::abs (b->getState().getParameter ("peak")->getValue() - 0.25f) < 1.0e-4f && choice (*b, "voice") == 4 && choice (*b, "flux") == 1);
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
    run (*p, 200);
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
    set (*p, "decay", 0.7f);
    run (*p, 100);
    CHECK (p->motion().hasMoves (0, 0, cutoff) && p->motion().hasMoves (0, 0, decay) && ! p->motion().hasMoves (0, 0, peak));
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
    std::unique_ptr<juce::AudioProcessorEditor> window (p->createEditor());
    auto* editor = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (editor != nullptr && editor->overlaps().isEmpty());
    if (editor == nullptr)
        return;
    for (const auto& o : editor->overlaps())
        std::printf ("overlap: %s\n", o.toRawUTF8());

    const auto click = [&] (float px, float py, bool isRight = false)
    {
        auto* content = window->getChildComponent (0);
        const auto at = picture.spot (px, py);
        auto* target = content->getComponentAt (at);
        CHECK (target != nullptr && target != content);
        if (target == nullptr)
            return;
        const auto local = target->getLocalPoint (content, at).toFloat();
        const auto time = juce::Time::getCurrentTime();
        const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), local, isRight ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, target, target, time, local, time, 1, false);
        target->mouseDown (e);
        target->mouseUp (e);
    };
    using namespace place;
    const auto key = [&] (int k) { click (keyX + keyStep * (float) k, keyY); };
    const auto func = [&] (int k) { click (right[3], buttonY); key (k); };
    const auto isOn = [&] (int sequence, int line, int step) { return (p->sequencer().pattern (sequence).hits[(size_t) line] >> step & 1) != 0; };

    func (15); // CLEAR ALL: the sound it starts with has a line of its own
    CHECK (! p->notes().hasNotes (0, 0));
    func (5);
    func (6);
    func (9);
    func (13);
    CHECK (choice (*p, "lfoWave") == lfoSquare && choice (*p, "lfoSync") == 1 && choice (*p, "tempoDivide") == 2 && choice (*p, "flux") == 1);

    // The keyboard: naturals, sharps, and a chord held down with right-clicks until the next plain one
    click (keyX + 4 * keyStep, keyY, true); // C3
    click (sharpX (3), sharpY, true);       // C#3
    run (*p, 1);
    CHECK (p->isSounding (48) && p->isSounding (49));
    key (2); // A2
    run (*p, 2);
    CHECK (! p->isSounding (48) && ! p->isSounding (49));

    click (right[3], buttonY, true); // the keys are steps
    CHECK (choice (*p, "stepMode") == 1);
    key (3); // a step with no note gets the key played last
    CHECK (isOn (0, 0, 3) && p->notes().note (0, 0, 3).note == 45);
    click (pages.lengthX, pages.y); // LENGTH, two pages on, its ninth key
    click (pages.keys[1], pages.y);
    click (pages.keys[1], pages.y);
    key (8);
    CHECK (p->sequencer().lengthOf (0) == 41);
    click (right[3], buttonY, true);
    CHECK (choice (*p, "stepMode") == 0);

    click (right[2], buttonY, true); // WRITE to the sixth, which is then the one shown
    key (5);
    CHECK (choice (*p, "sequence") == 5 && p->sequencer().pattern (5) == p->sequencer().pattern (0) && p->notes().note (5, 0, 3).note == 45);
    func (15);
    CHECK (! p->notes().hasNotes (5, 0) && p->notes().hasNotes (0, 0));

    click (right[1], buttonY, true); // while stopped, one step after another: a chord, then a note
    click (keyX, keyY, true);        // F2
    click (keyX + 2 * keyStep, keyY, true); // A2
    key (4);                         // C3
    click (sharpX (0), sharpY);      // F#2
    CHECK (p->notes().note (5, 0, 0, 0).note == 41 && p->notes().note (5, 0, 0, 1).note == 45 && p->notes().note (5, 0, 0, 2).note == 48);
    CHECK (p->notes().note (5, 0, 1).note == 42 && ! p->notes().hasNotes (5, 0, 2) && isOn (5, 0, 1));
    click (right[3], buttonY); // FUNC ends it

    // ERASE while it plays: on, and off again
    set (*p, "tempoDivide", 0.0f);
    set (*p, "tempo", 600.0f);
    set (*p, "run", 1.0f);
    run (*p, 2);
    click (right[1], buttonY, true);
    CHECK (p->isErasing());
    run (*p, 120);
    click (right[1], buttonY);
    CHECK (! p->isErasing() && ! p->notes().hasNotes (5, 0));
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
        std::printf ("All Volca Keys processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
