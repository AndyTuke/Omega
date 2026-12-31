#include "UI/VolcaFmEditor.h"

#include "Plugin/VolcaFmProcessor.h"
#include "UI/VolcaFmPrint.h"

#include <UI/PrintedWord.h>
#include <omega_volcafm_art.h>

namespace omega::volcafm
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // a knob's travel, either way from the top
constexpr int smallKnob = 37, keyHeight = 86, numDigits = 9;
const juce::Colour lineWhite (0xffffe4e4), pink (0xffe0707c), black (0xff17171a), blackLine (0xff48484d), turquoise (0xff62e0cf), blue (0xff6fe8ff), ghostBlue (0xff0d2229);

void setTravel (PanelKnob& k) { k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn); }

// What EDIT goes through: first the operator's own, then those of the whole sound. On the display it has four characters.
struct Item { const char *shown, *name; int where; bool ofOperator; };
constexpr int numOperatorItems = byte::perOperator;
constexpr Item items[] =
{
    { "LEUL", "LEVEL:  how loud it is, or how much it changes the one it feeds", byte::level, true },
    { "COAr", "COARSE:  its pitch as a multiple of the note's; 0 is a half", byte::coarse, true },
    { "FInE", "FINE:  hundredths more of that", byte::fine, true },
    { "dEtn", "DETUNE:  7 is none", byte::detune, true },
    { "Fr'd", "MODE:  0 follows the note, 1 stays at a fixed pitch", byte::mode, true },
    { "rAt1", "RATE 1:  how fast it starts", byte::rate1, true },
    { "rAt2", "RATE 2:  how fast it goes on to level 2", byte::rate2, true },
    { "rAt3", "RATE 3:  how fast it goes on to level 3, where a held note stays", byte::rate3, true },
    { "rAt4", "RATE 4:  how fast it ends when the key is let go", byte::rate4, true },
    { "LEU1", "LEVEL 1:  where it starts to", byte::level1, true },
    { "LEU2", "LEVEL 2:  where it goes next", byte::level2, true },
    { "LEU3", "LEVEL 3:  where a held note stays", byte::level3, true },
    { "LEU4", "LEVEL 4:  where it ends, and starts from; above 0 it never falls silent", byte::level4, true },
    { "UELo", "VELOCITY:  how much a harder touch makes of it", byte::velocity, true },
    { "rSCL", "RATE SCALING:  how much faster its envelope is up the keyboard", byte::rateScaling, true },
    { "A SW", "AMPLITUDE SENSITIVITY:  how much the LFO moves its level", byte::ampSensitivity, true },
    { "brPt", "BREAK POINT:  the note its level changes to the left and right of; 39 is middle C", byte::breakPoint, true },
    { "LFt",  "LEFT DEPTH:  how much its level changes down the keyboard", byte::leftDepth, true },
    { "rI't", "RIGHT DEPTH:  how much its level changes up the keyboard", byte::rightDepth, true },
    { "LCrU", "LEFT CURVE:  0 falls evenly, 1 falls faster and faster, 2 rises faster and faster, 3 rises evenly", byte::leftCurve, true },
    { "rCrU", "RIGHT CURVE:  0 falls evenly, 1 falls faster and faster, 2 rises faster and faster, 3 rises evenly", byte::rightCurve, true },
    { "ALGo", "ALGORITHM:  how the six operators feed each other", byte::algorithm, false },
    { "FEEd", "FEEDBACK:  how much one operator feeds itself", byte::feedback, false },
    { "SYnC", "OSCILLATOR SYNC:  1 starts every wave with the note", byte::oscSync, false },
    { "LFoS", "LFO SPEED", byte::lfoSpeed, false },
    { "LFod", "LFO DELAY:  how long it waits after a note", byte::lfoDelay, false },
    { "LFoP", "LFO PITCH DEPTH", byte::lfoPitchDepth, false },
    { "LFoA", "LFO AMPLITUDE DEPTH:  for the operators sensitive to it", byte::lfoAmpDepth, false },
    { "LFoU", "LFO WAVE:  0 triangle, 1 falling, 2 rising, 3 square, 4 sine, 5 at random", byte::lfoWave, false },
    { "LFoY", "LFO SYNC:  1 starts it with the first note", byte::lfoSync, false },
    { "PSnS", "PITCH SENSITIVITY:  how far the LFO moves the pitch at its full depth", byte::pitchSensitivity, false },
    { "trnS", "TRANSPOSE:  in semitones; 24 is none", byte::transpose, false },
    { "Prt1", "PITCH RATE 1", byte::pitchRate1, false },
    { "Prt2", "PITCH RATE 2", byte::pitchRate1 + 1, false },
    { "Prt3", "PITCH RATE 3", byte::pitchRate1 + 2, false },
    { "Prt4", "PITCH RATE 4", byte::pitchRate1 + 3, false },
    { "PLU1", "PITCH LEVEL 1:  50 is the note's own pitch", byte::pitchLevel1, false },
    { "PLU2", "PITCH LEVEL 2", byte::pitchLevel1 + 1, false },
    { "PLU3", "PITCH LEVEL 3:  where a held note stays", byte::pitchLevel1 + 2, false },
    { "PLU4", "PITCH LEVEL 4:  where it starts from and ends", byte::pitchLevel1 + 3, false },
};
constexpr int numItems = (int) std::size (items);

