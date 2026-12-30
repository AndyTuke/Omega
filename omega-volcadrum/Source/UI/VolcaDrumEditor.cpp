#include "UI/VolcaDrumEditor.h"

#include "Plugin/VolcaDrumProcessor.h"
#include "UI/VolcaDrumPrint.h"

#include <Sequencer/BeatMaker.h>
#include <omega_volcadrum_art.h>

namespace omega::volcadrum
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // a knob's travel, either way from the top
constexpr int smallKnob = 38, keyHeight = 90, flashTurns = 3, movesPerTurn = 3;
const juce::Colour black (0xff18181a), lineWhite (0xfff2ece2), dark (0xff96403c), bright (0xffff8078), red (0xffff3a2c);
constexpr const char* paramWords[] = { "BIT", "FLD", "DRV", "PAN", "GAN", "QPI" };
constexpr const char* paramNames[] = { "BIT:  fewer and fewer bits", "FLD:  the wave folder", "DRV:  overdrive", "PAN:  left to right", "GAN:  the level before the mix", "QPI:  whether the pitch keeps to semitones" };
constexpr const char* knobWords[numLayerKnobs] = { "PIT", "AMT", "RAT", "ATT", "REL" };
constexpr const char* waveWords[numWaveKnobs] = { "DEC", "BDY", "TUN" };

void setTravel (PanelKnob& k) { k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn); }
juce::String number (float share) { return juce::String (juce::roundToInt (255.0f * share)); } // the original counts to 255
juce::String eitherWay (float share) { const int n = juce::roundToInt (200.0f * share) - 100; return (n > 0 ? "+" : "") + juce::String (n); }
juce::String isOnOff (bool on) { return on ? ": now on" : ": now off"; }
} // namespace

VolcaDrumEditor::VolcaDrumEditor (VolcaDrumProcessor& p) : TouchKeyEditor (p, picture), synth (p)
{
    hideTitle();
    setFace ({ omega_volcadrum_art::facevolcadrum_jpg, omega_volcadrum_art::facevolcadrum_jpgSize }, false);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addScreen();
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);

    static const PatchBay sockets = VolcaDrumEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) picture.x (x), (double) picture.y (place::socketY), true }; };
    patchBay (sockets, { at ("sync", false, 1238), at ("syncOut", true, 1337), at ("mix", true, 1437) }, false);
    setRoundJacks();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

juce::String VolcaDrumEditor::muteId (int p) const { return partId (p, "Mute"); }
juce::String VolcaDrumEditor::paramId (int which) const { return partId (part(), which == semitoneParam ? "Semitones" : partKnobs[bit + which].id); }

// ---- Making the controls

void VolcaDrumEditor::addScreen()
{
    using namespace place;
    auto made = std::make_unique<VolcaDrumScreen> (status, [this] (int row, int which) -> juce::String
    {
        const auto whose = "PART " + juce::String (part() + 1) + ", LAYER " + (isBoth() ? "1-2" : juce::String (choiceOf ("layer") + 1)) + ":  ";
        switch (row)
        {
            case VolcaDrumScreen::sourceRow:    return whose + juce::String (sourceNames[which]).toLowerCase() + " as its sound source";
            case VolcaDrumScreen::modulatorRow: return whose + juce::String (which == riseFall ? "its pitch comes from above or below" : which == oscillate ? "its pitch swings to and fro" : "its pitch jumps about") + ", as far as AMOUNT and as fast as RATE say";
            case VolcaDrumScreen::shapeRow:     return whose + juce::String (which == linear ? "rises and falls in straight lines" : which == exponential ? "rises and falls in curves" : "four quick peaks, as far apart as ATTACK says, and then the fall");
            case VolcaDrumScreen::guideRow:     return "WAVE GUIDE:  a " + juce::String (choiceOf ("waveModel") != 0 ? "string" : "tube") + " all the parts ring through, as much as each part's SEND says. Click for the other";
            default:                        return "Program " + juce::String (synth.shownSequence() + 1) + ", kit " + juce::String (synth.kitNow() + 1) + "  |  click for the DAW's tempo and the SYNC sockets. Scroll for another part";
        }
    }, [this] (int way) { movePart (way); }, [this] (int row, int which)
    {
        const int now = choiceOf (layerId (layerNow(), "Sound"));
        switch (row)
        {
            case VolcaDrumScreen::sourceRow:    setSound (soundOf (which, modulatorOf (now), shapeOf (now))); break;
            case VolcaDrumScreen::modulatorRow: setSound (soundOf (sourceOf (now), which, shapeOf (now))); break;
            case VolcaDrumScreen::shapeRow:     setSound (soundOf (sourceOf (now), modulatorOf (now), which)); break;
            case VolcaDrumScreen::guideRow:     toggle ("waveModel"); break;
            default:                        showSettingsMenu(); return;
        }
        refresh();
    });
    digits = screen = made.get();
    addCustom (std::move (made), juce::Rectangle<int> (picture.spot (screenLeft, screenTop), picture.spot (screenRight, screenBottom)));
}

