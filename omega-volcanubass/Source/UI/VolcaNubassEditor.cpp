#include "UI/VolcaNubassEditor.h"

#include "Plugin/VolcaNubassProcessor.h"
#include "UI/VolcaNubassPrint.h"

#include <omega_volcanubass_art.h>

namespace omega::volcanubass
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // a knob's travel, either way from the top
constexpr int smallKnob = 37, peakKnob = 66, cutoffKnob = 112, keyHeight = 85;
const juce::Colour lineWhite (0xfff4f0ef), pink (0xffef7f76), pale (0xffa9b8ee), black (0xff17181a), red (0xffff3a44);

void setTravel (PanelKnob& k) { k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn); }
juce::String knobWord (int k, float share) { return k == pitch ? juce::String (semitonesOf (share), 1) : juce::String (juce::roundToInt (127.0f * share)); }
} // namespace

VolcaNubassEditor::VolcaNubassEditor (VolcaNubassProcessor& p) : NoteKeyEditor (p, picture, p.notes()), synth (p)
{
    hideTitle();
    setFace ({ omega_volcanubass_art::facevolcanubass_jpg, omega_volcanubass_art::facevolcanubass_jpgSize }, false);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    auto glass = std::make_unique<TubeWindow>();
    tube = glass.get();
    addCustom (std::move (glass), picture.box (place::tubeLeft, place::tubeTop, place::tubeRight, place::tubeBottom).toNearestInt());
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);
    addDigits (juce::Rectangle<int> (219, 79).withCentre (picture.spot (212, 533)), [this]
    {
        return "Sequence " + juce::String (synth.shownSequence() + 1) + "  |  click for the DAW's tempo, the SYNC sockets and the recorded knobs. Scroll for another sequence";
    }, [this] (int way) { loadOrSave ((choiceOf ("sequence") + way + numSequences) % numSequences, false); refresh(); }, [this] { showSettingsMenu(); });

    static const PatchBay sockets = VolcaNubassEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) picture.x (x), (double) picture.y (place::socketY), true }; };
    patchBay (sockets, { at ("sync", false, 1238), at ("syncOut", true, 1338), at ("mix", true, 1437) }, false);
    setRoundJacks();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

// ---- Making the controls

void VolcaNubassEditor::addKnobs()
{
    using namespace place;
    const auto add = [&] (int which, float x, float y, int size, juce::Colour cap, bool isClear)
    {
        const bool isFacet = size != smallKnob;
        addMotionKnob (which, { knobSpecs[which].id }, x, y, size, [=] (PanelKnob& k)
        {
            isFacet ? k.setBody (OmegaLookAndFeel::Body::facet) : k.setCap (cap, lineWhite, isClear);
            setTravel (k);
        }, [=] (EndlessKnob& k) { k.setCap (cap, lineWhite, isClear); });
        watchValue ([this, which] { return parameter (knobSpecs[which].id); }, [which] (float share) { return knobWord (which, share); });
    };
    add (pitch, pitchX, rows[0], smallKnob, pale, true);
    add (saturation, saturationX, rows[0], smallKnob, pale, true);
    add (level, levelX, rows[0], smallKnob, pale, true);
    add (cutoff, cutoffX, cutoffY, cutoffKnob, black, false);
    add (peak, peakX, peakY, peakKnob, black, false);
    add (attack, attackX, rows[0], smallKnob, pink, true);
    add (lfoRate, attackX, rows[0], smallKnob, pink, true);
    add (egInt, attackX, rows[1], smallKnob, pink, true);
    add (lfoInt, attackX, rows[1], smallKnob, pink, true);
    add (decay, decayX, rows[0], smallKnob, pink, true);
    add (accent, decayX, rows[1], smallKnob, pink, true);
    pairWithFunc (attack, lfoRate);
    pairWithFunc (egInt, lfoInt);

    const auto fixed = [this] (int which, float x, float y, juce::Colour cap, bool isClear) -> PanelKnob&
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (knobSpecs[which].id, "", at.x, at.y, smallKnob);
        k.setCap (cap, lineWhite, isClear);
        setTravel (k);
        return k;
    };
    auto& speed = fixed (tempo, tempoX, rows[0], pink, true);
    auto& late = fixed (swing, tempoX, rows[0], pink, true);
    pairWithFunc (speed, late);
    fixed (drive, driveX, rows[0], black, false);
    fixed (tone, driveX, rows[1], black, false);
    fixed (volume, volumeX, rows[0], black, false);
    watchValue ([this] { return parameter (knobSpecs[tempo].id); }, [this] (float share) { return juce::String (parameter (knobSpecs[tempo].id)->convertFrom0to1 (share), 1); });
    watchValue ([this] { return parameter (knobSpecs[swing].id); }, [] (float share) { return juce::String (juce::roundToInt (75.0f * share)); });
    for (const int k : { drive, tone, volume })
        watchValue (knobSpecs[k].id);
}

