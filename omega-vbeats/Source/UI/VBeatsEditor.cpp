#include "UI/VBeatsEditor.h"

#include "Plugin/VBeatsProcessor.h"
#include "UI/VBeatsPrint.h"

#include <omega_vbeats_art.h>

namespace omega::vbeats
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // a knob's travel, either way from the top
constexpr int smallKnob = 37, bigKnob = 66, keyHeight = 90, flashTurns = 3;
const juce::Colour black (0xff1a1a1b), lineWhite (0xffd8d8d6), dark (0xff8a3634), bright (0xffff6a62), clearGrey (0xff9a9a98), amber (0xffffa41c);

void setTravel (PanelKnob& k) { k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn); }
juce::String shownSpeed (float share) { return juce::String (juce::roundToInt (126.0f * share) - 63); }
} // namespace

VBeatsEditor::VBeatsEditor (VBeatsProcessor& p) : TouchKeyEditor (p, picture), synth (p)
{
    hideTitle();
    setFace ({ omega_vbeats_art::facevbeats_jpg, omega_vbeats_art::facevbeats_jpgSize }, true);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);
    addDigits (juce::Rectangle<int> (219, 79).withCentre (picture.spot (212, 532)), [this]
    {
        return juce::String (partNames[part()]).toUpperCase() + "  |  click for the DAW's tempo and the SYNC sockets. Scroll for another part";
    }, [this] (int way) { movePart (way); }, [this] { showSettingsMenu(); });

    static const PatchBay sockets = VBeatsEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) picture.x (x), (double) picture.y (place::socketY), true }; };
    patchBay (sockets, { at ("sync", false, 1234), at ("syncOut", true, 1333), at ("mix", true, 1433) }, false);
    setRoundJacks();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

juce::String VBeatsEditor::muteId (int p) const { return partId (p, "Mute"); }

// ---- Making the controls

void VBeatsEditor::addKnobs()
{
    using namespace place;
    const auto add = [this] (int which, float x, float y, bool isClear = false) -> PanelKnob&
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (knobSpecs[which].id, "", at.x, at.y, smallKnob);
        k.setCap (isClear ? dark : black, lineWhite, isClear);
        setTravel (k);
        return k;
    };
    static constexpr int drumKnobs[3][4] = { { click, snappy, hiPitch, closedDecay }, { kickPitch, snarePitch, loPitch, openDecay }, { kickDecay, snareDecay, tomDecay, grain } };
    static constexpr int lightOf[2][4] = { { kick, snare, hiTom, closedHat }, { -1, -1, loTom, openHat } };
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 4; ++column)
        {
            const int drum = row < 2 ? lightOf[row][column] : -1;
            auto& k = add (drumKnobs[row][column], columns[column], rows[row], drum >= 0);
            if (drum >= 0)
                drumLights[(size_t) drum] = &k;
            watchValue (knobSpecs[drumKnobs[row][column]].id);
        }
    tempoLight = &add (tempo, right[1], rows[0], true);
    watchValue ([this] { return parameter (knobSpecs[tempo].id); }, [this] (float share) { return juce::String (parameter (knobSpecs[tempo].id)->convertFrom0to1 (share), 1); });
    add (volume, right[3], rows[0]);
    watchValue (knobSpecs[volume].id);
    for (int p = 0; p < vbeats::numParts; ++p)
        levelKnobs[(size_t) p] = &add (firstLevel + p, right[2], rows[0]);
    watchValue ([this] { return parameter (knobSpecs[firstLevel + part()].id); }, [] (float share) { return juce::String (juce::roundToInt (127.0f * share)); });

    // The three that can be recorded
    juce::StringArray times, depths, speeds;
    for (int i = 0; i < numStutters; ++i)
    {
        times.add (stutterId (i, "Time"));
        depths.add (stutterId (i, "Depth"));
    }
    for (int i = 0; i < numRecorded; ++i)
        speeds.add (partId (clap + i, "Speed"));
    const auto drum = [] (PanelKnob& k) { k.setCap (black, lineWhite); setTravel (k); };
    const auto drumHeld = [] (EndlessKnob& k) { k.setCap (black, lineWhite); };
    addMotionKnob (stutterTime, times, stutter[0], stutterY, bigKnob, drum, drumHeld);
    addMotionKnob (stutterDepth, depths, stutter[1], stutterY, bigKnob, drum, drumHeld);
    addMotionKnob (speed, speeds, right[0], rows[0], smallKnob, [] (PanelKnob& k) { k.setCap (clearGrey, lineWhite, true); setTravel (k); }, [] (EndlessKnob& k) { k.setCap (clearGrey, lineWhite, true); }, clap, [this] { return recordedPart; });
    watchValue ([this] { return parameter (stutterId (voiceNow(), "Time")); }, [] (float share) { return juce::String (juce::roundToInt (127.0f * share)); });
    watchValue ([this] { return parameter (stutterId (voiceNow(), "Depth")); }, [] (float share) { return juce::String (juce::roundToInt (127.0f * share)); });
    watchValue ([this] { return parameter (partId (recordedPart, "Speed")); }, shownSpeed);
}

void VBeatsEditor::addButtons()
{
    using namespace place;
    keyColours = { juce::Colour (0xffcdd5de), juce::Colour (0xffffe08a), juce::Colour (0xffcdd5de), juce::Colour (0xffffe08a) };
    for (const int way : { -1, 1 })
        button (right[way < 0 ? 0 : 1], buttonRows[0], keyColours.rest, keyColours.lit, [this, way]
        {
            return juce::String (way < 0 ? "PART <:  the part before" : "PART >:  the next part") + "; now " + partNames[part()] + ". STUTTER, PART LEVEL and the steps are its own";
        }).onDown = [this, way] (bool) { movePart (way); };
    addMuteKey (right[2], buttonRows[0]);
    addFuncKey (right[3], buttonRows[0]);
    addMemoryKey (right[0], buttonRows[1]);
    addStepModeKey (right[1], buttonRows[1]);
    addPlayKey (right[2], buttonRows[1]);
    addRecordKey (right[3], buttonRows[1]);
}