void VolcaDrumEditor::addKnobs()
{
    using namespace place;
    const auto clear = [] (PanelKnob& k) { k.setCap (bright, lineWhite, true); setTravel (k); };
    const auto clearHeld = [] (EndlessKnob& k) { k.setCap (bright, lineWhite, true); };
    const auto plain = [this] (const juce::String& id, float x, float y) -> PanelKnob*
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (id, "", at.x, at.y, smallKnob);
        k.setCap (black, lineWhite);
        setTravel (k);
        return &k;
    };

    // The clear ones, which the sequence remembers
    constexpr juce::Point<float> places[numLayerKnobs] = { { columns[0], lowerRow }, { columns[1], upperRow }, { columns[2], upperRow }, { columns[1], lowerRow }, { columns[2], lowerRow } };
    for (int k = 0; k < numLayerKnobs; ++k)
    {
        juce::StringArray ids;
        for (int l = 0; l < numLayers; ++l)
            ids.add (layerId (l, layerKnobs[k].id));
        addMotionKnob (k, ids, places[k].x, places[k].y, smallKnob, clear, clearHeld, 0, [this] { return layerNow(); });
        watchValue ([this, k] { return parameter (layerId (layerNow(), layerKnobs[k].id)); }, [this, k] (float share) { return moveText (k, share); });
    }
    juce::StringArray sends;
    for (int p = 0; p < volcadrum::numParts; ++p)
        sends.add (partId (p, "Send"));
    addMotionKnob (send, sends, columns[3], lowerRow, smallKnob, clear, clearHeld);
    watchValue ([this] { return parameter (partId (part(), "Send")); }, [this] (float share) { return moveText (send, share); });
    constexpr juce::Point<float> waves[numWaveKnobs] = { { decayX, upperRow }, { bodyX, upperRow }, { tuneX, lowerRow } };
    for (int k = 0; k < numWaveKnobs; ++k)
    {
        addMotionKnob (k, { waveKnobs[k].id }, waves[k].x, waves[k].y, smallKnob, clear, clearHeld, waveVoice, [] { return waveVoice; });
        watchValue ([this, k] { return parameter (waveKnobs[k].id); }, [k] (float share) { return waveWords[k] + (" " + number (share)); });
    }

    // LEVEL, and VALUE of whatever PARAM chooses; with a step held, what is written on it
    for (int l = 0; l < numLayers; ++l)
        levels[(size_t) l] = plain (partId (l % volcadrum::numParts, partKnobs[l / volcadrum::numParts].id), columns[0], upperRow);
    watchValue ([this] { return parameter (partId (part(), partKnobs[choiceOf ("layer") == 1 ? 1 : 0].id)); }, [] (float share) { return "LEV " + number (share); });
    for (int p = 0; p < volcadrum::numParts; ++p)
        for (int i = 0; i < numParams; ++i)
            values[(size_t) p][(size_t) i] = plain (partId (p, i == semitoneParam ? "Semitones" : partKnobs[bit + i].id), columns[0], upperRow);
    for (int i = 0; i < numParams; ++i)
        watchValue ([this, i] { return parameter (paramId (i)); }, [i] (float share) { return paramWords[i] + (" " + (i == semitoneParam ? juce::String (share > 0.5f ? "ON" : "OFF") : i == panParam ? eitherWay (share) : number (share))); });
    const auto endless = [this] (float x, float y, std::function<juce::String()> hint, std::function<void (int)> turned)
    {
        auto made = std::make_unique<EndlessKnob> (status, std::move (hint), std::move (turned));
        auto* k = made.get();
        k->setCap (black, lineWhite);
        addCustom (std::move (made), PanelKnob::boundsFor (picture.spot (x, y), juce::roundToInt ((float) smallKnob * 1.22f)));
        return k;
    };
    markKnob = endless (columns[0], upperRow, [this]
    {
        return "STEP " + juce::String (held + 1) + ":  " + (mark == cuts ? "how many slices it is cut in" : mark == stresses ? "how hard its accent is" : "how likely it is to be played") + "  |  VALUE";
    }, [this] (int by) { turnMark (by); });
    markKnob->setVisible (false);
    endless (columns[3], upperRow, [this]
    {
        if (keysAreSteps())
            return "PARAM:  now " + juce::String (paramNames[param]) + "  |  turn for another of the six; VALUE sets it";
        const int s = choiceOf (layerId (layerNow(), "Sound"));
        return "SELECT:  " + juce::String (sourceNames[sourceOf (s)]) + ", " + modulatorNames[modulatorOf (s)] + ", " + shapeNames[shapeOf (s)] + "  |  turn for another, or click the drawings on the display";
    }, [this] (int by) { turnSelect (by); });

    plain ("swing", globalX[0], globalY);
    tempoLight = plain ("tempo", globalX[1], globalY);
    tempoLight->setCap (dark, lineWhite, true);
    plain ("volume", globalX[2], globalY);
    watchValue ([this] { return parameter ("swing"); }, [this] (float share) { return "SWG " + juce::String (juce::roundToInt (100.0f * parameter ("swing")->convertFrom0to1 (share))); });
    watchValue ([this] { return parameter ("tempo"); }, [this] (float share) { return "BPM " + juce::String (parameter ("tempo")->convertFrom0to1 (share), 1); });
    watchValue ([this] { return parameter ("volume"); }, [] (float share) { return "VOL " + number (share); });
}