void VolcaNubassEditor::addButtons()
{
    using namespace place;
    keyColours = { juce::Colour (0xff24272c), juce::Colour (0xffff8a8a), juce::Colour (0xff24272c), juce::Colour (0xffff6a6a) };
    addPlayKey (columns[0], buttonY, jumpJob);
    addRecordKey (columns[1], buttonY);
    addStepModeKey (columns[2], buttonY, activeSteps);
    addMemoryKey (columns[6], buttonY);
    addFuncKey (columns[7], buttonY);
    keyColours.rest = juce::Colour (0xffaab0ba);
    addMarkKey (transposeJob, columns[3], buttonY, "TRANSPOSE:  then a step's key lifts its note by an octave (lit) or two (blinking). With FUNC, RAND.: by chance");
    addMarkKey (accentJob, columns[4], buttonY, "ACCENTS:  then a step's key stresses its note half way (lit) or in full (blinking). With FUNC, RAND.: by chance");
    addMarkKey (slideJob, columns[5], buttonY, "SLIDES:  then a step's key makes its note glide into the next one, fast (lit) or slowly (blinking). With FUNC, RAND.: by chance");
}

void VolcaNubassEditor::addKeys()
{
    using namespace place;
    static constexpr std::uint32_t whiteKeys = 1u << 1 | 1u << 4 | 1u << 6 | 1u << 9 | 1u << 11 | 1u << 13; // the sharps of a keyboard from A
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < TouchKeyEditor::numKeys; ++i)
    {
        const auto at = picture.spot (keyX + keyStep * (float) i, keyY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, red, keyHeight, 74);
        k.drawSign = [i] (juce::Graphics& g, juce::Point<float> c)
        {
            g.setColour ((whiteKeys >> i & 1u) != 0 ? juce::Colour (0xff1c1d1f) : juce::Colour (0xffeceeef));
            g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 18.0f, juce::Font::bold)));
            g.drawText (juce::String (i + 1), juce::Rectangle<float> (44.0f, 18.0f).withCentre (c.translated (0.0f, 22.0f)), juce::Justification::centred, false);
        };
        wireKey (k, i);
        places.push_back (picture.spot (keyX + keyStep * (float) i, lampY));
    }
    lightRow (places, red, [this] { return lowerLights(); }, 8);
}

// ---- The marks of a step

int VolcaNubassEditor::markOf (int whichJob, int step) const
{
    const auto p = machine.sequencer().pattern (machine.shownSequence());
    const auto has = [&] (int row) { return (p.hits[(size_t) row] >> step & 1) != 0; };
    switch (whichJob)
    {
        case transposeJob: return has (octaveRow) ? 1 : has (twoOctavesRow) ? 2 : 0;
        case accentJob:    return has (halfAccentRow) ? 1 : has (fullAccentRow) ? 2 : 0;
        case slideJob:     return has (shortSlideRow) ? 1 : has (longSlideRow) ? 2 : 0;
        default:           return 0;
    }
}

void VolcaNubassEditor::setMark (int whichJob, int step, int value)
{
    const int now = machine.shownSequence();
    const auto set = [&] (int row, bool on) { machine.sequencer().setHit (now, row, step, on); };
    set (whichJob == transposeJob ? octaveRow : whichJob == accentJob ? halfAccentRow : shortSlideRow, value == 1);
    set (whichJob == transposeJob ? twoOctavesRow : whichJob == accentJob ? fullAccentRow : longSlideRow, value == 2);
    if (auto n = notes.note (now, 0, step); whichJob == slideJob && n.isThere())
    {
        n.slide = value > 0;
        notes.setNote (now, 0, step, n);
    }
}

// ---- What the keys do

void VolcaNubassEditor::pressWithFunc (int key)
{
    static constexpr const char* toggles[] = { "wave", "lfoWave", "lfoAmp", "lfoPitch", "lfoCutoff", "lfoSync", "sustain" };
    const int now = machine.shownSequence();
    if (key < 7)
        return toggle (toggles[key]);
    switch (key)
    {
        case 7: case 8:
            machine.shiftSequence (now, key == 7 ? -1 : 1);
            machine.edited();
            return say (key == 7 ? "bAcK" : "Ford");
        case 9:  return toggle ("recordKnobs");
        case 10: machine.motion().clear (now, 0); break;
        case 11: clearMarks (transposeJob); break;
        case 12: clearMarks (accentJob); break;
        case 13: clearMarks (slideJob); break;
        case 14: machine.sequencer().skipNone (now); break;
        default:
            clearAll();
            for (const int whichJob : { (int) transposeJob, (int) accentJob, (int) slideJob })
                clearMarks (whichJob);
            break;
    }
    machine.edited();
    say ("CLr");
}

