#include "UI/VolcaModularEditor.h"

#include "Plugin/VolcaModularProcessor.h"
#include "UI/VolcaModularPrint.h"

#include <UI/PrintedWord.h>
#include <omega_volcamodular_art.h>

namespace omega::volcamodular
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // a knob's travel, either way from the top
constexpr int knobSize = 38, keyHeight = 72;
const juce::Colour lineWhite (0xfff4f0ef), pink (0xffff7d78), black (0xff17181a), red (0xffff3a44);

void setTravel (PanelKnob& k) { k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn); }
juce::String nameOfNote (int fromC) { return juce::MidiMessage::getMidiNoteName (fromC, true, false, 4); }
} // namespace

VolcaModularEditor::VolcaModularEditor (VolcaModularProcessor& p) : NoteKeyEditor (p, picture, p.notes()), synth (p)
{
    hideTitle();
    setFace ({ omega_volcamodular_art::facevolcamodular_jpg, omega_volcamodular_art::facevolcamodular_jpgSize }, false);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);
    addCustom (std::make_unique<PrintedWord> (status, [] { return juce::String ("SYNC:  click for the DAW's tempo and the pulses at the two SYNC sockets"); }, [this] { showSettingsMenu(); }),
               picture.box (1264, 34, 1305, 58).toNearestInt());

    static const PatchBay sockets = VolcaModularEngine::makePatchBay();
    std::vector<JackPlace> jacks;
    const auto add = [&jacks] (const char* id, float x, float y) { jacks.push_back ({ id, sockets.findOutput (id) >= 0, (double) x, (double) y, true }); };
    for (const auto& b : place::blocks)
        for (int i = 0; i < b.across * b.down; ++i)
            add (b.ids[(size_t) i], picture.x (b.x) + ((float) (i % b.across) - 0.5f * (float) (b.across - 1)) * place::pinCell, picture.y (b.y) + ((float) (i / b.across) - 0.5f * (float) (b.down - 1)) * place::pinCell);
    for (const auto& [id, x] : { std::pair { "cvIn", 1134.0f }, { "sync", 1234.0f }, { "syncOut", 1333.0f }, { "mix", 1432.0f } })
        add (id, picture.x (x), picture.y (place::socketY));
    patchBay (sockets, jacks, false);
    setJacksInFace();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

// ---- Making the controls

void VolcaModularEditor::addKnobs()
{
    using namespace place;
    const auto dress = [] (PanelKnob& k) { k.setCap (pink, lineWhite, true); setTravel (k); };
    const auto dressHeld = [] (EndlessKnob& k) { k.setCap (pink, lineWhite, true); };
    static constexpr std::tuple<int, float, float> recorded[] = { { ratio, ratioX, knobRow }, { modulation, modX, knobRow }, { fold, foldX, lowerRow }, { attack, holdX, knobRow }, { release, holdX, lowerRow },
                                                                  { shape, riseX, knobRow }, { riseTime, riseX, lowerRow }, { cutoffOne, gateOneX, knobRow }, { cutoffTwo, gateTwoX, knobRow } };
    for (const auto& [which, x, y] : recorded)
        addMotionKnob (which, { knobSpecs[which].id }, x, y, knobSize, dress, dressHeld);
    // The room's amount, and in its place each note's tuning while that is what the keys are for
    juce::StringArray ids { knobSpecs[space].id };
    for (int i = 0; i < 12; ++i)
        ids.add ("cents" + juce::String (i));
    addMotionKnob (space, ids, spaceX, knobRow, knobSize, dress, dressHeld, 0, [this] { return job == tuneJob ? 1 + tuned : 0; });

    const auto fixed = [&] (int which, float x, float y, juce::Colour cap) -> PanelKnob&
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (knobSpecs[which].id, "", at.x, at.y, knobSize);
        k.setCap (cap, lineWhite, cap == pink);
        setTravel (k);
        return k;
    };
    fixed (tempo, clockX, clockY, pink);
    fixed (scaling, scalingX, lowerRow, black);
    fixed (volume, volumeX, knobRow, black);
    pairWithFunc (ratio, fixed (tuning, ratioX, knobRow, pink));

    for (int i = 0; i < 2; ++i)
    {
        const auto at = picture.spot (lampX, lampYs[i]);
        lamp (at.x, at.y, red, [this, i] { return i == 0 ? synth.isSteppedUp() : synth.isSmoothUp(); }, 15);
    }
}

