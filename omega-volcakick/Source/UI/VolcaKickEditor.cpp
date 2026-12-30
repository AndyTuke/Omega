#include "UI/VolcaKickEditor.h"

#include "Plugin/VolcaKickProcessor.h"
#include "UI/VolcaKickPrint.h"

#include <omega_volcakick_art.h>

namespace omega::volcakick
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // a knob's travel, either way from the top
constexpr int smallKnob = 38, knobSize = 68, pitchKnob = 108, keyHeight = 78;
const juce::Colour lineWhite (0xfff4f0ef), pink (0xffff8f88), black (0xff17181a), red (0xffff3a2c);

void setTravel (PanelKnob& k) { k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn); }
juce::String knobWord (int k, float share) { return k == pitch ? juce::String (semitonesOf (share), 1) : juce::String (juce::roundToInt (127.0f * share)); }
} // namespace

VolcaKickEditor::VolcaKickEditor (VolcaKickProcessor& p) : NoteKeyEditor (p, picture, p.notes()), synth (p)
{
    hideTitle();
    setFace ({ omega_volcakick_art::facevolcakick_jpg, omega_volcakick_art::facevolcakick_jpgSize }, false);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);
    addDigits (juce::Rectangle<int> (219, 79).withCentre (picture.spot (212, 533)), [this]
    {
        return "Sequence " + juce::String (synth.shownSequence() + 1) + "  |  click for the DAW's tempo, the SYNC sockets and the recorded knobs. Scroll for another sequence";
    }, [this] (int way) { loadOrSave ((choiceOf ("sequence") + way + numSequences) % numSequences, false); refresh(); }, [this] { showSettingsMenu(); });

    static const PatchBay sockets = VolcaKickEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) picture.x (x), (double) picture.y (place::socketY), true }; };
    patchBay (sockets, { at ("sync", false, 1236), at ("syncOut", true, 1338), at ("mix", true, 1434) }, false);
    setRoundJacks();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

VolcaKickEditor::~VolcaKickEditor() { synth.setEffects (0); }

// ---- Making the controls

void VolcaKickEditor::addKnobs()
{
    using namespace place;
    const auto add = [&] (int which, float x, float y, int size, juce::Colour cap)
    {
        const bool isFacet = size != smallKnob, isClear = cap == pink;
        addMotionKnob (which, { knobSpecs[which].id }, x, y, size, [=] (PanelKnob& k)
        {
            isFacet ? k.setBody (OmegaLookAndFeel::Body::facet) : k.setCap (cap, lineWhite, isClear);
            setTravel (k);
        }, [=] (EndlessKnob& k) { k.setCap (cap, lineWhite, isClear); });
        watchValue ([this, which] { return parameter (knobSpecs[which].id); }, [which] (float share) { return knobWord (which, share); });
    };
    add (colour, colourX, topRow, smallKnob, pink);
    add (pulse, pulseX, topRow, smallKnob, pink);
    add (attack, attackX, topRow, smallKnob, pink);
    add (decay, decayX, topRow, smallKnob, pink);
    add (drive, driveX, knobRow, knobSize, black);
    add (tone, toneX, knobRow, knobSize, black);
    add (pitch, pitchX, knobRow, pitchKnob, black);
    add (bend, bendX, knobRow, knobSize, black);
    add (bendTime, timeX, knobRow, knobSize, black);
    add (accent, accentX, knobRow, smallKnob, black);

    const auto fixed = [this] (int which, float x) -> PanelKnob&
    {
        const auto at = picture.spot (x, knobRow);
        auto& k = knob (knobSpecs[which].id, "", at.x, at.y, which == volume ? knobSize : smallKnob);
        which == volume ? k.setBody (OmegaLookAndFeel::Body::facet) : k.setCap (which == tempo ? pink : black, lineWhite, which == tempo);
        setTravel (k);
        return k;
    };
    fixed (tempo, tempoX);
    fixed (swing, swingX);
    fixed (volume, volumeX);
    watchValue ([this] { return parameter (knobSpecs[tempo].id); }, [this] (float share) { return juce::String (parameter (knobSpecs[tempo].id)->convertFrom0to1 (share), 1); });
    watchValue ([this] { return parameter (knobSpecs[swing].id); }, [this] (float share) { return juce::String (juce::roundToInt (100.0f * parameter (knobSpecs[swing].id)->convertFrom0to1 (share))); });
    watchValue (knobSpecs[volume].id);
}

