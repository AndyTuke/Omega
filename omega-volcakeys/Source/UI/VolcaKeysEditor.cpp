#include "UI/VolcaKeysEditor.h"

#include "Plugin/VolcaKeysProcessor.h"
#include "UI/VolcaKeysPrint.h"

#include <UI/PrintedWord.h>
#include <omega_volcakeys_art.h>

namespace omega::volcakeys
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f, right90 = juce::MathConstants<float>::halfPi; // a knob's travel, either way from the top
constexpr int smallKnob = 37, chooserKnob = 78, keyHeight = 85;
const juce::Colour lineWhite (0xfff4f0ef), pink (0xffef7f76), smoke (0xffb9b7ab), lineGrey (0xff5c5b55), black (0xff17181a), red (0xffff3a44);

void setTravel (PanelKnob& k) { k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn); }
} // namespace

VolcaKeysEditor::VolcaKeysEditor (VolcaKeysProcessor& p) : NoteKeyEditor (p, picture, p.notes())
{
    hideTitle();
    setFace ({ omega_volcakeys_art::facevolcakeys_jpg, omega_volcakeys_art::facevolcakeys_jpgSize }, false);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);
    addCustom (std::make_unique<PrintedWord> (status, [] { return juce::String ("SYNC:  click for the DAW's tempo and the pulses at the two SYNC sockets"); }, [this] { showSettingsMenu(); }),
               picture.box (1264, 34, 1305, 58).toNearestInt());

    static const PatchBay sockets = VolcaKeysEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) picture.x (x), (double) picture.y (place::socketY), true }; };
    patchBay (sockets, { at ("sync", false, 1233), at ("syncOut", true, 1332), at ("mix", true, 1432) }, false);
    setRoundJacks();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

// ---- Making the controls

void VolcaKeysEditor::addKnobs()
{
    using namespace place;
    const auto add = [&] (int which, float x, float y, juce::Colour cap, juce::Colour line)
    {
        addMotionKnob (which, { knobSpecs[which].id }, x, y, smallKnob, [=] (PanelKnob& k) { k.setCap (cap, line, true); setTravel (k); }, [=] (EndlessKnob& k) { k.setCap (cap, line, true); });
    };
    static constexpr int inColumns[4][3] = { { detune, portamento, pitchEg }, { cutoff, -1, cutoffEg }, { lfoRate, lfoPitch, lfoCutoff }, { attack, decay, sustain } };
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 3; ++r)
            if (inColumns[c][r] >= 0)
                add (inColumns[c][r], columns[c], rows[r], pink, lineWhite);
    add (delayTime, right[0], rightY, smoke, lineGrey);
    add (feedback, right[1], rightY, smoke, lineGrey);

    const auto fixed = [this] (int which, float x, float y, juce::Colour cap, bool isClear)
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (knobSpecs[which].id, "", at.x, at.y, smallKnob);
        k.setCap (cap, lineWhite, isClear);
        setTravel (k);
    };
    fixed (peak, columns[1], rows[1], pink, true);
    fixed (tempo, right[2], rightY, pink, true);
    fixed (volume, right[3], rightY, black, false);

    for (const auto& [id, y] : { std::pair { "voice", voiceY }, { "octave", octaveY } })
    {
        const auto at = picture.spot (chooserX, y);
        auto& k = knob (id, "", at.x, at.y, chooserKnob);
        k.setDrum (lineWhite, true);
        k.setTravel (juce::MathConstants<float>::twoPi - right90, juce::MathConstants<float>::twoPi + right90 * 2.0f / 3.0f);
    }
}

void VolcaKeysEditor::addButtons()
{
    using namespace place;
    keyColours = { juce::Colour (0xff24272c), juce::Colour (0xffcfe0ff), juce::Colour (0xff24272c), juce::Colour (0xffff4a50) };
    addPlayKey (right[0], buttonY);
    addRecordKey (right[1], buttonY, true);
    addMemoryKey (right[2], buttonY);
    addFuncAndStepKey (right[3], buttonY);
}

void VolcaKeysEditor::addKeys()
{
    using namespace place;
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < TouchKeyEditor::numKeys; ++i)
    {
        const auto at = picture.spot (keyX + keyStep * (float) i, keyY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, red, keyHeight, 64);
        k.setLamp (false);
        wireKey (k, i);
        places.push_back (picture.spot (keyX + keyStep * (float) i, lampY));
    }
    lightRow (places, red, [this] { return func ? functionsOn() : keyLights(); }, 9);

    for (int s = 0; s < numSharps; ++s)
    {
        const auto at = picture.spot (sharpX (s), sharpY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, red, 74, 62);
        k.setLamp (false);
        const int key = TouchKeyEditor::numKeys + s;
        k.setHint ([this, key] { return keyboardHint (key); }, &status);
        k.onDown = [this, key] (bool secondary) { pressKeyboard (key, secondary); refresh(); };
        k.onUp = [this] { machine.letGoOfKeys(); };
        sharps[(size_t) s] = &k;
    }
}