void VolcaNubassEditor::showSettingsMenu()
{
    juce::PopupMenu menu;
    showSyncMenu (menu);
    showMotionMenu (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (digits), [safe = juce::Component::SafePointer<VolcaNubassEditor> (this)] (int chosen)
    {
        if (safe != nullptr)
            safe->pickSync (chosen);
    });
}

// ---- What the panel shows

juce::String VolcaNubassEditor::funcHint (int key) const
{
    const auto on = [this] (const char* id) { return choiceOf (id) != 0 ? juce::String (": now on") : juce::String (": now off"); };
    const auto wave = [this] (const char* id, const char* first) { return ":  now " + juce::String (choiceOf (id) != 0 ? "square" : first); };
    switch (key)
    {
        case 0:  return "VTO WAVE" + wave ("wave", "sawtooth");
        case 1:  return "LFO WAVE" + wave ("lfoWave", "triangle");
        case 2:  return "LFO TARGET AMP:  the LFO moves the loudness" + on ("lfoAmp");
        case 3:  return "LFO TARGET PITCH:  the LFO moves the pitch" + on ("lfoPitch");
        case 4:  return "LFO TARGET CUTOFF:  the LFO moves the filter" + on ("lfoCutoff");
        case 5:  return "LFO SYNC:  the LFO starts with every note" + on ("lfoSync");
        case 6:  return "SUSTAIN:  the filter's envelope holds while a key is down" + on ("sustain");
        case 7:  return "SHIFT <<:  everything in the sequence comes a step earlier";
        case 8:  return "SHIFT >>:  everything in the sequence comes a step later";
        case 9:  return "MOTION ON/OFF:  REC writes down the knobs you turn" + on ("recordKnobs");
        case 10: return "MOTION CLEAR:  every recorded knob of this sequence";
        case 11: return "CLEAR TRANSPOSE:  no step is lifted any more";
        case 12: return "CLEAR ACCENTS:  no step is stressed any more";
        case 13: return "CLEAR SLIDES:  no step slides any more";
        case 14: return "CLEAR ACT. STEP:  no step is left out any more";
        default: return "CLEAR ALL:  every note, every mark and every recorded knob of this sequence";
    }
}

juce::String VolcaNubassEditor::ownJobHint (int key) const
{
    static constexpr const char* words[3][3] = { { "at its own octave", "up an octave", "up two octaves" }, { "no accent", "half an accent", "a full accent" }, { "no slide", "a short slide to the next", "a long slide to the next" } };
    const int which = job == transposeJob ? 0 : job == accentJob ? 1 : 2, step = stepOf (key);
    return "STEP " + juce::String (step + 1) + ":  " + words[which][markOf (job, step)] + "; click for the next of the three";
}

std::uint32_t VolcaNubassEditor::lowerLights() const
{
    std::uint32_t lights = 0;
    const auto light = [&lights] (int i, bool isOn) { lights |= isOn ? 1u << i : 0u; };
    static constexpr const char* ids[] = { "wave", "lfoWave", "lfoAmp", "lfoPitch", "lfoCutoff", "lfoSync", "sustain" };
    for (int i = 0; i < 7; ++i)
        light (i, choiceOf (ids[i]) != 0);
    const auto pattern = machine.sequencer().pattern (machine.shownSequence());
    light (9, choiceOf ("recordKnobs") != 0);
    light (10, machine.motion().hasMoves (machine.shownSequence(), 0));
    light (11, (pattern.hits[octaveRow] | pattern.hits[twoOctavesRow]) != 0);
    light (12, (pattern.hits[halfAccentRow] | pattern.hits[fullAccentRow]) != 0);
    light (13, (pattern.hits[shortSlideRow] | pattern.hits[longSlideRow]) != 0);
    light (14, pattern.skipped != 0);
    light (15, notes.hasNotes (machine.shownSequence(), 0));
    return lights;
}

juce::Colour VolcaNubassEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xffffc0b8) : red; }
juce::String VolcaNubassEditor::moveText (int k, float share) const { return knobWord (k, share); }

void VolcaNubassEditor::showOwn()
{
    tube->setGlow (synth.glow());
    // PITCH turned while FUNC is lit comes to rest on a semitone.
    auto* p = parameter (knobSpecs[pitch].id);
    if (! func)
        pitchBefore = p->getValue();
    else if (! juce::exactlyEqual (p->getValue(), pitchBefore) && ! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
        p->setValueNotifyingHost (pitchBefore = std::round (24.0f * p->getValue()) / 24.0f);
}
} // namespace omega::volcanubass