void VBeatsEditor::addKeys()
{
    using namespace place;
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < TouchKeyEditor::numKeys; ++i)
    {
        const auto at = picture.spot (keyX + keyStep * (float) i, keyY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, amber, keyHeight, 64);
        k.setHint ([this, i] { return keyHint (i); }, &status);
        if (i < numSequences)
            k.drawSign = [i] (juce::Graphics& g, juce::Point<float> c)
            {
                g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 13.5f, juce::Font::bold)));
                const auto line = juce::Rectangle<float> (40.0f, 12.0f);
                g.drawText ("M", line.withCentre (c.translated (0.0f, 18.0f)), juce::Justification::centred, false);
                g.drawText (juce::String (i + 1), line.withCentre (c.translated (0.0f, 30.0f)), juce::Justification::centred, false);
            };
        k.onDown = [this, i] (bool secondary) { pressKey (i, secondary); refresh(); };
        keys[(size_t) i] = &k;
        places.push_back (picture.spot (keyX + keyStep * (float) i, lampY));
    }
    lightRow (places, amber, [this] { return lowerLights(); }, 8);
}

// ---- What the keys do

void VBeatsEditor::pressWithFunc (int key)
{
    const int now = synth.shownSequence();
    if (key < vbeats::numParts)
        return setChoice ("part", key);
    switch (key)
    {
        case 10: return toggle ("recordStutter");
        case 11: return toggle ("recordSpeed");
        case 12: return toggle ("globalStutter");
        case 13: synth.sequencer().skipNone (now); break;
        case 14: clearPart (part()); break;
        case 15:
            for (int i = 0; i < vbeats::numParts; ++i)
                clearPart (i);
            synth.motion().clear (now, allParts);
            break;
        default: return;
    }
    synth.edited();
    say ("CLr");
}

void VBeatsEditor::loadOrSave (int key, bool saves)
{
    if (key >= numSequences)
        return;
    if (saves && key != synth.shownSequence())
        synth.copySequence (synth.shownSequence(), key);
    if (saves)
        synth.edited();
    setChoice ("sequence", key);
    say ("Sq." + juce::String (key + 1).paddedLeft ('0', 2));
}

void VBeatsEditor::showSettingsMenu()
{
    juce::PopupMenu menu;
    showSyncMenu (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (digits), [safe = juce::Component::SafePointer<VBeatsEditor> (this)] (int chosen)
    {
        if (safe != nullptr)
            safe->pickSync (chosen);
    });
}

// ---- What the panel shows

juce::String VBeatsEditor::funcHint (int key) const
{
    const auto on = [this] (const char* id) { return choiceOf (id) != 0 ? juce::String (": now on") : juce::String (": now off"); };
    switch (key)
    {
        case 10: return "MOTION REC STUTTER:  whether REC writes down turns of TIME and DEPTH" + on ("recordStutter");
        case 11: return "MOTION REC SPEED:  whether REC writes down turns of PCM SPEED" + on ("recordSpeed");
        case 12: return "GLOBAL STUTTER:  one stutter for every part, with settings of its own" + on ("globalStutter");
        case 13: return "CLEAR ACT.STEP:  no step is left out any more";
        case 14: return "CLEAR PART:  the part's steps and recorded knobs";
        case 15: return "CLEAR ALL:  every part's steps and recorded knobs";
        default: return juce::String (partNames[key]).toUpperCase() + ":  chooses it, without playing it";
    }
}

std::uint32_t VBeatsEditor::lowerLights() const
{
    const int now = synth.shownSequence();
    const auto pattern = synth.sequencer().pattern (now);
    std::uint32_t lights = 1u << part();
    const auto light = [&lights] (int i, bool on) { lights |= on ? 1u << i : 0u; };
    const auto used = [&] (int which) { return pattern.hits[(size_t) which] != 0 || synth.motion().hasMoves (now, which); };
    light (10, choiceOf ("recordStutter") != 0);
    light (11, choiceOf ("recordSpeed") != 0);
    light (12, choiceOf ("globalStutter") != 0);
    light (13, pattern.skipped != 0);
    light (14, used (part()));
    for (int i = 0; i < numStutters; ++i)
        light (15, used (i));
    return lights;
}

juce::Colour VBeatsEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xfffff0c8) : amber; }
juce::String VBeatsEditor::moveText (int k, float share) const { return k == speed ? shownSpeed (share) : TouchKeyEditor::moveText (k, share); }

void VBeatsEditor::showOwn()
{
    if (part() >= clap)
        recordedPart = part();
    for (int p = 0; p < vbeats::numParts; ++p)
        levelKnobs[(size_t) p]->setVisible (p == part());

    const auto struck = synth.takeStruck();
    flashing = 0;
    for (int p = 0; p < vbeats::numParts; ++p)
    {
        auto& left = flashFor[(size_t) p];
        left = (struck >> p & 1u) != 0 ? flashTurns : std::max (0, left - 1);
        flashing |= left > 0 ? 1u << p : 0u;
    }
    for (size_t i = 0; i < drumLights.size(); ++i)
        drumLights[i]->setCap ((flashing >> i & 1u) != 0 ? bright : dark, lineWhite, true);
    tempoLight->setCap (synth.playingStep() >= 0 && synth.playingStep() % 4 == 0 ? bright : dark, lineWhite, true);
}
} // namespace omega::vbeats
