// Unit tests for the Volca FM driven as a host drives it. Run by CTest.

#include "Plugin/VolcaFmFactoryPresets.h"
#include "Plugin/VolcaFmProcessor.h"
#include "UI/VolcaFmPrint.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <array>
#include <cmath>
#include <functional>
#include <memory>
#include <numeric>

namespace
{
int failures = 0;

using namespace omega::volcafm;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (VolcaFmProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}
int choice (VolcaFmProcessor& p, const juce::String& id)
{
    auto* parameter = p.getState().getParameter (id);
    return juce::roundToInt (parameter->convertFrom0to1 (parameter->getValue()));
}

float run (VolcaFmProcessor& p, int blocks = 1)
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

std::unique_ptr<VolcaFmProcessor> make()
{
    auto p = std::make_unique<VolcaFmProcessor>();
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
    set (*a, "volume", 0.25f);
    set (*a, "voiceMode", 2.0f);
    set (*a, "program", 40.0f);
    set (*a, "warp", 1.0f);
    auto sound = a->programs().stored (4);
    setName (sound, "MINE");
    a->programs().store (40, sound);
    sound[(size_t) byte::algorithm] = 17;
    a->programs().edit (40, sound);
    a->sequencer().setLength (5, 64);
    a->sequencer().setHit (5, 0, 61, true);
    omega::StepNote n;
    n.note = 52;
    n.velocity = 90;
    n.length = 777;
    n.slide = n.accent = true;
    a->notes().setNote (5, 0, 61, n);
    a->motion().setMove (5, 0, algorithm, 63, 90);
    a->motion().setMove (5, 0, a->endLaneOf (lfoDepth), 40, 7);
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
            for (int n0 = 0; n0 < numVoices; ++n0)
                CHECK (b->notes().note (s, 0, i, n0) == a->notes().note (s, 0, i, n0));
    }
    CHECK (b->notes().note (5, 0, 61) == n);
    CHECK (std::abs (b->getState().getParameter ("volume")->getValue() - 0.25f) < 1.0e-4f && choice (*b, "voiceMode") == unison && choice (*b, "warp") == 1);
    CHECK (b->programs().editedIndex() == 40 && b->programs().heard (40) == sound && nameOf (b->programs().stored (40)) == "MINE" && b->programs().stored (40)[(size_t) byte::algorithm] != 17);
    b->getStateInformation (again);
    CHECK (saved == again);
}

// A bank sent by MIDI takes the places of the half the chosen program is in.
void soundsArriveByMidi()
{
    auto p = make();
    set (*p, "program", 35.0f);
    run (*p);
    const auto bytes = p->programs().bankSysEx (0);
    juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    midi.addEvent (bytes.data(), (int) bytes.size(), 5);
    p->processBlock (b, midi);
    CHECK (p->programs().stored (32) == p->programs().stored (0) && p->programs().stored (63) == p->programs().stored (31));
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
    set (*p, "algorithm", 5.0f);
    run (*p, 4);
    CHECK (! p->motion().hasMoves (0, 0));
    set (*p, "record", 1.0f);
    run (*p, 4);
    set (*p, "algorithm", 9.0f);
    set (*p, "transpose", 12.0f);
    run (*p, 100);
    CHECK (p->motion().hasMoves (0, 0, algorithm) && p->motion().hasMoves (0, 0, transpose) && ! p->motion().hasMoves (0, 0, modDecay));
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
    func (1);
    func (2);
    func (8);
    func (9);
    CHECK (choice (*p, "voiceMode") == unison && choice (*p, "chorus") == 1 && choice (*p, "tempoDivide") == 2 && choice (*p, "warp") == 1);
    func (1);
    CHECK (choice (*p, "voiceMode") == poly);
    func (5); // PROGRAM RANDOM
    CHECK (p->programs().editedIndex() == 0 && p->programs().heard (0) != p->programs().stored (0));

    // EDIT: the first number is an operator's level, and the arrows choose whose
    p->programs().discardEdit();
    click (columns[3], buttonY);
    click (columns[1], buttonY);
    {
        auto* content = window->getChildComponent (0);
        const auto at = picture.spot (581, 75);
        auto* display = content->getComponentAt (at);
        const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), {}, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, display, display, {}, {}, {}, 0, false);
        juce::MouseWheelDetails up { 0.0f, 0.1f, false, false, false };
        display->mouseWheelMove (e, up);
    }
    const auto before = p->programs().stored (0), after = p->programs().heard (0);
    CHECK (after[(size_t) byte::of (1, byte::level)] == before[(size_t) byte::of (1, byte::level)] + 1);
    CHECK (std::inner_product (before.begin(), before.end(), after.begin(), 0, std::plus<int>(), [] (int x, int y) { return x == y ? 0 : 1; }) == 1);
    click (columns[3], buttonY);

    click (columns[1], buttonY); // now it is OCTAVE again
    CHECK (choice (*p, "keyOctave") == 4);
    click (columns[0], buttonY);
    CHECK (choice (*p, "keyOctave") == 3);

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
    soundsArriveByMidi();
    turnsAreRecorded();
    everyPresetPlays();
    thePanelWorks();
    if (failures == 0)
        std::printf ("All Volca FM processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