void VolcaDrumEditor::addButtons()
{
    using namespace place;
    const juce::Colour grey (0xffa9adb2), litGrey (0xffffb0a8), glass (0xff1b1a1a), lit (0xffff6a62);
    const auto make = [this] (float x, juce::Colour rest, juce::Colour on, std::function<juce::String()> hint, std::function<void (bool)> pressed)
    {
        auto* b = &button (x, buttonY, rest, on, std::move (hint));
        b->onDown = [this, pressed = std::move (pressed)] (bool secondary) { pressed (secondary); refresh(); };
        return b;
    };
    // The three on the left change what the keys write
    editKey = make (leftButtons[0], grey, litGrey, [this] { return "EDIT/STEP:  lit, the keys are the steps of part " + juce::String (part() + 1) + ", and LEVEL and SELECT are VALUE and PARAM; not lit, keys 1 to 6 play the parts"; }, [this] (bool)
    {
        mark = hits;
        hold (-1);
        if (job != usual)
            return setJob (usual);
        toggle ("stepMode");
    });
    const auto marks = [this] (int which)
    {
        if (job != usual)
            setJob (usual);
        setChoice ("stepMode", 1);
        mark = mark == which ? (int) hits : which;
        hold (-1);
    };
    activeKey = make (leftButtons[1], grey, litGrey, [this]
    {
        return juce::String (keysAreSteps() ? "SLICE:  the keys cut a step into quick repeats. Right-click a step to hold it, and VALUE says how many" : "ACT. STEP:  the keys leave steps out for this part alone, so that it goes round sooner than the others. Right-click for SLICE");
    }, [this, marks] (bool secondary) { keysAreSteps() || secondary ? marks (cuts) : setJob (activeJob); });
    layerKey = make (leftButtons[2], grey, litGrey, [this]
    {
        return keysAreSteps() ? juce::String ("ACCENT:  the keys stress a step. Right-click a step to hold it, and VALUE says how hard")
                              : "LAYER 1/2:  now " + juce::String (isBoth() ? "both; a knob turned sets the two" : choiceOf ("layer") == 1 ? "the second" : "the first") + ". Right-click for ACCENT";
    }, [this, marks] (bool secondary)
    {
        if (keysAreSteps() || secondary)
            return marks (stresses);
        setChoice ("layer", (choiceOf ("layer") + 1) % 3);
        hold (-1);
    });

    const auto two = [this, make] (int which, const char* hint, std::function<void()> plainly, int withFunc)
    {
        return make (rightButtons[which], juce::Colour (0xff1b1a1a), juce::Colour (0xffff6a62), [hint] { return juce::String (hint); }, [this, plainly = std::move (plainly), withFunc] (bool secondary) { takeFunc (secondary) ? setJob (withFunc) : plainly(); });
    };
    jumpKey = two (0, "STEP JUMP:  a key makes the sequence jump to its step. With FUNC, or a right-click, LOAD KIT: the sound of all the parts and the wave guide", [this] { setJob (jumpJob); }, loadKitJob);
    muteButton = two (1, "MUTE:  then the keys 1 to 6 silence a part or let it back in, and 16 lets them all in. With FUNC, or a right-click, SAVE KIT", [this] { setJob (muteJob); }, saveKitJob);
    playButton = two (2, "PLAY / STOP:  in a DAW it plays while the song does. With FUNC, or a right-click, LOAD PRG.: a sequence and its kit, or a right-click on its key to play every one from this to that", [this] { machine.toggleRun(); }, loadJob);
    recordButton = two (3, "REC:  writes down what you play and the clear knobs you turn while the sequence goes round. With FUNC, or a right-click, SAVE PRG.: this sequence and the number of its kit", [this] { toggle ("record"); }, saveJob);
    keyColours = { glass, lit, glass, lit };
    addFuncKey (rightButtons[4], buttonY);
}

