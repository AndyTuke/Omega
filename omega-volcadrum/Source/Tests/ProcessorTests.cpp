// Unit tests for the Volca Drum driven as a host drives it. Run by CTest.

#include "Plugin/VolcaDrumFactoryPresets.h"
#include "Plugin/VolcaDrumKits.h"
#include "Plugin/VolcaDrumProcessor.h"
#include "UI/VolcaDrumPrint.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::volcadrum;
constexpr double rate = 48000.0;
constexpr int block = 512;

void set (VolcaDrumProcessor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}
float get (VolcaDrumProcessor& p, const juce::String& id)
{
    auto* parameter = p.getState().getParameter (id);
    return parameter->convertFrom0to1 (parameter->getValue());
}
int choice (VolcaDrumProcessor& p, const juce::String& id) { return juce::roundToInt (get (p, id)); }

float run (VolcaDrumProcessor& p, int blocks = 1)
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

std::unique_ptr<VolcaDrumProcessor> make()
{
    auto p = std::make_unique<VolcaDrumProcessor>();
    p->setCanSyncToHost (false);
    set (*p, "run", 0.0f);
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

bool same (const Kit& a, const Kit& b)
{
    for (size_t i = 0; i < a.size(); ++i)
        if (std::abs (a[i] - b[i]) > 1.0e-4f)
            return false;
    return true;
}

// Everything a player can change comes back from a project.
void projectsKeepEverything()
{
    auto a = make();
    set (*a, "p4l2Pitch", 0.25f);
    set (*a, "p2Choke", 1.0f);
    set (*a, "waveModel", 1.0f);
    a->saveKit (7);
    set (*a, "p4l2Pitch", 0.5f); // on the panel, and not in the kit
    a->saveProgram (5);
    a->sequencer().setLength (5, 64);
    a->sequencer().setHit (5, 4, 61, true);
    a->sequencer().setLeftOut (5, 3, 9, true);
    a->motion().setMove (5, layerOf (5, 1), release, 63, 90);
    a->motion().setMove (5, waveVoice, waveTune, 40, 7);
    a->motion().setMove (5, 2, slices, 12, 30);
    run (*a);
    juce::MemoryBlock saved, again;
    a->getStateInformation (saved);

    auto b = make();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    for (int s = 0; s < numSequences; ++s)
    {
        CHECK (b->sequencer().pattern (s) == a->sequencer().pattern (s) && b->kitOfProgram (s) == a->kitOfProgram (s));
        for (int v = 0; v < numVoices; ++v)
            for (int l = 0; l < a->motion().numLanes(); ++l)
                CHECK (b->motion().row (s, v, l) == a->motion().row (s, v, l));
    }
    CHECK (std::abs (get (*b, "p4l2Pitch") - 0.5f) < 1.0e-4f && choice (*b, "p2Choke") == 1 && b->kitNow() == 7 && b->kitOfProgram (5) == 7);
    b->getStateInformation (again);
    CHECK (saved == again);
    b->loadKit (7);
    CHECK (std::abs (get (*b, "p4l2Pitch") - 0.25f) < 1.0e-4f);
    b->loadKit (3);
    CHECK (same (b->kitOnThePanel(), ownKit (3)));
    b->loadProgram (5); // which has the saved kit
    CHECK (choice (*b, "sequence") == 5 && b->kitNow() == 7 && std::abs (get (*b, "p4l2Pitch") - 0.25f) < 1.0e-4f);
}

void notesPlayTheParts()
{
    auto p = make();
    const auto play = [&] (int channel, int note)
    {
        p->takeStruck();
        juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (channel, note, 1.0f), 10);
        p->processBlock (b, midi);
        return p->takeStruck();
    };
    for (int i = 0; i < numParts; ++i)
        CHECK (play (10, 36 + i) == 1u << i && play (i + 1, 72) == 1u << i);
    CHECK (play (10, 72) == 0u);
}

// A knob turned while recording is written down; one moved by a kit, or with the motion off, is not.
void turnsAreRecorded()
{
    auto p = make();
    set (*p, "tempo", 300.0f);
    set (*p, "run", 1.0f);
    set (*p, "record", 1.0f);
    run (*p, 10);
    const auto any = [&]
    {
        for (int v = 0; v < numVoices; ++v)
            if (p->motion().hasMoves (0, v))
                return true;
        return false;
    };
    p->loadKit (2);
    run (*p, 40);
    CHECK (! any());
    p->motion().setOn (0, 0, false);
    set (*p, "p3Send", 0.9f);
    run (*p, 40);
    CHECK (! any());
    p->motion().setOn (0, 0, true);
    set (*p, "p1l2Pitch", 0.8f);
    set (*p, "p1Bit", 0.6f); // not one of those that are remembered
    set (*p, "waveTune", 0.1f);
    run (*p, 100);
    CHECK (p->motion().hasMoves (0, layerOf (0, 1), pitch) && p->motion().hasMoves (0, waveVoice, waveTune) && ! p->motion().hasMoves (0, layerOf (0, 0)));
}