// Letters as seven bars can show them.
juce::String forDigits (const juce::String& s)
{
    juce::String out;
    for (auto c : s.toUpperCase())
        switch (c)
        {
            case 'B': out << 'b'; break;
            case 'D': out << 'd'; break;
            case 'N': out << 'n'; break;
            case 'O': out << '0'; break;
            case 'Q': out << 'q'; break;
            case 'R': out << 'r'; break;
            case 'T': out << 't'; break;
            case 'V': out << 'U'; break;
            case 'Y': out << 'y'; break;
            default:  out << juce::String::charToString (c); break;
        }
    return out;
}
juce::String withSign (int v) { return (v > 0 ? "+" : "") + juce::String (v); }
juce::String twoPlaces (int v) { return juce::String (v).paddedLeft ('0', 2); }
constexpr int menuPrograms = 100, menuSaves = 200, menuActions = 300;
enum Action { loadSound = menuActions, exportOne, exportFirst, exportSecond, rename, startPlain, dropChanges };
} // namespace

VolcaFmEditor::VolcaFmEditor (VolcaFmProcessor& p) : NoteKeyEditor (p, picture, p.notes()), synth (p)
{
    hideTitle();
    setFace ({ omega_volcafm_art::facevolcafm_jpg, omega_volcafm_art::facevolcafm_jpgSize }, false);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);
    addDisplay();
    addCustom (std::make_unique<PrintedWord> (status, [] { return juce::String ("SYNC:  click for the DAW's tempo and the pulses at the two SYNC sockets"); }, [this]
    {
        juce::PopupMenu menu;
        showSyncMenu (menu);
        menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [safe = juce::Component::SafePointer<VolcaFmEditor> (this)] (int chosen) { if (safe != nullptr) safe->pickSync (chosen); });
    }), picture.box (1264, 35, 1311, 59).toNearestInt());

    static const PatchBay sockets = VolcaFmEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) picture.x (x), (double) picture.y (place::socketY), true }; };
    patchBay (sockets, { at ("sync", false, 1234), at ("syncOut", true, 1334), at ("mix", true, 1434) }, false);
    setRoundJacks();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

// ---- Making the controls