void VolcaDrumEditor::addKeys()
{
    using namespace place;
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < TouchKeyEditor::numKeys; ++i)
    {
        const auto at = picture.spot (keyX + keyStep * (float) i, keyY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, red, keyHeight, 64);
        k.setLamp (true);
        k.setHint ([this, i] { return keyHint (i); }, &status);
        k.drawSign = [i] (juce::Graphics& g, juce::Point<float> c)
        {
            g.setColour (isBlackKey (i) ? juce::Colour (0xffc9bda2) : juce::Colour (0xffe6e0d2));
            g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 18.0f, juce::Font::bold)));
            g.drawText (juce::String (i + 1), juce::Rectangle<float> (44.0f, 18.0f).withCentre (c.translated (0.0f, -15.0f)), juce::Justification::centred, false);
        };
        k.onDown = [this, i] (bool secondary) { pressKey (i, secondary); refresh(); };
        keys[(size_t) i] = &k;
        places.push_back (picture.spot (keyX + keyStep * (float) i, lampY));
    }
    lightRow (places, red, [this] { return lowerLights(); }, 9);
}

// ---- What the keys do

void VolcaDrumEditor::pressUsual (int key, bool secondary)
{
    if (mark == hits || ! keysAreSteps())
        return TouchKeyEditor::pressUsual (key, secondary);
    auto& m = machine.motion();
    const int now = machine.shownSequence(), step = stepOf (key), lane = laneOfMark();
    m.setMove (now, part(), lane, step, m.move (now, part(), lane, step) != 0 ? std::uint8_t { 0 } : motionOf (mark == cuts ? slicesAtFirst : stressAtFirst));
    machine.edited();
}

void VolcaDrumEditor::turnMark (int by)
{
    if (held < 0)
        return;
    auto& m = machine.motion();
    const int now = machine.shownSequence(), lane = laneOfMark();
    const auto kept = m.move (now, part(), lane, held);
    const float from = kept != 0 ? shareOfMotion (kept) : mark == cuts ? 0.0f : mark == stresses ? stressAtFirst : 1.0f;
    const float share = juce::jlimit (0.0f, 1.0f, from + (float) by * (mark == cuts ? 1.0f / (float) (mostSlices - fewestSlices) : (float) movesPerTurn / 127.0f));
    m.setMove (now, part(), lane, held, mark == hits && share >= 1.0f ? std::uint8_t { 0 } : motionOf (share));
    machine.edited();
    say (markText (share));
}

juce::String VolcaDrumEditor::markText (float share) const
{
    return mark == cuts ? "SLICE " + juce::String (slicesOf (share)) : (mark == stresses ? "ACC " : "PROB ") + juce::String (juce::roundToInt (100.0f * share));
}

void VolcaDrumEditor::turnSelect (int by)
{
    if (keysAreSteps())
    {
        param = (param + by % numParams + numParams) % numParams;
        const float now = parameter (paramId (param))->getValue();
        say (paramWords[param] + (" " + (param == semitoneParam ? juce::String (now > 0.5f ? "ON" : "OFF") : param == panParam ? eitherWay (now) : number (now))));
        return refresh();
    }
    setSound ((choiceOf (layerId (layerNow(), "Sound")) + by % numSounds + numSounds) % numSounds);
    refresh();
}

