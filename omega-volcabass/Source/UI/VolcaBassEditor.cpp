#include "UI/VolcaBassEditor.h"

#include "Plugin/VolcaBassProcessor.h"
#include "UI/VolcaBassPrint.h"

#include <omega_volcabass_art.h>

namespace omega::volcabass
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // a knob's travel, either way from the top
constexpr int smallKnob = 37, silverKnob = 68, cutoffKnob = 112, keyHeight = 90;
const juce::Colour lineWhite (0xfff4f0ef), pink (0xffef7f76), silver (0xffcfd1d4), lineGrey (0xff77797c), red (0xffff3a34), amberRed (0xffff4a40);

void setTravel (PanelKnob& k) { k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn); }
juce::String knobWord (int k, float share)
{
    if (k == octave)
        return "oct." + juce::String (octaveOf (share) + 1);
    if (k < pitch1 || k > pitch3)
        return juce::String (juce::roundToInt (127.0f * share));
    const float s = semitonesOf (share);
    return std::fabs (s) < 1.0f ? "c" + juce::String (juce::roundToInt (100.0f * s)).paddedLeft (' ', 3) : juce::String (juce::roundToInt (s));
}
} // namespace

VolcaBassEditor::VolcaBassEditor (VolcaBassProcessor& p) : NoteKeyEditor (p, picture, p.notes())
{
    hideTitle();
    setFace ({ omega_volcabass_art::facevolcabass_jpg, omega_volcabass_art::facevolcabass_jpgSize }, false);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);
    addDigits (juce::Rectangle<int> (219, 79).withCentre (picture.spot (212, 531)), [this]
    {
        return "VCO " + juce::String (choiceOf ("vco") + 1) + "  |  click for the DAW's tempo, the SYNC sockets and the recorded knobs. Scroll for another VCO";
    }, [this] (int way) { setChoice ("vco", (choiceOf ("vco") + way + numOscillators) % numOscillators); refresh(); }, [this] { showSettingsMenu(); });

    static const PatchBay sockets = VolcaBassEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) picture.x (x), (double) picture.y (place::socketY), true }; };
    patchBay (sockets, { at ("sync", false, 1234), at ("syncOut", true, 1333), at ("mix", true, 1433) }, false);
    setRoundJacks();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

// ---- Making the controls

void VolcaBassEditor::addKnobs()
{
    using namespace place;
    const auto clear = [] (PanelKnob& k) { k.setCap (pink, lineWhite, true); setTravel (k); };
    const auto clearHeld = [] (EndlessKnob& k) { k.setCap (pink, lineWhite, true); };
    const auto metal = [] (PanelKnob& k) { k.setBody (OmegaLookAndFeel::Body::silver); setTravel (k); };
    const auto metalHeld = [] (EndlessKnob& k) { k.setCap (silver, lineGrey); };
    const auto add = [&] (int which, float x, float y, int size, bool isClear)
    {
        if (isClear)
            addMotionKnob (which, { knobSpecs[which].id }, x, y, size, clear, clearHeld);
        else
            addMotionKnob (which, { knobSpecs[which].id }, x, y, size, metal, metalHeld);
        watchValue ([this, which] { return parameter (knobSpecs[which].id); }, [which] (float share) { return knobWord (which, share); });
    };
    add (attack, top[1], topY, smallKnob, true);
    add (decay, top[2], topY, smallKnob, true);
    add (egInt, top[3], topY, smallKnob, true);
    add (octave, octaveX, knobY, silverKnob, false);
    add (peak, peakX, knobY, silverKnob, false);
    add (cutoff, cutoffX, knobY, cutoffKnob, false);
    add (lfoRate, rateX, knobY, silverKnob, false);
    add (lfoInt, intX, knobY, silverKnob, false);
    for (int i = 0; i < numOscillators; ++i)
        add (pitch1 + i, columns[4 + i], knobY, smallKnob, true);

    const auto fixed = [this] (int which, float x, float y, int size) -> PanelKnob&
    {
        const auto at = picture.spot (x, y);
        return knob (knobSpecs[which].id, "", at.x, at.y, size);
    };
    clear (fixed (tempo, top[0], topY, smallKnob));
    metal (fixed (volume, volumeX, knobY, silverKnob));
    watchValue ([this] { return parameter (knobSpecs[tempo].id); }, [this] (float share) { return juce::String (parameter (knobSpecs[tempo].id)->convertFrom0to1 (share), 1); });
    watchValue (knobSpecs[volume].id);
}