void VolcaFmEditor::addKnobs()
{
    using namespace place;
    const auto add = [&] (int which, float x, float y)
    {
        addMotionKnob (which, { knobSpecs[which].id }, x, y, smallKnob, [this, which] (PanelKnob& k)
        {
            k.setCap (pink, lineWhite, true);
            setTravel (k);
            k.setDescription ([this, which] { return juce::String (knobSpecs[which].name).toUpperCase() + ":  " + moveText (which, parameter (knobSpecs[which].id)->getValue()); });
        }, [] (EndlessKnob& k) { k.setCap (pink, lineWhite, true); });
    };
    static constexpr int inColumns[4][2] = { { modAttack, modDecay }, { carAttack, carDecay }, { lfoRate, lfoDepth }, { -1, algorithm } };
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 2; ++r)
            if (inColumns[c][r] >= 0)
                add (inColumns[c][r], columns[c], rows[r]);
    add (arpType, right[0], rightY);
    add (arpDiv, right[1], rightY);

    const auto fixed = [this] (const char* id, float x, float y, juce::Colour cap, juce::Colour line, bool isClear) -> PanelKnob&
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (id, "", at.x, at.y, smallKnob);
        k.setCap (cap, line, isClear);
        setTravel (k);
        return k;
    };
    pairWithFunc (arpType, fixed (knobSpecs[chorusDepth].id, right[0], rightY, pink, lineWhite, true));
    pairWithFunc (arpDiv, fixed (knobSpecs[reverbDepth].id, right[1], rightY, pink, lineWhite, true));
    fixed (knobSpecs[tempo].id, right[2], rightY, pink, lineWhite, true);
    fixed (knobSpecs[volume].id, right[3], rightY, black, blackLine, false);
    programKnob = &fixed ("program", columns[3], rows[0], black, blackLine, false);
    programKnob->setDescription ([this] { return "PROGRAM " + juce::String (programNow() + 1) + ":  " + programName (programNow()) + "  |  click the display for the list"; });

    auto made = std::make_unique<EndlessKnob> (status, [this] { return itemHint(); }, [this] (int by) { moveItem (by); });
    made->setCap (black, blackLine);
    itemKnob = made.get();
    addCustom (std::move (made), PanelKnob::boundsFor (picture.spot (columns[3], rows[0]), juce::roundToInt ((float) smallKnob * 1.22f)));

    // The sliders. In EDIT the second is one of its own, for the number chosen.
    const int travel = juce::roundToInt (sliderTravel * picture.scaleY);
    const auto slider = [&] (int which, float x) -> PanelKnob&
    {
        const auto at = picture.spot (x, sliderY);
        auto& f = blockFader (knobSpecs[which].id, at.x, at.y, travel);
        f.setLight (turquoise, true);
        return f;
    };
    slider (transpose, sliders[0]).setDescription ([this] { return "TRANSPOSE:  " + moveText (transpose, parameter (knobSpecs[transpose].id)->getValue()); });
    velocitySlider = &slider (velocity, sliders[1]);
    velocitySlider->setDescription ([this] { return "VELOCITY:  " + moveText (velocity, parameter (knobSpecs[velocity].id)->getValue()) + ", for every note that begins"; });
    auto value = std::make_unique<PanelKnob> (status, PanelKnob::Kind::faderUp, [this] (double to) { setValue (juce::roundToInt (to * volcafm::mostOf (items[item].where))); });
    value->setBody (OmegaLookAndFeel::Body::block);
    value->setLight (turquoise, true);
    value->setDescription ([this] { return itemHint(); });
    valueSlider = value.get();
    addCustom (std::move (value), velocitySlider->getBounds());
}

void VolcaFmEditor::addButtons()
{
    using namespace place;
    const KeyColours usualColours { juce::Colour (0xff86d3c8), juce::Colour (0xffd6fff8), juce::Colour (0xff86d3c8), juce::Colour (0xffff5a62) };
    octaveDown = &button (columns[0], buttonY, usualColours.rest, usualColours.lit, [this] { return editing ? juce::String ("OPERATOR -:  which operator is edited, A for all of them") : juce::String ("OCTAVE:  the keyboard an octave lower"); });
    octaveUp = &button (columns[1], buttonY, usualColours.rest, usualColours.lit, [this] { return editing ? juce::String ("OPERATOR +:  which operator is edited, A for all of them") : juce::String ("OCTAVE:  the keyboard an octave higher"); });
    octaveDown->onDown = [this] (bool) { editing ? moveOperator (-1) : setChoice ("keyOctave", juce::jmax (0, choiceOf ("keyOctave") - 1)); refresh(); };
    octaveUp->onDown = [this] (bool) { editing ? moveOperator (1) : setChoice ("keyOctave", juce::jmin (6, choiceOf ("keyOctave") + 1)); refresh(); };
    saveKey = &button (columns[2], buttonY, usualColours.rest, usualColours.lit, [this]
    {
        return editing ? juce::String ("EXPORT:  sounds as a .syx file, which other FM machines and programs can read")
                       : "SAVE:  keeps the sound as it is now, in one of the 64 places. With FUNC, or a right-click, EXPORT: a .syx file" + juce::String (synth.programs().editedIndex() == programNow() ? ". It has changes that are not saved" : "");
    });
    saveKey->onDown = [this] (bool secondary) { takeFunc (secondary) || editing ? showExportMenu() : showSaveMenu(); };
    editKey = &button (columns[3], buttonY, juce::Colour (0xffa8794f), juce::Colour (0xffffc07a), [] { return juce::String ("EDIT:  lit, PROGRAM picks one of the numbers the sound is made of, the arrows choose the operator and the second slider sets it"); });
    editKey->onDown = [this] (bool) { toggleEdit(); };

    keyColours = usualColours;
    addPlayKey (right[0], buttonY);
    addRecordKey (right[1], buttonY, true);
    addMemoryKey (right[2], buttonY);
    keyColours = { juce::Colour (0xffe89aa6), juce::Colour (0xffffe3e8), {}, {} };
    addFuncAndStepKey (right[3], buttonY);
}