void VolcaDrumEditor::setSound (int sound)
{
    setChoice (layerId (layerNow(), "Sound"), sound);
    if (isBoth())
        setChoice (layerId (layerOf (part(), 1), "Sound"), sound);
}

void VolcaDrumEditor::pressOwnJob (int key, bool)
{
    const int now = machine.shownSequence();
    switch (job)
    {
        case activeJob:
            if (isPast (key))
                return;
            machine.sequencer().setLeftOut (now, part(), stepOf (key), (machine.sequencer().pattern (now).leftOut[(size_t) part()] >> stepOf (key) & 1) == 0);
            return machine.edited();
        case loadKitJob:
            setJob (usual);
            synth.loadKit (key);
            return say ("KIT " + juce::String (key + 1));
        case saveKitJob:
            setJob (usual);
            synth.saveKit (key);
            return say ("KIT " + juce::String (key + 1));
        case copyJob:
            if (key >= volcadrum::numParts)
                return;
            setJob (usual);
            synth.copyPart (part(), key);
            setChoice ("part", key);
            return say ("PART " + juce::String (key + 1));
        case chokeJob:
            if (key < volcadrum::numParts)
                toggle (partId (key, "Choke"));
            return;
        default: return;
    }
}

void VolcaDrumEditor::loadOrSave (int key, bool saves)
{
    if (saves)
        synth.saveProgram (key);
    else
    {
        setChoice ("chain", 0);
        synth.loadProgram (key);
    }
    say ("PRG " + juce::String (key + 1));
}

void VolcaDrumEditor::pressWithFunc (int key)
{
    if (key < volcadrum::numParts)
        return setChoice ("part", key);
    auto& m = machine.motion();
    const int now = machine.shownSequence();
    switch (key)
    {
        case 6:  return setJob (copyJob);
        case 7:  return setJob (chokeJob);
        case 8:  return randomizeLayer();
        case 9:  return randomizePattern();
        case 10:
            toggle ("waveModel");
            return say (choiceOf ("waveModel") != 0 ? "STRING" : "TUBE");
        case 11:
        {
            const bool on = ! m.isOn (now, 0);
            for (int v = 0; v < numVoices; ++v)
                m.setOn (now, v, on);
            machine.edited();
            return say (on ? "MOTION ON" : "MOT. OFF");
        }
        case 12: clearMotion (part()); break;
        case 13: clearMotion (-1); break;
        case 14: clearSteps (part()); clearMotion (part()); break;
        default:
            for (int p = 0; p < volcadrum::numParts; ++p)
                clearSteps (p);
            clearMotion (-1);
            break;
    }
    machine.edited();
    say ("CLr");
}

void VolcaDrumEditor::clearMotion (int whichPart)
{
    auto& m = machine.motion();
    const int now = machine.shownSequence();
    for (int v = 0; v < numVoices; ++v)
        if (whichPart < 0 || (v < numLayers && v % volcadrum::numParts == whichPart))
            for (int lane = 0; lane < chance; ++lane)
                m.setRow (now, v, lane, {});
}

void VolcaDrumEditor::clearSteps (int whichPart)
{
    const int now = machine.shownSequence();
    auto steps = machine.sequencer().pattern (now);
    steps.hits[(size_t) whichPart] = steps.leftOut[(size_t) whichPart] = 0;
    machine.sequencer().setPattern (now, steps);
    for (const int lane : { chance, slices, stress })
        machine.motion().setRow (now, whichPart, lane, {});
}

bool VolcaDrumEditor::hasMotion (int whichPart) const
{
    for (int lane = 0; lane < chance; ++lane)
        for (int l = 0; l < layersPerPart; ++l)
            if (machine.motion().hasMoves (machine.shownSequence(), layerOf (whichPart, l), lane))
                return true;
    return false;
}