void VolcaModularEditor::addButtons()
{
    using namespace place;
    const juce::Colour glass (0xff1b2c5c);
    keyColours = { glass, juce::Colour (0xffffb0aa), glass, juce::Colour (0xffff4a50) };
    addPlayKey (buttons[0], buttonY);
    addRecordKey (buttons[1], buttonY);
    addMemoryKey (buttons[2], buttonY);
    addFuncAndStepKey (buttons[3], buttonY);
}

void VolcaModularEditor::addKeys()
{
    using namespace place;
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < TouchKeyEditor::numKeys; ++i)
    {
        const auto at = picture.spot (keyX + keyStep * (float) i, isWhiteKey (i) ? keyY : keyY + 6.0f);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, red, isWhiteKey (i) ? keyHeight - 6 : keyHeight, 64);
        k.setLamp (false);
        k.drawSign = [i] (juce::Graphics& g, juce::Point<float> c)
        {
            g.setColour (isWhiteKey (i) ? juce::Colour (0xff232f46) : juce::Colour (0xffdfe3ee));
            g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 17.0f, juce::Font::bold)));
            g.drawText (juce::String (i + 1), juce::Rectangle<float> (44.0f, 18.0f).withCentre (c.translated (0.0f, isWhiteKey (i) ? -12.0f : -16.0f)), juce::Justification::centred, false);
        };
        wireKey (k, i);
        places.push_back (picture.spot (keyX + keyStep * (float) i, lampY));
    }
    lightRow (places, red, [this] { return func ? functionsOn() : keyLights(); }, 9);
}

// ---- What the keys do

void VolcaModularEditor::randomNotes()
{
    const int now = machine.shownSequence();
    const bool isEmpty = ! notes.hasNotes (now, 0);
    for (int s = 0; s < lengthNow(); ++s)
        if (auto n = notes.note (now, 0, s); isEmpty || n.isThere())
        {
            n.note = noteOfKey (random.nextInt (numKeys));
            n.velocity = 100;
            notes.setNote (now, 0, s, n);
            if (isEmpty)
                machine.sequencer().setHit (now, 0, s, true);
        }
}

void VolcaModularEditor::randomSteps()
{
    for (int s = 0; s < lengthNow(); ++s)
        machine.sequencer().setSkipped (machine.shownSequence(), s, random.nextInt (4) == 0);
}

void VolcaModularEditor::randomTuning()
{
    for (int i = 0; i < 12; ++i)
        parameter ("cents" + juce::String (i))->setValueNotifyingHost (0.3f + 0.4f * random.nextFloat()); // 40 cents either way
}

void VolcaModularEditor::pressWithFunc (int key)
{
    const int now = machine.shownSequence();
    auto& motion = machine.motion();
    const auto order = [this] (int which) { setChoice ("stepOrder", choiceOf ("stepOrder") == which ? 0 : which); };
    switch (key)
    {
        case 0: return setJob (scaleJob);
        case 1: return setJob (tonicJob);
        case 2: return setJob (tuneJob);
        case 3:
            for (int i = 0; i < 12; ++i)
                parameter ("cents" + juce::String (i))->setValueNotifyingHost (0.5f);
            return;
        case 4: return setChoice ("octave", juce::jmax (0, choiceOf ("octave") - 1));
        case 5: return setChoice ("octave", juce::jmin (4, choiceOf ("octave") + 1));
        case 6: randomNotes(); break;
        case 7: randomSteps(); break;
        case 8: return randomTuning();
        case 9: return toggle ("longGates");
        case 10: case 11: return order (key - 9);
        case 12: motion.setOn (now, 0, ! motion.isOn (now, 0)); break;
        case 13: motion.clear (now, 0); break;
        case 14: machine.sequencer().skipNone (now); break;
        default: clearAll(); break;
    }
    machine.edited();
}

void VolcaModularEditor::pressOwnJob (int key, bool secondary)
{
    switch (job)
    {
        case scaleJob:
            if (key >= 2)
                setChoice ("scale", choiceOf ("scale") == key - 1 ? 0 : key - 1);
            return;
        case tonicJob:
            if (key < 12)
                setChoice ("tonic", key);
            return;
        case tuneJob:
            tuned = noteOfKey (key) % 12;
            return machine.holdKey (noteOfKey (key));
        default: return NoteKeyEditor::pressOwnJob (key, secondary);
    }
}

void VolcaModularEditor::showSettingsMenu()
{
    juce::PopupMenu menu;
    showSyncMenu (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [safe = juce::Component::SafePointer<VolcaModularEditor> (this)] (int chosen)
    {
        if (safe != nullptr)
            safe->pickSync (chosen);
    });
}

// ---- What the panel shows