void VolcaFmEditor::addKeys()
{
    using namespace place;
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < TouchKeyEditor::numKeys; ++i)
    {
        const auto at = picture.spot (keyX + keyStep * (float) i, keyY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, turquoise, keyHeight, 64);
        k.setLamp (false);
        wireKey (k, i);
        places.push_back (picture.spot (keyX + keyStep * (float) i, lampY));
    }
    lightRow (places, blue, [this] { return func ? functionsOn() : keyLights(); }, 9);

    for (int s = 0; s < numSharps; ++s)
    {
        const auto at = picture.spot (sharpX (s), sharpY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, turquoise, 74, 62);
        k.setLamp (false);
        const int key = TouchKeyEditor::numKeys + s;
        k.setHint ([this, key] { return keyboardHint (key); }, &status);
        k.onDown = [this, key] (bool secondary) { pressKeyboard (key, secondary); refresh(); };
        k.onUp = [this] { machine.letGoOfKeys(); };
        sharps[(size_t) s] = &k;
    }
}

void VolcaFmEditor::addDisplay()
{
    const auto middle = picture.spot (581, 75);
    const int wide = 366;
    addDigits (juce::Rectangle<int> (wide, wide * DigitDisplay::height / DigitDisplay::widthOf (numDigits)).withCentre (middle), [this]
    {
        return editing ? itemHint() + "  |  scroll to change it"
                       : "PROGRAM " + juce::String (programNow() + 1) + ":  " + programName (programNow()) + (synth.programs().editedIndex() == programNow() ? ", with changes not saved" : "")
                             + "  |  click for the list, to name it or to load sounds from a .syx file";
    }, [this] (int way)
    {
        if (editing)
            setValue (valueNow() + way);
        else
            setChoice ("program", juce::jlimit (0, ProgramBank::size - 1, programNow() + way));
        refresh();
    }, [this] { showProgramMenu(); }, numDigits);
    digits->setColours (blue, ghostBlue);
    digits->setOnLeft();

    watchValue ([this] { return parameter ("program"); }, [this] (float) { return twoPlaces (programNow() + 1) + " " + forDigits (programName (programNow())); });
    static constexpr const char* shown[numKnobs] = { "trnS ", "UELo ", "MdAt ", "MddC ", "CrAt ", "CrdC ", "LFor ", "LFod ", "ALG ", "ArP ", "dIU ", "Chor ", "rEUb ", "tEMP ", "UoL " };
    for (int k = 0; k < numKnobs; ++k)
        watchValue ([this, k] { return parameter (knobSpecs[k].id); }, [this, k] (float share)
        {
            const auto text = k < numMotionKnobs ? juce::String() : k == tempo ? juce::String (parameter (knobSpecs[tempo].id)->convertFrom0to1 (share), 1) : juce::String (juce::roundToInt (127.0f * share));
            const int v = k < numMotionKnobs ? valueAt (k, share) : 0;
            return shown[k] + (k >= numMotionKnobs ? text
                               : k == transpose    ? juce::String (transposeBy (v, choiceOf ("transposeNotes") != 0))
                               : k == algorithm    ? (v == 0 ? juce::String ("0Un") : twoPlaces (v))
                               : k == arpType      ? forDigits (arpTypeNames[v - 1])
                               : k == arpDiv       ? juce::String (arpDivNames[v - 1]).replaceCharacter ('/', '-')
                                                   : juce::String (v));
        });
}

int VolcaFmEditor::noteOfKey (int key) const
{
    static constexpr int ofNatural[7] = { 0, 2, 4, 6, 7, 9, 11 }; // F G A B C D E
    if (key < 0 || key >= TouchKeyEditor::numKeys + place::numSharps)
        return -1;
    const int natural = key < TouchKeyEditor::numKeys ? key : place::afterNatural[key - TouchKeyEditor::numKeys];
    return 41 + 12 * (choiceOf ("keyOctave") - 3 + natural / 7) + ofNatural[natural % 7] + (key < TouchKeyEditor::numKeys ? 0 : 1);
}

// ---- What the keys do