// Something new, but more often short than long, and quick to begin: a drum.
void VolcaDrumEditor::randomizeLayer()
{
    auto kit = synth.kitOnThePanel();
    for (int l = 0; l < layersPerPart; ++l)
        if (isBoth() || layerOf (part(), l) == layerNow())
        {
            auto* v = kit.data() + layerPlace (layerOf (part(), l));
            const auto any = [this] { return dice.nextFloat(); };
            v[0] = (float) soundOf (dice.nextInt (3) > 0 ? dice.nextInt (2) : dice.nextInt (numSources), dice.nextInt (numModulators), dice.nextInt (numShapes));
            v[1 + pitch] = 0.05f + 0.85f * any() * (0.4f + 0.6f * any());
            v[1 + amount] = any();
            v[1 + rate] = any();
            v[1 + attack] = dice.nextInt (4) == 0 ? 0.6f * any() : 0.0f;
            v[1 + release] = 0.2f + 0.5f * any();
            float& level = kit[(size_t) partPlace (part(), l)];
            level = std::max (level, 0.6f);
        }
    synth.showKit (kit);
    say ("RANDOM");
}

void VolcaDrumEditor::randomizePattern()
{
    static constexpr BeatRole roles[] = { BeatRole::kick, BeatRole::snare, BeatRole::closedHat, BeatRole::openHat, BeatRole::low, BeatRole::high };
    const int now = machine.shownSequence(), length = lengthNow(), p = part();
    auto steps = machine.sequencer().pattern (now);
    auto& hits = steps.hits[(size_t) p];
    hits = 0;
    for (int go = 0; go < 20 && hits == 0; ++go) // a sparse one can come out with nothing in it
        hits = makeBeat (roles[p], (BeatFeel) dice.nextInt (4), dice.nextFloat(), length, (std::uint32_t) dice.nextInt());
    steps.leftOut[(size_t) p] = 0;
    if (dice.nextInt (3) == 0) // the last few of every sixteen, so that it goes round sooner than the others
        for (int i = 16 - 1 - dice.nextInt (5); i < length; ++i)
            if (i % 16 >= 11 && i < 16)
                steps.leftOut[(size_t) p] |= std::uint64_t { 1 } << i;
    machine.sequencer().setPattern (now, steps);
    auto& m = machine.motion();
    for (int i = 0; i < length; ++i)
    {
        m.setMove (now, p, chance, i, 0);
        m.setMove (now, p, slices, i, dice.nextInt (10) == 0 ? motionOf (dice.nextFloat() * 0.5f) : std::uint8_t { 0 });
        m.setMove (now, p, stress, i, dice.nextInt (5) == 0 ? motionOf (0.3f + 0.7f * dice.nextFloat()) : std::uint8_t { 0 });
    }
    machine.edited();
    say ("RANDOM");
}

void VolcaDrumEditor::showSettingsMenu()
{
    juce::PopupMenu menu;
    showSyncMenu (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (digits), [safe = juce::Component::SafePointer<VolcaDrumEditor> (this)] (int chosen)
    {
        if (safe != nullptr)
            safe->pickSync (chosen);
    });
}

// ---- What the panel shows

juce::String VolcaDrumEditor::usualHint (int key) const
{
    if (! keysAreSteps())
        return key < volcadrum::numParts ? "PART " + juce::String (key + 1) + ":  plays it, and the knobs are its own" : juce::String ("does nothing while playing: EDIT/STEP makes it a step");
    const auto step = "STEP " + juce::String (stepOf (key) + 1) + " of part " + juce::String (part() + 1);
    if (mark == cuts)
        return step + ":  whole, or cut in slices (heard if the step is on). Right-click to hold it: VALUE then says how many";
    if (mark == stresses)
        return step + ":  with an accent or without (heard if the step is on). Right-click to hold it: VALUE then says how hard";
    return step + ":  on or off. Right-click to hold it: VALUE is then how likely it is to be played, and the clear knobs set this step alone";
}

juce::String VolcaDrumEditor::funcHint (int key) const
{
    switch (key)
    {
        case 6:  return "COPY:  then the key of the part that gets this one's sound, steps and recorded knobs";
        case 7:  return "CHOKE:  then the keys of the parts that silence one another";
        case 8:  return "RANDOMIZE LAYER:  a new sound for the layer shown";
        case 9:  return "RANDOMIZE PATTERN:  new steps, slices and accents for this part";
        case 10: return "MODEL:  the wave guide is a " + juce::String (choiceOf ("waveModel") != 0 ? "string" : "tube") + " now; this makes it the other";
        case 11: return "MOTION ON/OFF:  whether this sequence's recorded knobs play, and are recorded" + isOnOff (machine.motion().isOn (machine.shownSequence(), 0));
        case 12: return "MOTION CLR PART:  this part's recorded knobs";
        case 13: return "MOTION CLR ALL:  every recorded knob, the wave guide's too";
        case 14: return "CLEAR PART:  this part's steps, slices, accents and recorded knobs";
        case 15: return "CLEAR ALL:  every part's steps, slices, accents and recorded knobs";
        default: return "PART " + juce::String (key + 1) + ":  chooses it, without playing it";
    }
}