juce::String VolcaModularEditor::funcHint (int key) const
{
    const auto on = [] (bool is) { return is ? juce::String (": now on") : juce::String (": now off"); };
    switch (key)
    {
        case 0:  return "SCALE:  then a key chooses the scale printed under it, whose notes the keys are then: now " + parameter ("scale")->getCurrentValueAsText();
        case 1:  return "TONIC:  then a key chooses the note the scale begins on, from A: now " + parameter ("tonic")->getCurrentValueAsText();
        case 2:  return "MICROTUNING EDIT:  then press a key and turn AMOUNT to tune its note, 100 cents either way. FUNC when done";
        case 3:  return "MICROTUNING CLEAR:  every note back in tune";
        case 4: case 5: return juce::String (key == 4 ? "OCTAVE DOWN" : "OCTAVE UP") + ":  now " + parameter ("octave")->getCurrentValueAsText();
        case 6:  return "RANDOMIZE NOTE:  other notes of the scale for this sequence";
        case 7:  return "RANDOMIZE ACT. STEP:  leaves out other steps";
        case 8:  return "RANDOMIZE MICROTUNING:  every note a little out of tune";
        case 9:  return "GATE LONG:  a note lasts as long as it was written, or only a moment" + on (choiceOf ("longGates") != 0);
        case 10: return "BOUNCE:  the sequence goes there and back" + on (choiceOf ("stepOrder") == 1);
        case 11: return "STOCHASTIC:  the next step is one on, two on, one back or the same again, by chances that change each time you start it" + on (choiceOf ("stepOrder") == 2);
        case 12: return "MOTION SEQUENCE:  this sequence's recorded knobs play" + on (machine.motion().isOn (machine.shownSequence(), 0));
        case 13: return "CLEAR MOTION:  every recorded knob of this sequence";
        case 14: return "CLEAR ACT. STEP:  no step is left out any more";
        default: return "CLEAR ALL:  every note and every recorded knob of this sequence";
    }
}

juce::String VolcaModularEditor::ownJobHint (int key) const
{
    switch (job)
    {
        case scaleJob: return key >= 2 ? "SCALE:  " + juce::String (keyScales[key - 1].name) + (choiceOf ("scale") == key - 1 ? ", as now. Again for none" : "") : juce::String();
        case tonicJob: return key < 12 ? "TONIC:  " + nameOfNote ((key + 9) % 12) : juce::String();
        case tuneJob:  return nameOfNote (noteOfKey (key) % 12) + ":  " + parameter ("cents" + juce::String (noteOfKey (key) % 12))->getCurrentValueAsText() + " cents. Press it, then turn AMOUNT";
        default:       return NoteKeyEditor::ownJobHint (key);
    }
}

std::uint32_t VolcaModularEditor::ownJobLights() const
{
    switch (job)
    {
        case scaleJob: return choiceOf ("scale") > 0 ? 1u << (choiceOf ("scale") + 1) : 0u;
        case tonicJob: return 1u << choiceOf ("tonic");
        case tuneJob:
        {
            std::uint32_t lights = 0;
            for (int i = 0; i < numKeys; ++i)
                lights |= noteOfKey (i) % 12 == tuned ? 1u << i : 0u;
            return lights;
        }
        default: return NoteKeyEditor::ownJobLights();
    }
}

std::uint32_t VolcaModularEditor::functionsOn() const
{
    std::uint32_t lights = 0;
    const auto light = [&lights] (int i, bool isOn) { lights |= isOn ? 1u << i : 0u; };
    const int now = machine.shownSequence();
    bool isTuned = false;
    for (int i = 0; i < 12; ++i)
        isTuned = isTuned || std::abs (parameter ("cents" + juce::String (i))->getValue() - 0.5f) > 0.001f;
    light (0, choiceOf ("scale") != 0);
    light (3, isTuned);
    light (4, choiceOf ("octave") < 2);
    light (5, choiceOf ("octave") > 2);
    light (9, choiceOf ("longGates") != 0);
    light (10, choiceOf ("stepOrder") == 1);
    light (11, choiceOf ("stepOrder") == 2);
    light (12, machine.motion().isOn (now, 0));
    light (13, machine.motion().hasMoves (now, 0));
    light (14, machine.sequencer().pattern (now).skipped != 0);
    light (15, notes.hasNotes (now, 0));
    return lights;
}

juce::Colour VolcaModularEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xffffc0b8) : red; }
juce::String VolcaModularEditor::moveText (int k, float share) const { return k == ratio ? juce::String (ratioOf (share), 2) + ":1" : NoteKeyEditor::moveText (k, share); }

// FUNC ends whatever it began.
void VolcaModularEditor::showOwn()
{
    if (func && job >= firstJobOfProduct)
    {
        func = false;
        setJob (usual);
    }
}
} // namespace omega::volcamodular