void VolcaFmEditor::pressWithFunc (int key)
{
    const int now = machine.shownSequence();
    auto& motion = machine.motion();
    switch (key)
    {
        case 0:  return setChoice ("voiceMode", choiceOf ("voiceMode") == mono ? poly : mono);
        case 1:  return setChoice ("voiceMode", choiceOf ("voiceMode") == unison ? poly : unison);
        case 2:  return toggle ("chorus");
        case 3:  return toggle ("reverb");
        case 4:  return toggle ("arp");
        case 5:  return randomiseProgram();
        case 6: case 7: case 8: return setChoice ("tempoDivide", key - 6);
        case 9:  return toggle ("warp");
        case 10: return toggle ("transposeNotes");
        case 11: motion.setOn (now, 0, ! motion.isOn (now, 0)); break;
        case 12: return toggle ("smooth");
        case 13: motion.clear (now, 0); break;
        case 14: machine.sequencer().skipNone (now); break;
        default: clearAll(); break;
    }
    machine.edited();
}

juce::String VolcaFmEditor::funcHint (int key) const
{
    const auto on = [this] (const char* id) { return choiceOf (id) != 0 ? juce::String (": now on") : juce::String (": now off"); };
    const auto now = [] (bool is) { return is ? juce::String (", as now") : juce::String(); };
    switch (key)
    {
        case 0:  return "MONO:  one note at a time" + now (choiceOf ("voiceMode") == mono) + "; again for six";
        case 1:  return "UNISON:  all six voices on one note" + now (choiceOf ("voiceMode") == unison) + "; again for six notes";
        case 2:  return "CHORUS:  with FUNC, the ARP's TYPE knob is how much" + on ("chorus");
        case 3:  return "REVERB:  with FUNC, the ARP's DIV knob is how much" + on ("reverb");
        case 4:  return "ARP:  the notes held, or those of the sequence, play one after another" + on ("arp");
        case 5:  return "PROGRAM RANDOM:  changes the sound by chance. It can come out loud. What was saved stays as it is";
        case 6: case 7: case 8: return "TEMPO " + juce::String (key == 6 ? "1/1:  the sequence plays at the tempo" : key == 7 ? "1/2:  half as fast" : "1/4:  a quarter as fast") + now (choiceOf ("tempoDivide") == key - 6);
        case 9:  return "WARP ACTIVE STEP:  with steps left out, the others last longer, so that the sequence takes as long as before" + on ("warp");
        case 10: return "TRANSPOSE NOTE:  the slider moves by semitones instead of octaves" + on ("transposeNotes");
        case 11: return "MOTION SEQUENCE:  this sequence's recorded knobs play: now " + juce::String (machine.motion().isOn (machine.shownSequence(), 0) ? "on" : "off");
        case 12: return "SMOOTH:  recorded knobs glide from step to step instead of jumping" + on ("smooth");
        case 13: return "CLEAR MOTION:  every recorded knob of this sequence";
        case 14: return "CLEAR ACT.STEP:  no step is left out any more";
        default: return "CLEAR ALL:  every note and every recorded knob of this sequence";
    }
}

std::uint32_t VolcaFmEditor::functionsOn() const
{
    std::uint32_t lights = 1u << (6 + choiceOf ("tempoDivide"));
    const auto light = [&lights] (int i, bool isOn) { lights |= isOn ? 1u << i : 0u; };
    const int now = machine.shownSequence();
    light (0, choiceOf ("voiceMode") == mono);
    light (1, choiceOf ("voiceMode") == unison);
    light (2, choiceOf ("chorus") != 0);
    light (3, choiceOf ("reverb") != 0);
    light (4, choiceOf ("arp") != 0);
    light (9, choiceOf ("warp") != 0);
    light (10, choiceOf ("transposeNotes") != 0);
    light (11, machine.motion().isOn (now, 0));
    light (12, choiceOf ("smooth") != 0);
    light (13, machine.motion().hasMoves (now, 0));
    light (14, machine.sequencer().pattern (now).skipped != 0);
    light (15, notes.hasNotes (now, 0));
    return lights;
}

// ---- Programs

juce::String VolcaFmEditor::programName (int index) const { return juce::String (nameOf (synth.programs().heard (index))); }

void VolcaFmEditor::saveProgramTo (int index)
{
    auto& bank = synth.programs();
    const auto sound = bank.heard (programNow());
    if (index != programNow())
        bank.discardEdit(); // the place it came from stays as it was
    bank.store (index, sound);
    setChoice ("program", index);
    machine.edited();
    say ("SAUE " + twoPlaces (index + 1));
}