juce::String VolcaDrumEditor::ownJobHint (int key) const
{
    const auto n = juce::String (key + 1);
    switch (job)
    {
        case activeJob:  return "STEP " + juce::String (stepOf (key) + 1) + ":  played by part " + juce::String (part() + 1) + " (lit), or left out: the part closes over it and goes round sooner";
        case loadKitJob: return "KIT " + n + ":  loads it";
        case saveKitJob: return "KIT " + n + ":  the panel's sound goes there";
        case copyJob:    return key < volcadrum::numParts ? "PART " + n + ":  gets this part's sound, steps and recorded knobs" : juce::String();
        case chokeJob:   return key < volcadrum::numParts ? "PART " + n + ":  one of those that silence one another (lit), or not" : juce::String();
        default:         return {};
    }
}

juce::String VolcaDrumEditor::memoryHint (int key) const { return "PROGRAM " + juce::String (key + 1) + ", with kit " + juce::String (synth.kitOfProgram (key) + 1); }

std::uint32_t VolcaDrumEditor::usualLights() const
{
    if (! keysAreSteps())
        return partsHeard();
    const int now = machine.shownSequence();
    const auto row = machine.sequencer().pattern (now).hits[(size_t) part()];
    std::uint32_t lights = 0;
    for (int i = 0; i < numKeys; ++i)
        if (! isPast (i))
            lights |= (mark == hits ? (row >> stepOf (i) & 1) != 0 : machine.motion().move (now, part(), laneOfMark(), stepOf (i)) != 0) ? 1u << i : 0u;
    return lights ^ onPage (synth.placeOf (part())); // the step now playing shows against the others
}

std::uint32_t VolcaDrumEditor::ownJobLights() const
{
    std::uint32_t lights = 0;
    switch (job)
    {
        case activeJob:
        {
            const auto left = machine.sequencer().pattern (machine.shownSequence()).leftOut[(size_t) part()];
            for (int i = 0; i < numKeys; ++i)
                lights |= ! isPast (i) && (left >> stepOf (i) & 1) == 0 ? 1u << i : 0u;
            return lights;
        }
        case loadKitJob:
        case saveKitJob: return 1u << synth.kitNow();
        case copyJob:    return 1u << part();
        case chokeJob:
            for (int p = 0; p < volcadrum::numParts; ++p)
                lights |= choiceOf (partId (p, "Choke")) != 0 ? 1u << p : 0u;
            return lights;
        default: return 0;
    }
}

std::uint32_t VolcaDrumEditor::lowerLights() const
{
    std::uint32_t lights = 1u << part();
    const auto light = [&lights] (int i, bool on) { lights |= on ? 1u << i : 0u; };
    const int now = machine.shownSequence();
    const auto steps = machine.sequencer().pattern (now);
    bool anyMotion = false, anySteps = false, anyChoke = false;
    for (int p = 0; p < volcadrum::numParts; ++p)
    {
        anyMotion = anyMotion || hasMotion (p);
        anySteps = anySteps || steps.hits[(size_t) p] != 0;
        anyChoke = anyChoke || choiceOf (partId (p, "Choke")) != 0;
    }
    light (7, anyChoke);
    light (10, choiceOf ("waveModel") != 0);
    light (11, machine.motion().isOn (now, 0));
    light (12, hasMotion (part()));
    light (13, anyMotion || machine.motion().hasMoves (now, waveVoice));
    light (14, steps.hits[(size_t) part()] != 0);
    light (15, anySteps);
    return lights;
}