void VolcaBassEditor::addButtons()
{
    using namespace place;
    keyColours = { juce::Colour (0xffe6e9ec), juce::Colour (0xffffa6a6), juce::Colour (0xffe6e9ec), juce::Colour (0xffff8a8a) };
    addMemoryKey (columns[0], buttonY);
    addStepModeKey (columns[1], buttonY, slideJob, "SLIDE EDIT: a step's key makes its note glide into the next one");
    addPlayKey (columns[2], buttonY);
    addRecordKey (columns[3], buttonY);
    for (int i = 0; i < numOscillators; ++i)
    {
        vcoKeys[(size_t) i] = &button (columns[4 + i], buttonY, keyColours.rest, keyColours.lit, [this, i]
        {
            const auto n = juce::String (i + 1);
            return "VCO" + n + ":  the keys are for it" + (choiceOf ("group") == separate ? juce::String() : juce::String (" and those grouped with it")) + ". With FUNC, MUTE: now " + (choiceOf ("mute" + n) != 0 ? "silent" : "heard");
        });
        vcoKeys[(size_t) i]->onDown = [this, i] (bool secondary)
        {
            if (takeFunc (secondary))
                toggle ("mute" + juce::String (i + 1));
            else
                setChoice ("vco", i);
            refresh();
        };
    }
    addFuncKey (columns[7], buttonY);
}

void VolcaBassEditor::addKeys()
{
    using namespace place;
    static constexpr std::uint32_t blackKeys = 1u << 1 | 1u << 4 | 1u << 6 | 1u << 9 | 1u << 11 | 1u << 13; // of a keyboard from A; gold here
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < TouchKeyEditor::numKeys; ++i)
    {
        const auto at = picture.spot (keyX + keyStep * (float) i, keyY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, red, keyHeight, 64);
        k.drawSign = [i] (juce::Graphics& g, juce::Point<float> c)
        {
            g.setColour ((blackKeys >> i & 1u) != 0 ? juce::Colour (0xff15130f) : juce::Colour (0xffb59c62));
            g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 16.0f, juce::Font::bold)));
            g.drawText ((i < numSequences ? "M" : "") + juce::String (i + 1), juce::Rectangle<float> (44.0f, 16.0f).withCentre (c.translated (0.0f, 24.0f)), juce::Justification::centred, false);
        };
        wireKey (k, i);
        places.push_back (picture.spot (keyX + keyStep * (float) i, lampY));
    }
    lightRow (places, amberRed, [this] { return lowerLights(); }, 8);
}

// ---- What the keys do

juce::String VolcaBassEditor::lineName() const
{
    const int line = lineNow(), group = choiceOf ("group");
    return group == together ? "all three VCOs" : group == twoAndOne && line == 0 ? "VCO 1 and 2" : "VCO " + juce::String (line + 1);
}

void VolcaBassEditor::pressWithFunc (int key)
{
    switch (key)
    {
        case 0: case 1: case 2: return setChoice ("group", key);
        case 3: return toggle ("lfoAmp");
        case 4: return toggle ("lfoPitch");
        case 5: return toggle ("lfoCutoff");
        case 6: return toggle ("lfoWave");
        case 7: case 8: case 9: return toggle ("wave" + juce::String (key - 6));
        case 10: return toggle ("sustain");
        case 11: return toggle ("ampEg");
        case 12: clearMarks (slideJob); break;
        case 13: machine.sequencer().skipNone (machine.shownSequence()); machine.edited(); break;
        case 14: clearLine (lineNow()); break;
        default: clearAll(); break;
    }
    say ("CLr");
}