// Another way of wiring, other ratios and envelopes: small ratios far more often than big ones, so that most of it can be played.
void VolcaFmEditor::randomiseProgram()
{
    auto p = synth.programs().heard (programNow());
    const auto put = [&p] (int which, int value) { p[(size_t) which] = (std::uint8_t) juce::jlimit (0, volcafm::mostOf (which), value); };
    const auto between = [this] (int least, int most) { return least + dice.nextInt (most - least + 1); };
    const int wiring = between (0, 31);
    put (byte::algorithm, wiring);
    put (byte::feedback, between (0, 7));
    const bool isStruck = dice.nextBool();
    for (int o = 0; o < 6; ++o)
    {
        const auto at = [o] (int which) { return byte::of (o, which); };
        const bool feeds = isModulator (wiring, o);
        const int ratios[] = { 0, 1, 1, 1, 1, 2, 2, 3, 3, 4, 5, 7, 9, 14 };
        put (at (byte::coarse), feeds ? ratios[dice.nextInt ((int) std::size (ratios))] : ratios[dice.nextInt (7)]);
        put (at (byte::fine), feeds && between (0, 4) == 0 ? between (0, 99) : 0);
        put (at (byte::mode), 0);
        put (at (byte::detune), between (4, 10));
        put (at (byte::level), feeds ? between (40, 86) : between (78, 90));
        const int attack = isStruck ? between (90, 99) : between (40, 80), fall = isStruck ? between (30, 65) : between (20, 45), end = between (45, 80);
        const int rates[] = { attack, fall, fall - 8, end }, levels[] = { 99, between (60, 95), isStruck ? between (0, 30) : between (70, 95), 0 };
        for (int i = 0; i < 4; ++i)
        {
            put (at (byte::rate1 + i), rates[i]);
            put (at (byte::level1 + i), levels[i]);
        }
        put (at (byte::velocity), feeds ? between (1, 6) : between (0, 2));
    }
    synth.programs().edit (programNow(), p);
    machine.edited();
    say ("rAnd0M");
}

void VolcaFmEditor::showProgramMenu()
{
    juce::PopupMenu menu;
    for (int half = 0; half < 2; ++half)
    {
        juce::PopupMenu list;
        for (int i = 32 * half; i < 32 * (half + 1); ++i)
        {
            if (i % 32 == 16)
                list.addColumnBreak();
            list.addItem (menuPrograms + i, juce::String (i + 1) + "  " + programName (i), true, i == programNow());
        }
        menu.addSubMenu (half == 0 ? "Sounds 1 to 32" : "Sounds 33 to 64", list);
    }
    menu.addSeparator();
    menu.addItem (rename, "Name this sound...");
    menu.addItem (startPlain, "Start from a plain sine wave");
    menu.addItem (dropChanges, "Back to the sound as it was saved", synth.programs().editedIndex() == programNow());
    menu.addSeparator();
    menu.addItem (loadSound, "Load sounds from a .syx file...");
    juce::PopupMenu exports;
    exports.addItem (exportOne, "This sound...");
    exports.addItem (exportFirst, "Sounds 1 to 32...");
    exports.addItem (exportSecond, "Sounds 33 to 64...");
    menu.addSubMenu ("Export as a .syx file", exports);
    menu.addSeparator();
    showSyncMenu (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [safe = juce::Component::SafePointer<VolcaFmEditor> (this)] (int chosen) { if (safe != nullptr) safe->pickFromMenu (chosen); });
}

void VolcaFmEditor::showSaveMenu()
{
    juce::PopupMenu menu;
    menu.addSectionHeader ("Save this sound over");
    for (int i = 0; i < ProgramBank::size; ++i)
    {
        if (i % 16 == 0 && i > 0)
            menu.addColumnBreak();
        menu.addItem (menuSaves + i, juce::String (i + 1) + "  " + juce::String (nameOf (synth.programs().stored (i))), true, i == programNow());
    }
    menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [safe = juce::Component::SafePointer<VolcaFmEditor> (this)] (int chosen) { if (safe != nullptr) safe->pickFromMenu (chosen); });
}