void everyPresetPlays()
{
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        auto p = make();
        const auto before = p->sequencer().pattern (0);
        p->getPresets().loadFactory (i);
        CHECK (! (p->sequencer().pattern (0) == before) && same (p->kitOnThePanel(), ownKit (p->kitNow()))); // its beat and its kit are there, under its name
        CHECK (juce::String (ownKitName (p->kitNow())) == factoryPresets()[(size_t) i].name);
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
    const auto key = [&] (int k, bool right = false) { click (keyX + keyStep * (float) k, keyY, right); };
    const auto func = [&] (int k) { click (rightButtons[4], buttonY); key (k); };
    const auto steps = [&] { return p->sequencer().pattern (choice (*p, "sequence")); };

    func (4); // chooses the part
    CHECK (choice (*p, "part") == 4);
    key (3);
    CHECK ((steps().hits[4] >> 3 & 1) != 0);
    click (pages.lengthX, pages.y); // LENGTH, two pages on, its ninth key
    click (pages.keys[1], pages.y);
    click (pages.keys[1], pages.y);
    key (8);
    CHECK (steps().length == 41);
    key (8);
    CHECK ((steps().hits[4] >> 40 & 1) != 0);

    click (leftButtons[1], buttonY); // SLICE, and ACCENT on another step
    key (8);
    click (leftButtons[2], buttonY);
    key (7);
    CHECK (p->motion().move (0, 4, slices, 40) != 0 && p->motion().move (0, 4, stress, 39) != 0 && p->motion().move (0, 4, chance, 40) == 0);
    click (leftButtons[0], buttonY); // out of step editing
    CHECK (choice (*p, "stepMode") == 0);
    click (leftButtons[1], buttonY); // ACT. STEP
    key (2);
    CHECK ((steps().leftOut[4] >> 34 & 1) != 0 && steps().leftOut[3] == 0);
    click (leftButtons[0], buttonY); // back to playing
    click (leftButtons[2], buttonY);
    CHECK (choice (*p, "layer") == 1);

    // The drawings on the display: the third source, the second modulator, and the tube
    click (screenLeft + 50.0f / 0.91f + 2 * 22.0f / 0.91f, screenTop + 39.0f / 0.6716f);
    CHECK (sourceOf (choice (*p, "p5l2Sound")) == highNoise);
    click (screenRight - 40.0f, screenBottom - 40.0f);
    CHECK (choice (*p, "waveModel") == 1);
    func (10);
    CHECK (choice (*p, "waveModel") == 0);

    func (7); // CHOKE, for the second
    key (1);
    click (leftButtons[0], buttonY);
    CHECK (choice (*p, "p2Choke") == 1);
    func (6); // COPY to the sixth
    key (5);
    CHECK (steps().hits[5] == steps().hits[4] && steps().leftOut[5] == steps().leftOut[4] && choice (*p, "p6l2Sound") == choice (*p, "p5l2Sound") && choice (*p, "part") == 5);
    p->motion().setMove (0, 5, send, 3, 60);
    func (12); // the recorded knobs go, the slices stay
    CHECK (! p->motion().hasMoves (0, 5, send) && p->motion().hasMoves (0, 5, slices));

    click (rightButtons[3], buttonY, true); // SAVE PRG. to the third
    key (2);
    CHECK (choice (*p, "sequence") == 2 && p->sequencer().pattern (2) == p->sequencer().pattern (0));
    func (14);
    CHECK (steps().hits[5] == 0 && steps().leftOut[5] == 0 && ! p->motion().hasMoves (2, 5) && steps().hits[4] != 0);
    func (9);
    CHECK (steps().hits[5] != 0);
    const auto before = p->kitOnThePanel();
    func (8);
    CHECK (! same (before, p->kitOnThePanel()));
    func (15);
    CHECK (steps().hits[4] == 0 && steps().hits[0] == 0 && p->sequencer().pattern (0).hits[0] != 0);
    click (rightButtons[0], buttonY, true); // LOAD KIT, the second
    key (1);
    CHECK (p->kitNow() == 1 && same (p->kitOnThePanel(), ownKit (1)));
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
        std::printf ("All Volca Drum processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
