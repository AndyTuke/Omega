// Unit tests for the Volca Kick driven as a host drives it. Run by CTest.

#include "Plugin/VolcaKickFactoryPresets.h"
#include "Plugin/VolcaKickProcessor.h"
#include "UI/VolcaKickPrint.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <array>
#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::volcakick;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (VolcaKickProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}
int choice (VolcaKickProcessor& p, const juce::String& id)
{
    auto* parameter = p.getState().getParameter (id);
    return juce::roundToInt (parameter->convertFrom0to1 (parameter->getValue()));
}

float run (VolcaKickProcessor& p, int blocks = 1)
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

std::unique_ptr<VolcaKickProcessor> make()
{
    auto p = std::make_unique<VolcaKickProcessor>();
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
    set (*a, "tone", 0.25f);
    set (*a, "sustain", 1.0f);
    set (*a, "roll", 4.0f);
    a->sequencer().setLength (5, 64);
    a->sequencer().setHit (5, reverseRow, 61, true);
    omega::StepNote n;
    n.note = 52;
    n.velocity = 90;
    n.length = 777;
    n.slide = n.accent = true;
    a->notes().setNote (5, 0, 61, n);
    a->motion().setMove (5, 0, drive, 63, 90);
    a->motion().setMove (5, 0, a->endLaneOf (bend), 40, 7);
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
        for (int l = 0; l < 1; ++l)
            for (int i = 0; i < stepCount; ++i)
                CHECK (b->notes().note (s, l, i) == a->notes().note (s, l, i));
    }
    CHECK (b->notes().note (5, 0, 61) == n);
    CHECK (std::abs (b->getState().getParameter ("tone")->getValue() - 0.25f) < 1.0e-4f && choice (*b, "sustain") == 1 && choice (*b, "roll") == 4);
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
    run (*p, 600); // a kick falls by itself, key or no key
    CHECK (run (*p, 4) < 1.0e-3f);
}

// What TOUCH FX does lasts while its key is held, and is not saved.
void effectsAreHeld()
{
    auto p = make();
    set (*p, "run", 1.0f);
    CHECK (run (*p, 60) > 0.05f);
    juce::MemoryBlock before, during;
    p->getStateInformation (before);
    p->setEffects (1u << muteFx);
    run (*p, 5);
    CHECK (run (*p, 100) < 1.0e-3f);
    p->getStateInformation (during);
    CHECK (before == during);
    p->setEffects (0);
    CHECK (run (*p, 60) > 0.05f);
}

// A knob turned while recording is written down; one moved while not recording is not.
void turnsAreRecorded()
{
    auto p = make();
    set (*p, "tempo", 300.0f);
    set (*p, "run", 1.0f);
    run (*p, 10);
    set (*p, "tone", 0.2f);
    run (*p, 4);
    CHECK (! p->motion().hasMoves (0, 0));
    set (*p, "record", 1.0f);
    run (*p, 4);
    set (*p, "tone", 0.8f);
    set (*p, "decay", 0.7f);
    run (*p, 100);
    CHECK (p->motion().hasMoves (0, 0, tone) && p->motion().hasMoves (0, 0, decay) && ! p->motion().hasMoves (0, 0, drive));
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

    func (15); // CLEAR ALL: the sound it starts with has a line of its own
    CHECK (! p->notes().hasNotes (0, 0));
    func (3); // ROLL 4/3, then off again
    CHECK (choice (*p, "roll") == 4);
    func (3);
    func (6);
    func (8);
    CHECK (choice (*p, "roll") == 0 && choice (*p, "octaveUp") == 1 && choice (*p, "sustain") == 1);
    set (*p, "stepMode", 0.0f);
    key (4); // C#2
    run (*p, 1);
    set (*p, "stepMode", 1.0f);
    key (3); // a step with no note gets the key played last
    CHECK (isOn (0, stepRow, 3) && p->notes().note (0, 0, 3).note == 37);
    click (pages.lengthX, pages.y); // LENGTH, two pages on, its ninth key
    click (pages.keys[1], pages.y);
    click (pages.keys[1], pages.y);
    key (8);
    CHECK (p->sequencer().lengthOf (0) == 41);
    key (8);
    CHECK (isOn (0, stepRow, 40));

    // ACCENT, SLIDE and BEND REVERSE: on, off, on, and CLEAR
    const auto marked = [&] (int m)
    {
        const auto n = p->notes().note (0, 0, 40);
        return m == 0 ? n.accent : m == 1 ? n.slide : isOn (0, reverseRow, 40);
    };
    for (int m = 0; m < 3; ++m)
    {
        const auto job = [&] { click (columns[m == 2 ? 5 : 4], buttonY, m > 0); };
        job();
        key (8);
        CHECK (marked (m));
        key (8);
        CHECK (! marked (m));
        key (8);
        job();
        CHECK (marked (m));
        func (12 + m);
        CHECK (! marked (m));
    }

    // TOUCH FX: gone with the mouse, but for one that was right-clicked
    click (columns[3], buttonY);
    key (4);
    CHECK (p->effectsNow() == 0);
    const auto right = [&] (int k) { click (keyX + keyStep * (float) k, keyY, true); };
    right (15);
    key (4);
    CHECK (p->effectsNow() == 1u << muteFx);
    right (15);
    CHECK (p->effectsNow() == 0);
    click (columns[3], buttonY);

    click (columns[6], buttonY, true); // WRITE to the sixth, which is then the one shown
    key (5);
    CHECK (choice (*p, "sequence") == 5 && p->sequencer().pattern (5) == p->sequencer().pattern (0) && p->notes().note (5, 0, 3).note == 37);
    func (15); // CLEAR ALL
    CHECK (! p->notes().hasNotes (5, 0) && p->notes().hasNotes (0, 0));

    click (columns[1], buttonY, true); // STEP REC: two notes, one after another
    key (0);
    key (15);
    CHECK (p->notes().note (5, 0, 0).note == 33 && p->notes().note (5, 0, 1).note == 48 && isOn (5, stepRow, 1));
}
} // namespace

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    projectsKeepEverything();
    notesPlay();
    effectsAreHeld();
    turnsAreRecorded();
    everyPresetPlays();
    thePanelWorks();
    if (failures == 0)
        std::printf ("All Volca Kick processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