void VolcaFmEditor::showExportMenu()
{
    juce::PopupMenu menu;
    menu.addItem (exportOne, "Export this sound as a .syx file...");
    menu.addItem (exportFirst, "Export sounds 1 to 32...");
    menu.addItem (exportSecond, "Export sounds 33 to 64...");
    menu.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [safe = juce::Component::SafePointer<VolcaFmEditor> (this)] (int chosen) { if (safe != nullptr) safe->pickFromMenu (chosen); });
}

void VolcaFmEditor::pickFromMenu (int chosen)
{
    auto& bank = synth.programs();
    switch (chosen)
    {
        case 0: return;
        case loadSound:
            chooser = std::make_unique<juce::FileChooser> ("Load FM sounds", juce::File(), "*.syx");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<VolcaFmEditor> (this)] (const juce::FileChooser& c)
            {
                if (safe != nullptr && c.getResult() != juce::File())
                    safe->loadFile (c.getResult());
            });
            return;
        case exportOne:    return saveFile (-1);
        case exportFirst:  return saveFile (0);
        case exportSecond: return saveFile (32);
        case rename:       return askName();
        case startPlain:
        {
            auto p = plainProgram();
            volcafm::setName (p, programName (programNow()).toStdString());
            bank.edit (programNow(), p);
            break;
        }
        case dropChanges:  bank.discardEdit(); break;
        default:
            if (chosen >= menuPrograms && chosen < menuPrograms + ProgramBank::size)
                setChoice ("program", chosen - menuPrograms);
            else if (chosen >= menuSaves && chosen < menuSaves + ProgramBank::size)
                saveProgramTo (chosen - menuSaves);
            else
                pickSync (chosen);
            return refresh();
    }
    machine.edited();
    refresh();
}

void VolcaFmEditor::loadFile (const juce::File& file)
{
    juce::MemoryBlock data;
    const bool isRead = file.getSize() < 1 << 20 && file.loadFileAsData (data);
    const int now = programNow(), first = now < 32 ? 0 : 32;
    const auto taken = isRead ? synth.programs().takeSysEx (static_cast<const std::uint8_t*> (data.getData()), data.getSize(), now, first) : ProgramBank::Taken::nothing;
    if (taken == ProgramBank::Taken::nothing)
        return status.show ("There is no FM sound in " + file.getFileName());
    machine.edited();
    status.show (taken == ProgramBank::Taken::one ? programName (now) + " is loaded; SAVE keeps it in one of the places" : "32 sounds are loaded into " + juce::String (first + 1) + " to " + juce::String (first + 32));
    refresh();
}

void VolcaFmEditor::saveFile (int firstPlace)
{
    const auto name = firstPlace < 0 ? programName (programNow()) : "Sounds " + juce::String (firstPlace + 1) + " to " + juce::String (firstPlace + 32);
    chooser = std::make_unique<juce::FileChooser> ("Export FM sounds", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (juce::File::createLegalFileName (name) + ".syx"), "*.syx");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [safe = juce::Component::SafePointer<VolcaFmEditor> (this), firstPlace] (const juce::FileChooser& c)
    {
        if (safe == nullptr || c.getResult() == juce::File())
            return;
        auto& bank = safe->synth.programs();
        const auto bytes = firstPlace < 0 ? ProgramBank::sysExOf (bank.heard (safe->programNow())) : bank.bankSysEx (firstPlace);
        const bool isWritten = c.getResult().withFileExtension ("syx").replaceWithData (bytes.data(), bytes.size());
        safe->status.show (isWritten ? "Saved " + c.getResult().getFileName() : "Could not write " + c.getResult().getFullPathName());
    });
}

void VolcaFmEditor::askName()
{
    auto* window = new juce::AlertWindow ("Name this sound", "Up to ten letters:", juce::MessageBoxIconType::NoIcon, this);
    window->addTextEditor ("name", programName (programNow()));
    window->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create ([self = juce::Component::SafePointer<VolcaFmEditor> (this), window] (int result)
    {
        if (result != 1 || self == nullptr)
            return;
        auto& bank = self->synth.programs();
        auto p = bank.heard (self->programNow());
        volcafm::setName (p, window->getTextEditorContents ("name").trim().toStdString());
        bank.edit (self->programNow(), p);
        self->machine.edited();
        self->refresh();
    }), true);
}

// ---- EDIT

void VolcaFmEditor::toggleEdit()
{
    editing = ! editing;
    refresh();
}

void VolcaFmEditor::moveItem (int way)
{
    item = juce::jlimit (0, numItems - 1, item + way);
    refresh();
}
void VolcaFmEditor::moveOperator (int way)
{
    op = (op + way + 7) % 7;
    if (! items[item].ofOperator)
        item = 0;
    refresh();
}