void VolcaKickEditor::addButtons()
{
    using namespace place;
    const juce::Colour glass (0xff1a1516), lit (0xffff6a62);
    keyColours = { glass, lit, glass, lit };
    addPlayKey (columns[0], buttonY, jumpJob);
    addRecordKey (columns[1], buttonY);
    addStepModeKey (columns[2], buttonY, jumpJob);
    effectsKey = &button (columns[3], buttonY, glass, lit, [] { return juce::String ("TOUCH FX:  then a key changes what plays for as long as you hold it: rolls, octaves, a loop, silence. A right-click keeps one on"); });
    effectsKey->onDown = [this] (bool) { setJob (effectsJob); };
    keyColours.rest = juce::Colour (0xffe9e4e3);
    keyColours.lit = juce::Colour (0xffff8f88);
    const auto marks = [this] (LedButton*& made, float x, int plain, int withFunc, const char* hint)
    {
        made = &button (x, buttonY, keyColours.rest, keyColours.lit, [hint] { return juce::String (hint); });
        made->onDown = [this, plain, withFunc] (bool secondary) { setJob (takeFunc (secondary) ? withFunc : plain); };
    };
    marks (accentKey, columns[4], accentJob, slideJob, "ACCENT:  then a step's key stresses it. With FUNC, or a right-click, SLIDE: its pitch glides into the next one, which is not struck again");
    marks (activeKey, columns[5], activeSteps, reverseJob, "ACTIVE STEP:  the keys leave steps out, and the sequence closes over them. With FUNC, or a right-click, BEND REVERSE: a step's pitch comes up from below");
    addMemoryKey (columns[6], buttonY);
    keyColours.rest = glass;
    addFuncKey (columns[7], buttonY);
}

void VolcaKickEditor::addKeys()
{
    using namespace place;
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < TouchKeyEditor::numKeys; ++i)
    {
        const auto at = picture.spot (keyX + keyStep * (float) i, keyY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, red, keyHeight, 64);
        k.setLamp (true);
        k.drawSign = [i] (juce::Graphics& g, juce::Point<float> c)
        {
            g.setColour (isBlackKey (i) ? juce::Colour (0xfff0f2f2) : juce::Colour (0xff121213));
            g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 17.0f, juce::Font::bold)));
            g.drawText (juce::String (i + 1), juce::Rectangle<float> (44.0f, 18.0f).withCentre (c.translated (0.0f, -9.0f)), juce::Justification::centred, false);
        };
        wireKey (k, i);
        k.onUp = [this]
        {
            machine.letGoOfKeys();
            effectHeld = 0;
            playEffects();
            refresh();
        };
        places.push_back (picture.spot (keyX + keyStep * (float) i, lampY));
    }
    lightRow (places, red, [this] { return lowerLights(); }, 8);
}

// ---- The marks of a step: which way it bends is a row of its own

int VolcaKickEditor::markOf (int whichJob, int step) const
{
    if (whichJob != reverseJob)
        return NoteKeyEditor::markOf (whichJob, step);
    return (machine.sequencer().pattern (machine.shownSequence()).hits[reverseRow] >> step & 1) != 0 ? 1 : 0;
}

void VolcaKickEditor::setMark (int whichJob, int step, int value)
{
    if (whichJob != reverseJob)
        return NoteKeyEditor::setMark (whichJob, step, value);
    machine.sequencer().setHit (machine.shownSequence(), reverseRow, step, value > 0);
}

// ---- What the keys do

void VolcaKickEditor::playEffects() { synth.setEffects (effectHeld | effectsKept); }

void VolcaKickEditor::pressOwnJob (int key, bool secondary)
{
    if (job != effectsJob)
        return NoteKeyEditor::pressOwnJob (key, secondary);
    if (secondary)
        effectsKept ^= 1u << key;
    else
        effectHeld = 1u << key;
    playEffects();
}

void VolcaKickEditor::pressWithFunc (int key)
{
    const int now = machine.shownSequence();
    if (key < numRolls - 1)
        return setChoice ("roll", choiceOf ("roll") == key + 1 ? 0 : key + 1);
    switch (key)
    {
        case 6:  return toggle ("octaveUp");
        case 7:  return toggle ("twoOctavesUp");
        case 8:  return toggle ("sustain");
        case 9:
            machine.motion().setOn (now, 0, ! machine.motion().isOn (now, 0));
            return machine.edited();
        case 10: machine.motion().clear (now, 0); break;
        case 11: machine.sequencer().skipNone (now); break;
        case 12: clearMarks (accentJob); break;
        case 13: clearMarks (slideJob); break;
        case 14: clearMarks (reverseJob); break;
        default:
            clearAll();
            clearMarks (reverseJob);
            break;
    }
    machine.edited();
    say ("CLr");
}

void VolcaKickEditor::showSettingsMenu()
{
    juce::PopupMenu menu;
    showSyncMenu (menu);
    showMotionMenu (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (digits), [safe = juce::Component::SafePointer<VolcaKickEditor> (this)] (int chosen)
    {
        if (safe != nullptr)
            safe->pickSync (chosen);
    });
}