juce::String VolcaDrumEditor::usualWord() const
{
    switch (job)
    {
        case activeJob:  return "ACT. STEP";
        case loadKitJob: return "LOAD KIT";
        case saveKitJob: return "SAVE KIT";
        case copyJob:    return "COPY TO";
        case chokeJob:   return "CHOKE";
        default: break;
    }
    const auto whose = "P" + juce::String (part() + 1);
    if (! keysAreSteps())
        return "LAY " + juce::String (isBoth() ? "1-2" : choiceOf ("layer") == 1 ? "2" : "1");
    if (held >= 0)
    {
        const auto kept = machine.motion().move (machine.shownSequence(), part(), laneOfMark(), held);
        return kept != 0 ? markText (shareOfMotion (kept)) : "STEP " + juce::String (held + 1);
    }
    return whose + (mark == cuts ? " SLICE" : mark == stresses ? " ACC." : " STEP");
}

juce::Colour VolcaDrumEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xffffd0c8) : red; }
juce::String VolcaDrumEditor::moveText (int k, float share) const
{
    if (k == amount)
        return knobWords[k] + (" " + eitherWay (share));
    return (k < numLayerKnobs ? knobWords[k] : "SND") + (" " + number (share));
}

// With both layers shown, a knob turned for the first sets the second to the same place. Only what is done here counts: a song that
// moves the first layer's parameters leaves the second alone.
void VolcaDrumEditor::takeAlong()
{
    const int first = layerOf (part(), 0), second = layerOf (part(), 1), lookingAt = isBoth() ? first : -1;
    const auto valueOf = [&] (int k) { return parameter (k < numLayerKnobs ? layerId (first, layerKnobs[k].id) : partId (part(), partKnobs[0].id)); };
    const bool isNew = lookingAt != seenFor, byHand = isMouseOver (true) || juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown();
    seenFor = lookingAt;
    if (lookingAt < 0)
        return;
    for (int k = 0; k <= numLayerKnobs; ++k)
        if (const float now = valueOf (k)->getValue(); ! juce::exactlyEqual (now, seen[(size_t) k]))
        {
            seen[(size_t) k] = now;
            if (! isNew && byHand)
                parameter (k < numLayerKnobs ? layerId (second, layerKnobs[k].id) : partId (part(), partKnobs[1].id))->setValueNotifyingHost (now);
        }

    // The same for a step that is held
    auto& m = machine.motion();
    const int sequence = machine.shownSequence();
    for (int k = 0; held >= 0 && k < numLayerKnobs; ++k)
        if (const auto now = m.move (sequence, first, k, held); held != heldSeen || now != movesSeen[(size_t) k])
        {
            if (held == heldSeen)
                m.setMove (sequence, second, k, held, now);
            movesSeen[(size_t) k] = now;
        }
    heldSeen = held;
}

void VolcaDrumEditor::showOwn()
{
    takeAlong();
    const bool steps = keysAreSteps();
    const int layer = layerNow();
    for (int l = 0; l < numLayers; ++l)
        levels[(size_t) l]->setVisible (! steps && l == layer);
    for (int p = 0; p < volcadrum::numParts; ++p)
        for (int i = 0; i < numParams; ++i)
            values[(size_t) p][(size_t) i]->setVisible (steps && held < 0 && p == part() && i == param);
    markKnob->setVisible (held >= 0);
    if (held >= 0)
    {
        const auto kept = machine.motion().move (machine.shownSequence(), part(), laneOfMark(), held);
        markKnob->setLine (turn * (2.0f * (kept != 0 ? shareOfMotion (kept) : mark == hits ? 1.0f : 0.0f) - 1.0f));
    }
    screen->showSound (choiceOf (layerId (layer, "Sound")), choiceOf ("waveModel") != 0);

    const auto struck = synth.takeStruck();
    flashing = 0;
    for (int p = 0; p < volcadrum::numParts; ++p)
    {
        auto& left = flashFor[(size_t) p];
        left = (struck >> p & 1u) != 0 ? flashTurns : std::max (0, left - 1);
        flashing |= left > 0 ? 1u << p : 0u;
    }
    editKey->setLit (steps);
    activeKey->setLit (job == activeJob || (steps && mark == cuts));
    layerKey->setLit (steps ? mark == stresses : isBoth());
    jumpKey->setLit (job == jumpJob || job == loadKitJob);
    muteButton->setLit (job == muteJob || job == saveKitJob);
    playButton->setLit (job == loadJob || machine.runIsOn());
    recordButton->setLit (job == saveJob || choiceOf ("record") != 0);
    tempoLight->setCap (synth.playingStep() >= 0 && synth.playingStep() % 4 == 0 ? bright : dark, lineWhite, true);
}
} // namespace omega::volcadrum