int VolcaFmEditor::valueNow() const
{
    const auto& i = items[item];
    return synth.programs().heard (programNow())[(size_t) (i.ofOperator ? byte::of (juce::jmin (op, 5), i.where) : i.where)];
}

void VolcaFmEditor::setValue (int value)
{
    const auto& i = items[item];
    const auto v = (std::uint8_t) juce::jlimit (0, volcafm::mostOf (i.where), value);
    auto p = synth.programs().heard (programNow());
    const auto before = p;
    if (! i.ofOperator)
        p[(size_t) i.where] = v;
    else
        for (int o = 0; o < 6; ++o)
            if (op == o || op == 6)
                p[(size_t) byte::of (o, i.where)] = v;
    if (p == before)
        return;
    synth.programs().edit (programNow(), p);
    machine.edited();
    refresh();
}

juce::String VolcaFmEditor::itemWord() const
{
    const auto& i = items[item];
    const int v = valueNow() + (i.where == byte::algorithm && ! i.ofOperator ? 1 : 0);
    return (i.ofOperator ? (op == 6 ? juce::String ("A") : juce::String (op + 1)) : juce::String (" ")) + " " + juce::String (i.shown).paddedRight (' ', 4) + juce::String (v).paddedLeft (' ', 3);
}

juce::String VolcaFmEditor::itemHint() const
{
    const auto& i = items[item];
    const int v = valueNow() + (i.where == byte::algorithm && ! i.ofOperator ? 1 : 0);
    const auto algorithmNow = synth.programs().heard (programNow())[(size_t) byte::algorithm];
    const auto whose = ! i.ofOperator ? juce::String() : op == 6 ? juce::String ("ALL OPERATORS, ") : "OPERATOR " + juce::String (op + 1) + (isModulator (algorithmNow, op) ? " (a modulator), " : " (a carrier, which is heard), ");
    const auto words = juce::String (i.name);
    const auto name = words.upToFirstOccurrenceOf (":", false, false), about = words.fromFirstOccurrenceOf (":  ", false, false);
    return whose + name + ":  " + juce::String (v) + (about.isEmpty() ? juce::String() : "  |  " + about);
}

// ---- What the panel shows

juce::String VolcaFmEditor::moveText (int lane, float share) const
{
    const int v = valueAt (lane, share);
    switch (lane)
    {
        case transpose:
        {
            const bool byNotes = choiceOf ("transposeNotes") != 0;
            const int by = transposeBy (v, byNotes);
            return by == 0 ? juce::String ("none") : byNotes ? withSign (by) + (std::abs (by) == 1 ? " semitone" : " semitones") : withSign (by / 12) + (std::abs (by) == 12 ? " octave" : " octaves");
        }
        case algorithm: return v == 0 ? juce::String ("the program's own") : juce::String (v);
        case arpType:   return arpTypeNames[v - 1];
        case arpDiv:    return juce::String (arpDivNames[v - 1]) + " of a beat";
        case velocity:  return withSign (v);
        default:        return v == 0 ? juce::String ("as in the program") : withSign (v) + (lane == lfoRate || lane == lfoDepth ? juce::String() : v > 0 ? juce::String (", slower") : juce::String (", faster"));
    }
}

juce::String VolcaFmEditor::usualWord() const { return editing ? itemWord() : keysAreSteps() ? NoteKeyEditor::usualWord() : forDigits (programName (programNow())); }
juce::Colour VolcaFmEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xffe6fffb) : turquoise; }

void VolcaFmEditor::showOwn()
{
    for (int s = 0; s < place::numSharps; ++s)
        sharps[(size_t) s]->setLit (machine.isSounding (noteOfKey (TouchKeyEditor::numKeys + s)));
    editKey->setLit (editing);
    octaveDown->setLit (! editing && choiceOf ("keyOctave") < 3);
    octaveUp->setLit (! editing && choiceOf ("keyOctave") > 3);
    saveKey->setLit (synth.programs().editedIndex() == programNow());
    programKnob->setVisible (! editing);
    itemKnob->setVisible (editing);
    velocitySlider->setVisible (! editing);
    valueSlider->setVisible (editing);
    if (! valueSlider->isBeingTurned())
        valueSlider->showValue ((double) valueNow() / volcafm::mostOf (items[item].where));
}
} // namespace omega::volcafm
