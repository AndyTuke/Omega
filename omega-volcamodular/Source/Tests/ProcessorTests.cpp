// Unit tests for the Volca Modular driven as a host drives it. Run by CTest.

#include "Plugin/VolcaModularFactoryPresets.h"
#include "Plugin/VolcaModularProcessor.h"
#include "UI/VolcaModularPrint.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <array>
#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::volcamodular;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (VolcaModularProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}
int choice (VolcaModularProcessor& p, const juce::String& id)
{
    auto* parameter = p.getState().getParameter (id);
    return juce::roundToInt (parameter->convertFrom0to1 (parameter->getValue()));
}

float run (VolcaModularProcessor& p, int blocks = 1)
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

std::unique_ptr<VolcaModularProcessor> make()
{
    auto p = std::make_unique<VolcaModularProcessor>();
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
    set (*a, "fold", 0.25f);
    set (*a, "scale", 5.0f);
    set (*a, "cents4", -37.0f);
    set (*a, "stepOrder", 2.0f);
    set (*a, "cable.trigger", (float) (omega::PatchBay::sourceOfOutput (outRiseEnd) + 1));
    a->sequencer().setLength (5, 64);
    a->sequencer().setHit (5, 0, 61, true);
    omega::StepNote n;
    n.note = 52;
    n.velocity = 90;
    n.length = 777;
    a->notes().setNote (5, 0, 61, n);
    a->motion().setMove (5, 0, fold, 63, 90);
    a->motion().setMove (5, 0, a->endLaneOf (space), 40, 7);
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
            CHECK (b->notes().note (s, 0, i) == a->notes().note (s, 0, i));
    }
    CHECK (b->notes().note (5, 0, 61) == n);
    CHECK (std::abs (b->getState().getParameter ("fold")->getValue() - 0.25f) < 1.0e-4f && choice (*b, "scale") == 5 && choice (*b, "stepOrder") == 2 && choice (*b, "cents4") == -37);
    b->getStateInformation (again);
    CHECK (saved == again);
    run (*b, 4);
    CHECK (b->patchBay().isCabled (inTrigger));
}

void notesPlay()
{
    auto p = make();
    juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (3, 48, 1.0f), 10);
    p->processBlock (b, midi);
    CHECK (p->isSounding (48) && ! p->isSounding (49));
    CHECK (run (*p, 20) > 0.05f);
    midi.clear();
    midi.addEvent (juce::MidiMessage::noteOff (3, 48), 10);
    p->processBlock (b, midi);
    CHECK (! p->isSounding (48));
    run (*p, 600);
    CHECK (run (*p, 4) < 1.0e-3f);
}