int VolcaKeysEditor::noteOfKey (int key) const
{
    static constexpr int ofNatural[7] = { 0, 2, 4, 6, 7, 9, 11 }; // F G A B C D E
    if (key < 0 || key >= TouchKeyEditor::numKeys + place::numSharps)
        return -1;
    const int natural = key < TouchKeyEditor::numKeys ? key : place::afterNatural[key - TouchKeyEditor::numKeys];
    return omega::volcakeys::lowestKey + 12 * (natural / 7) + ofNatural[natural % 7] + (key < TouchKeyEditor::numKeys ? 0 : 1);
}

// ---- What the keys do

void VolcaKeysEditor::pressWithFunc (int key)
{
    const int now = machine.shownSequence();
    auto& motion = machine.motion();
    static constexpr const char* ids[] = { "metronome", "stepTrigger", "tempoDelay", "flux" };
    switch (key)
    {
        case 0:  motion.setOn (now, 0, ! motion.isOn (now, 0)); break;
        case 1:  return toggle ("smooth");
        case 2:  motion.clear (now, 0); break;
        case 3: case 4: case 5: return setChoice ("lfoWave", key - 3);
        case 6:  return toggle ("lfoSync");
        case 7: case 8: case 9: return setChoice ("tempoDivide", key - 7);
        case 10: case 11: case 12: case 13: return toggle (ids[key - 10]);
        case 14: machine.sequencer().skipNone (now); break;
        default: clearAll(); break;
    }
    machine.edited();
}

void VolcaKeysEditor::showSettingsMenu()
{
    juce::PopupMenu menu;
    showSyncMenu (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [safe = juce::Component::SafePointer<VolcaKeysEditor> (this)] (int chosen)
    {
        if (safe != nullptr)
            safe->pickSync (chosen);
    });
}

// ---- What the panel shows

juce::String VolcaKeysEditor::funcHint (int key) const
{
    const auto on = [this] (const char* id) { return choiceOf (id) != 0 ? juce::String (": now on") : juce::String (": now off"); };
    const auto now = [] (bool is) { return is ? juce::String (", as now") : juce::String(); };
    switch (key)
    {
        case 0:  return "MOTION SEQUENCE:  this sequence's recorded knobs play: now " + juce::String (machine.motion().isOn (machine.shownSequence(), 0) ? "on" : "off");
        case 1:  return "SMOOTH:  recorded knobs glide from step to step instead of jumping" + on ("smooth");
        case 2:  return "CLEAR MOTION:  every recorded knob of this sequence";
        case 3:  return "LFO:  a falling sawtooth" + now (choiceOf ("lfoWave") == lfoSaw);
        case 4:  return "LFO:  a triangle" + now (choiceOf ("lfoWave") == lfoTriangle);
        case 5:  return "LFO:  a square" + now (choiceOf ("lfoWave") == lfoSquare);
        case 6:  return "TRIGGER SYNC:  the LFO starts with every note" + on ("lfoSync");
        case 7: case 8: case 9: return "TEMPO " + juce::String (key == 7 ? "1/1:  the sequence plays at the tempo" : key == 8 ? "1/2:  half as fast" : "1/4:  a quarter as fast") + now (choiceOf ("tempoDivide") == key - 7);
        case 10: return "METRONOME:  clicks on every beat while the sequence plays; the delay is silent meanwhile" + on ("metronome");
        case 11: return "STEP TRIGGER:  the envelope starts again on every step of a held note" + on ("stepTrigger");
        case 12: return "TEMPO DELAY:  TIME is in parts of a beat" + on ("tempoDelay");
        case 13: return "FLUX:  notes are recorded just where you play them, not on the steps" + on ("flux");
        case 14: return "CLEAR ACT.STP:  no step is left out any more";
        default: return "CLEAR ALL:  every note and every recorded knob of this sequence";
    }
}

std::uint32_t VolcaKeysEditor::functionsOn() const
{
    std::uint32_t lights = 1u << (3 + choiceOf ("lfoWave")) | 1u << (7 + choiceOf ("tempoDivide"));
    const auto light = [&lights] (int i, bool isOn) { lights |= isOn ? 1u << i : 0u; };
    const int now = machine.shownSequence();
    light (0, machine.motion().isOn (now, 0));
    light (1, choiceOf ("smooth") != 0);
    light (2, machine.motion().hasMoves (now, 0));
    light (6, choiceOf ("lfoSync") != 0);
    static constexpr const char* ids[] = { "metronome", "stepTrigger", "tempoDelay", "flux" };
    for (int i = 0; i < 4; ++i)
        light (10 + i, choiceOf (ids[i]) != 0);
    light (14, machine.sequencer().pattern (now).skipped != 0);
    light (15, notes.hasNotes (now, 0));
    return lights;
}

juce::Colour VolcaKeysEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xffffc0b8) : red; }

void VolcaKeysEditor::showOwn()
{
    for (int s = 0; s < place::numSharps; ++s)
        sharps[(size_t) s]->setLit (machine.isSounding (noteOfKey (TouchKeyEditor::numKeys + s)));
}
} // namespace omega::volcakeys