void VolcaBassEditor::showSettingsMenu()
{
    juce::PopupMenu menu;
    showSyncMenu (menu);
    showMotionMenu (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (digits), [safe = juce::Component::SafePointer<VolcaBassEditor> (this)] (int chosen)
    {
        if (safe != nullptr)
            safe->pickSync (chosen);
    });
}

// ---- What the panel shows

juce::String VolcaBassEditor::funcHint (int key) const
{
    const auto on = [this] (const juce::String& id) { return choiceOf (id) != 0 ? juce::String (": now on") : juce::String (": now off"); };
    const auto wave = [this] (const juce::String& id, const char* first) { return ":  now " + juce::String (choiceOf (id) != 0 ? "square" : first); };
    switch (key)
    {
        case 0:  return "VCO GROUP:  each VCO plays a sequence of its own";
        case 1:  return "VCO GROUP:  1 and 2 play the first sequence, 3 its own";
        case 2:  return "VCO GROUP:  all three play the first sequence";
        case 3:  return "LFO TARGET AMP:  the LFO moves the loudness" + on ("lfoAmp");
        case 4:  return "LFO TARGET PITCH:  the LFO moves the pitch" + on ("lfoPitch");
        case 5:  return "LFO TARGET CUTOFF:  the LFO moves the filter" + on ("lfoCutoff");
        case 6:  return "LFO WAVE" + wave ("lfoWave", "triangle, running freely") + ". The square starts with every note";
        case 7: case 8: case 9: return "VCO WAVE " + juce::String (key - 6) + wave ("wave" + juce::String (key - 6), "sawtooth");
        case 10: return "SUSTAIN:  the envelope holds while a key is down" + on ("sustain");
        case 11: return "AMP EG:  the envelope is the loudness too" + on ("ampEg");
        case 12: return "CLEAR SLIDE:  no note of " + lineName() + " slides any more";
        case 13: return "CLEAR ACT.STEP:  no step is left out any more";
        case 14: return "CLEAR PART:  every note of " + lineName();
        default: return "CLEAR ALL:  every note and every recorded knob of this sequence";
    }
}

std::uint32_t VolcaBassEditor::lowerLights() const
{
    std::uint32_t lights = 1u << choiceOf ("group");
    const auto light = [&lights] (int i, bool isOn) { lights |= isOn ? 1u << i : 0u; };
    static constexpr const char* ids[] = { "lfoAmp", "lfoPitch", "lfoCutoff", "lfoWave", "wave1", "wave2", "wave3", "sustain", "ampEg" };
    for (int i = 0; i < 9; ++i)
        light (3 + i, choiceOf (ids[i]) != 0);
    const int now = machine.shownSequence();
    light (12, anyMarked (slideJob));
    light (13, machine.sequencer().pattern (now).skipped != 0);
    light (14, notes.hasNotes (now, lineNow()));
    light (15, notes.hasNotes (now, 0) || notes.hasNotes (now, 1) || notes.hasNotes (now, 2) || machine.motion().hasMoves (now, 0));
    return lights;
}

juce::Colour VolcaBassEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xffffc0b8) : red; }
juce::String VolcaBassEditor::moveText (int k, float share) const { return knobWord (k, share); }

void VolcaBassEditor::showOwn()
{
    // The chosen one and those that play with it; after FUNC, the ones that are heard.
    for (int i = 0; i < numOscillators; ++i)
        vcoKeys[(size_t) i]->setLit (func ? choiceOf ("mute" + juce::String (i + 1)) == 0 : lineOf (i, choiceOf ("group")) == lineNow());
}
} // namespace omega::volcabass