// A knob turned while recording is written down; one moved while not recording is not.
void turnsAreRecorded()
{
    auto p = make();
    set (*p, "tempo", 300.0f);
    set (*p, "run", 1.0f);
    run (*p, 10);
    set (*p, "cutoff1", 0.2f);
    run (*p, 4);
    CHECK (! p->motion().hasMoves (0, 0));
    set (*p, "record", 1.0f);
    run (*p, 4);
    set (*p, "cutoff1", 0.8f);
    set (*p, "release", 0.7f);
    run (*p, 100);
    CHECK (p->motion().hasMoves (0, 0, cutoffOne) && p->motion().hasMoves (0, 0, release) && ! p->motion().hasMoves (0, 0, fold));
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
    const auto key = [&] (int k) { click (keyX + keyStep * (float) k, 716); };
    const auto func = [&] (int k) { click (buttons[3], buttonY); key (k); };
    const auto isOn = [&] (int sequence, int step) { return (p->sequencer().pattern (sequence).hits[0] >> step & 1) != 0; };

    func (15); // CLEAR ALL: the sound it starts with has a line of its own
    CHECK (! p->notes().hasNotes (0, 0));
    func (0); // SCALE: the major one, whose fourth key is then the tonic
    key (3);
    click (buttons[3], buttonY);
    CHECK (choice (*p, "scale") == 2);
    func (1); // TONIC: D
    key (5);
    click (buttons[3], buttonY);
    CHECK (choice (*p, "tonic") == 5);
    set (*p, "stepMode", 0.0f);
    key (4); // the second note of D major
    run (*p, 1);
    set (*p, "stepMode", 1.0f);
    key (3);
    CHECK (isOn (0, 3) && p->notes().note (0, 0, 3).note == 40);
    func (0);
    key (3); // the same scale again: none
    click (buttons[3], buttonY);
    CHECK (choice (*p, "scale") == 0);

    func (4);
    func (9);
    func (10);
    CHECK (choice (*p, "octave") == 1 && choice (*p, "longGates") == 0 && choice (*p, "stepOrder") == 1);
    func (11);
    CHECK (choice (*p, "stepOrder") == 2);
    func (11);
    CHECK (choice (*p, "stepOrder") == 0);

    // MICROTUNING: AMOUNT's place holds the pressed note's knob, and CLEAR puts every note back
    func (2);
    key (3); // C
    {
        auto* content = window->getChildComponent (0);
        auto* there = dynamic_cast<juce::Slider*> (content->getComponentAt (picture.spot (spaceX, knobRow)));
        CHECK (there != nullptr);
        if (there != nullptr)
            there->setValue (there->getMinimum() + 0.625 * (there->getMaximum() - there->getMinimum()), juce::sendNotificationSync);
    }
    CHECK (choice (*p, "cents0") == 25);
    click (buttons[3], buttonY);
    func (3);
    CHECK (choice (*p, "cents0") == 0);
    func (8);
    CHECK (choice (*p, "cents0") != 0 || choice (*p, "cents7") != 0);
    func (3);

    click (pages.lengthX, pages.y); // LENGTH, two pages on, its ninth key
    click (pages.keys[1], pages.y);
    click (pages.keys[1], pages.y);
    key (8);
    CHECK (p->sequencer().lengthOf (0) == 41);
    key (8);
    CHECK (isOn (0, 40));
    func (6); // other notes, on the steps that have one
    CHECK (p->notes().hasNotes (0, 0, 40) && ! p->notes().hasNotes (0, 0, 39));

    click (buttons[2], buttonY, true); // WRITE to the sixth, which is then the one shown
    key (5);
    CHECK (choice (*p, "sequence") == 5 && p->sequencer().pattern (5) == p->sequencer().pattern (0));
    func (15); // CLEAR ALL
    CHECK (! p->notes().hasNotes (5, 0) && p->notes().hasNotes (0, 0));
    func (6); // and with nothing there, a line from nothing
    CHECK (p->notes().hasNotes (5, 0, 0) && isOn (5, 15));

    click (buttons[1], buttonY, true); // STEP REC: two notes, one after another
    key (0);
    key (15);
    CHECK (p->notes().note (5, 0, 0).note == 33 && p->notes().note (5, 0, 1).note == 48);

    // Every pin is the mouse's where it is drawn: a source, then what is beside it.
    auto* patch = editor->patchPanel();
    for (const auto& b : blocks)
        for (int i = 0; i < b.across * b.down; ++i)
        {
            const auto at = juce::Point<float> (picture.x (b.x) + ((float) (i % b.across) - 0.5f * (float) (b.across - 1)) * pinCell, picture.y (b.y) + ((float) (i / b.across) - 0.5f * (float) (b.down - 1)) * pinCell).roundToInt();
            auto* jack = patch->getComponentAt (patch->getLocalPoint (window->getChildComponent (0), at.translated (8, 3)));
            CHECK (jack != nullptr && jack != patch);
            if (jack != nullptr)
                CHECK (std::abs (patch->getLocalPoint (window->getChildComponent (0), at).x - (jack->getX() + jack->getWidth() / 2)) <= 1);
        }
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
        std::printf ("All Volca Modular processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