// ---- What the panel shows

juce::String VolcaKickEditor::funcHint (int key) const
{
    const auto on = [this] (const char* id) { return choiceOf (id) != 0 ? juce::String (": now on") : juce::String (": now off"); };
    if (key < numRolls - 1)
        return "ROLL " + juce::String (rollNames[key + 1]) + ":  strikes the kick that many times a step, whatever is written on it" + (choiceOf ("roll") == key + 1 ? ": now on" : ": now off");
    switch (key)
    {
        case 6:  return "1 OCT UP:  everything an octave higher" + on ("octaveUp");
        case 7:  return "2 OCT UP:  everything two octaves higher" + on ("twoOctavesUp");
        case 8:  return "SUSTAIN:  the sound lasts as long as its note, and then decays" + on ("sustain");
        case 9:  return "MOTION SEQUENCE:  this sequence's recorded knobs play: now " + juce::String (machine.motion().isOn (machine.shownSequence(), 0) ? "on" : "off");
        case 10: return "CLEAR MOTION:  every recorded knob of this sequence";
        case 11: return "CLEAR ACT. STEP:  no step is left out any more";
        case 12: return "CLEAR ACCENT:  no step is stressed any more";
        case 13: return "CLEAR SLIDE:  no step slides any more";
        case 14: return "CLEAR BEND REVERSE:  every step bends downwards again";
        default: return "CLEAR ALL:  every note, every mark and every recorded knob of this sequence";
    }
}

juce::String VolcaKickEditor::ownJobHint (int key) const
{
    if (job == reverseJob)
        return "STEP " + juce::String (stepOf (key) + 1) + ":  bends up from below, or down from above";
    if (job != effectsJob)
        return NoteKeyEditor::ownJobHint (key);
    static constexpr const char* words[] = { "1 OCT UP:  an octave higher", "2 OCT UP:  two octaves higher", "SUSTAIN:  every note lasts its length", "PITCH, BEND and TIME move at random", "the recorded knobs are left out",
                                             "LOOP:  the last four steps go round and round", "ACCENT:  every step is stressed", "SLIDE:  every step slides", "BEND REVERSE:  every step bends up", "MUTE:  silence" };
    return (key < numRolls - 1 ? "ROLL " + juce::String (rollNames[key + 1]) + ":  that many strikes a step" : juce::String (words[key - octaveFx])) + ", while held. Right-click to keep it on";
}

std::uint32_t VolcaKickEditor::ownJobLights() const { return job == effectsJob ? synth.effectsNow() : NoteKeyEditor::ownJobLights(); }

juce::String VolcaKickEditor::usualWord() const
{
    switch (job)
    {
        case effectsJob: return "t.FX";
        case accentJob:  return "Acc";
        case slideJob:   return "SLid";
        case reverseJob: return "rEU";
        default:         return NoteKeyEditor::usualWord();
    }
}

std::uint32_t VolcaKickEditor::lowerLights() const
{
    std::uint32_t lights = 0;
    const auto light = [&lights] (int i, bool isOn) { lights |= isOn ? 1u << i : 0u; };
    const int now = machine.shownSequence(), roll = choiceOf ("roll");
    const auto pattern = machine.sequencer().pattern (now);
    if (roll > 0)
        light (roll - 1, true);
    light (6, choiceOf ("octaveUp") != 0);
    light (7, choiceOf ("twoOctavesUp") != 0);
    light (8, choiceOf ("sustain") != 0);
    light (9, machine.motion().isOn (now, 0));
    light (10, machine.motion().hasMoves (now, 0));
    light (11, pattern.skipped != 0);
    light (12, anyMarked (accentJob));
    light (13, anyMarked (slideJob));
    light (14, pattern.hits[reverseRow] != 0);
    light (15, notes.hasNotes (now, 0));
    return lights;
}

juce::Colour VolcaKickEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xffffd0c8) : red; }
juce::String VolcaKickEditor::moveText (int k, float share) const { return knobWord (k, share); }

void VolcaKickEditor::showOwn()
{
    effectsKey->setLit (job == effectsJob || (synth.effectsNow() != 0 && blinkIsOn()));
    accentKey->setLit (job == accentJob || job == slideJob);
    activeKey->setLit (job == activeSteps || job == reverseJob);
    // PITCH turned while FUNC is lit comes to rest on an octave.
    auto* p = parameter (knobSpecs[pitch].id);
    if (! func)
        pitchBefore = p->getValue();
    else if (! juce::exactlyEqual (p->getValue(), pitchBefore) && ! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
        p->setValueNotifyingHost (pitchBefore = std::round (3.0f * p->getValue()) / 3.0f);
}
} // namespace omega::volcakick
