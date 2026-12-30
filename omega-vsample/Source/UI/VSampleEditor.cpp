#include "UI/VSampleEditor.h"
#include "Plugin/VSampleProcessor.h"
#include "UI/VSamplePrint.h"

#include <omega_vsample_art.h>

namespace omega::vsample
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // a knob's travel, either way from the top
constexpr int smallKnob = 37, bigKnob = 64, keyHeight = 78;
constexpr int messageTurns = 24;
const juce::Colour black (0xff1a1a1b), lineWhite (0xfff1f1ee), knobRed (0xffff5f58), keyWhite (0xfff0f0ee), red (0xffff3228), warm (0xffffb4aa), darkRed (0xffd03a2c);
constexpr const char* soundFiles = "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg";

// The value a knob's display shows, as the original's: 0 to 127, or either side of 0.
juce::String shownValue (int knob, float share)
{
    if (knob == speed)
        return juce::String (partKnobs[speed].fromShare (share), 1);
    if (knob == pan || knob == pitchAmount)
        return juce::String (juce::roundToInt (126.0f * share) - 63);
    return juce::String (juce::roundToInt (127.0f * share));
}
} // namespace

VSampleEditor::VSampleEditor (VSampleProcessor& p) : TouchKeyEditor (p, picture), synth (p)
{
    hideTitle();
    setFace ({ omega_vsample_art::facevsample_jpg, omega_vsample_art::facevsample_jpgSize }, true);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);
    addDisplay();

    static const PatchBay sockets = VSampleEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) picture.x (x), (double) picture.y (place::socketY), true }; };
    patchBay (sockets, { at ("sync", false, 1234), at ("syncOut", true, 1333), at ("mix", true, 1433) }, false);
    setRoundJacks();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

int VSampleEditor::part() const { return choiceOf ("part"); }
int VSampleEditor::songNow() const { return choiceOf ("song") - 1; }
int VSampleEditor::sampleOf (int p) const { return choiceOf (partId (p, "Sample")); }

// ---- Making the controls

void VSampleEditor::addKnobs()
{
    using namespace place;
    const auto add = [this] (const juce::String& id, float x, float y, int size, bool lit) -> PanelKnob&
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (id, "", at.x, at.y, size);
        k.setCap (lit ? knobRed : black, lineWhite, lit);
        k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn);
        return k;
    };
    add (knobSpecs[bass].id, isolator[0], isolatorY, bigKnob, false).setNote ([] { return juce::String ("all the way down takes the bass right out"); });
    add (knobSpecs[treble].id, isolator[1], isolatorY, bigKnob, false).setNote ([] { return juce::String ("all the way down takes the treble right out"); });
    add (knobSpecs[tempo].id, right[0], rows[0], smallKnob, true);
    add (knobSpecs[swing].id, right[1], rows[0], smallKnob, false);
    add (knobSpecs[reverbMix].id, right[2], rows[0], smallKnob, false).setNote ([] { return juce::String ("for the parts sent to it: FUNC and PART >"); });
    add (knobSpecs[volume].id, right[3], rows[0], smallKnob, false);

    // The sample, which a step cannot change but a place in a song can, then the part's knobs in the order the panel has them.
    sampleClick.act = [this] { showSampleMenu(); };
    for (int p = 0; p < numParts; ++p)
    {
        auto& k = add (partId (p, "Sample"), columns[0], rows[0], smallKnob, false);
        k.setDescription ([this, p] { return "PART " + juce::String (p + 1) + " SAMPLE:  " + juce::String (sampleOf (p) + 1) + ", " + synth.sampleName (sampleOf (p)) + "  |  right-click for the list, or to load a sound of your own"; });
        k.addMouseListener (&sampleClick, true);
        sampleKnobs[(size_t) p] = &k;
    }
    auto made = std::make_unique<EndlessKnob> (status, [this] { return "STEP " + juce::String (held + 1) + " OF THE SONG  |  turn for the sequence it plays"; }, [this] (int steps) { turnSongPlace (steps); });
    made->setCap (black, lineWhite);
    placeKnob = made.get();
    addCustom (std::move (made), PanelKnob::boundsFor (picture.spot (columns[0], rows[0]), juce::roundToInt ((float) smallKnob * 1.22f)));
    placeKnob->setVisible (false);

    for (int k = 0; k < numPartKnobs; ++k)
    {
        juce::StringArray ids;
        for (int p = 0; p < numParts; ++p)
            ids.add (partId (p, partKnobs[k].id));
        addMotionKnob (k, ids, columns[(k + 1) % 4], rows[(k + 1) / 4], smallKnob, [] (PanelKnob& made)
        {
            made.setCap (knobRed, lineWhite, true);
            made.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn);
        }, [] (EndlessKnob& made) { made.setCap (knobRed, lineWhite, true); });
    }
}

void VSampleEditor::addButtons()
{
    using namespace place;
    const auto fixed = [] (const char* text) { return [text] { return juce::String (text); }; };
    const auto ofPart = [this] (const char* what) { return choiceOf (partId (part(), what)) != 0 ? juce::String ("on") : juce::String ("off"); };

    button (right[0], buttonRows[0], keyWhite, warm, [this, ofPart] { return "PART <:  the part before; now part " + juce::String (part() + 1) + ". With FUNC, or a right-click, it plays backwards: " + ofPart ("Reverse"); })
        .onDown = [this] (bool secondary) { takeFunc (secondary) ? toggle (partId (part(), "Reverse")) : movePart (-1); };
    button (right[1], buttonRows[0], keyWhite, warm, [this, ofPart] { return "PART >:  the next part; now part " + juce::String (part() + 1) + ". With FUNC, or a right-click, it goes through the reverb: " + ofPart ("Reverb"); })
        .onDown = [this] (bool secondary) { takeFunc (secondary) ? toggle (partId (part(), "Reverb")) : movePart (1); };
    muteKey = &button (right[2], buttonRows[0], keyWhite, warm, fixed ("MUTE:  then the keys 1 to 10 silence a part or let it back in, and 16 lets them all in. With FUNC, SOLO: the key's part alone. Press it again when done"));
    muteKey->onDown = [this] (bool secondary) { setJob (takeFunc (secondary) ? solo : mute); };
    funcKey = &button (right[3], buttonRows[0], keyWhite, warm, fixed ("FUNC:  the next key or button does what is printed under it, or in white. A right-click on a button does the same in one go"));
    funcKey->onDown = [this] (bool)
    {
        if (job == stepRecord)
            setJob (usual);
        else
            func = ! func;
        refresh();
    };

    memoryKey = &button (right[0], buttonRows[1], keyWhite, warm, [this]
    {
        const int song = songNow();
        return "MEMORY:  " + (song >= 0 ? "song " + juce::String (song + 1) : "sequence " + juce::String (synth.shownSequence() + 1)) + "  |  then a key: 1 to 10 for a sequence, 11 to 16 for one of the six songs. With FUNC, WRITE: copies this one there";
    });
    memoryKey->onDown = [this] (bool secondary) { setJob (takeFunc (secondary) ? save : load); };
    stepModeKey = &button (right[1], buttonRows[1], keyWhite, warm, fixed ("STEP MODE:  lit, the keys are the part's steps, sixteen at a time; not lit, keys 1 to 10 play the parts. With FUNC, STEP JUMP: a key makes the sequence jump to its step"));
    stepModeKey->onDown = [this] (bool secondary)
    {
        if (takeFunc (secondary))
            return setJob (jumpJob);
        if (job != usual)
            setJob (usual);
        else
            toggle ("stepMode");
        hold (-1);
    };
    playKey = &button (right[2], buttonRows[1], darkRed, red, fixed ("PLAY / STOP:  in a DAW it plays while the song does. With FUNC, ACTIVE STEP: the keys leave steps out, and the sequence closes over them"));
    playKey->onDown = [this] (bool secondary)
    {
        if (takeFunc (secondary))
            return setJob (activeSteps);
        synth.toggleRun();
        refresh();
    };
    recordKey = &button (right[3], buttonRows[1], darkRed, red, fixed ("REC:  writes down the parts you play and the knobs you turn while the sequence goes round. With FUNC, STEP REC: one step after another, while it is stopped"));
    recordKey->onDown = [this] (bool secondary)
    {
        if (job == stepRecord) // takes the step out and goes on
        {
            synth.sequencer().setHit (synth.shownSequence(), part(), recordStep, false);
            synth.edited();
            return goToRecordStep (recordStep + 1);
        }
        if (! takeFunc (secondary))
            return toggle ("record");
        setJob (stepRecord);
    };
}

void VSampleEditor::addKeys()
{
    using namespace place;
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < numKeys; ++i)
    {
        const auto at = picture.spot (keyX + keyStep * (float) i, keyY);
        auto& k = led ("", at.x, at.y, LedButton::Look::touch, red, keyHeight, 64);
        k.setHint ([this, i] { return keyHint (i); }, &status);
        k.drawSign = [i] (juce::Graphics& g, juce::Point<float> c)
        {
            g.setFont (juce::Font (juce::FontOptions ("Bahnschrift", 13.5f, juce::Font::bold)));
            const auto line = juce::Rectangle<float> (40.0f, 12.0f);
            g.drawText ("M", line.withCentre (c.translated (0.0f, 12.0f)), juce::Justification::centred, false);
            g.drawText (juce::String (i + 1), line.withCentre (c.translated (0.0f, 25.0f)), juce::Justification::centred, false);
        };
        k.onDown = [this, i] (bool secondary) { pressKey (i, secondary); refresh(); };
        keys[(size_t) i] = &k;
        places.push_back (picture.spot (keyX + keyStep * (float) i, lampY));
    }
    lightRow (places, red, [this] { return lowerLights(); }, 9);
}

void VSampleEditor::addDisplay()
{
    auto made = std::make_unique<DigitDisplay> (status, [this]
    {
        const int place = sampleOf (part());
        return "PART " + juce::String (part() + 1) + ":  sample " + juce::String (place + 1) + ", " + synth.sampleName (place) + "  |  click for the list, or to load a sound of your own; or drop a sound file on the panel. Scroll for another";
    }, [this] (int way) { setChoice (partId (part(), "Sample"), juce::jlimit (0, numPlaces - 1, sampleOf (part()) + way)); });
    digits = made.get();
    digits->onClick = [this] { showSampleMenu(); };
    addCustom (std::move (made), juce::Rectangle<int> (221, 80).withCentre (picture.spot (211, 654)));
}

// ---- What the keys and buttons do

void VSampleEditor::movePart (int way)
{
    if (job == stepRecord)
        return goToRecordStep (recordStep + way);
    setChoice ("part", (part() + way + numParts) % numParts);
    refresh();
}

void VSampleEditor::pressOwnJob (int key, bool)
{
    if (job == load || job == save)
        return loadOrSave (key);
    if (job == mute && key < numParts)
        toggle (partId (key, "Mute"));
    else if (job == mute && key == numKeys - 1)
        for (int p = 0; p < numParts; ++p)
            setChoice (partId (p, "Mute"), 0);
    else if (job == solo && key < numParts)
        for (int p = 0; p < numParts; ++p)
            setChoice (partId (p, "Mute"), p == key ? 0 : 1);
}

void VSampleEditor::pressStepRecord (int key)
{
    if (key >= numParts)
        return;
    setChoice ("part", key);
    synth.sequencer().setHit (synth.shownSequence(), key, recordStep, true);
    synth.hitPad (key);
    synth.edited();
    goToRecordStep (recordStep + 1);
}

void VSampleEditor::pressUsual (int key, bool)
{
    auto& steps = synth.sequencer();
    const int now = synth.shownSequence(), song = songNow(), step = stepOf (key);
    if (! keysAreSteps())
    {
        if (key < numParts)
        {
            setChoice ("part", key);
            synth.hitPad (key);
        }
        return;
    }
    if (song >= 0)
        synth.memory().setSongPlace (song, key, synth.memory().song (song)[(size_t) key] >= 0 ? -1 : now);
    else
        steps.setHit (now, part(), step, (steps.pattern (now).hits[(size_t) part()] >> step & 1) == 0);
    synth.edited();
}

void VSampleEditor::pressWithFunc (int key)
{
    auto& steps = synth.sequencer();
    const int now = synth.shownSequence(), p = part();
    const auto empty = [&] (int which)
    {
        for (int i = 0; i < stepCount; ++i)
            steps.setHit (now, which, i, false);
        synth.memory().clearMoves (now, which);
    };
    if (key < numParts)
        return setChoice ("part", key);
    switch (key)
    {
        case 10: return toggle (partId (p, "Loop"));
        case 11: return toggle (partId (p, "Motion"));
        case 12: synth.memory().clearMoves (now, p); break;
        case 13: steps.skipNone (now); break;
        case 14: empty (p); break;
        case 15:
            for (int i = 0; i < numParts; ++i)
                empty (i);
            break;
        default: return;
    }
    synth.edited();
    say ("CLr");
}

// Keys 1 to 10 are the sequences, 11 to 16 the songs.
void VSampleEditor::loadOrSave (int key)
{
    const bool saves = job == save;
    setJob (usual);
    if (key < numSequences)
    {
        if (saves)
        {
            const int from = synth.shownSequence();
            for (int p = 0; p < numParts; ++p)
                synth.memory().setSound (key, p, synth.memory().sound (from, p));
            synth.sequencer().setPattern (key, synth.sequencer().pattern (from));
        }
        setChoice ("song", 0);
        setChoice ("sequence", key);
        say ("Sq." + juce::String (key + 1).paddedLeft ('0', 2));
    }
    else
    {
        const int to = key - numSequences;
        if (saves && songNow() >= 0)
            synth.memory().setSong (to, synth.memory().song (songNow()));
        setChoice ("song", to + 1);
        say ("SG." + juce::String (to + 1).paddedLeft ('0', 2));
    }
    if (saves)
        synth.edited();
}

void VSampleEditor::turnSongPlace (int steps)
{
    const int song = songNow();
    if (held < 0 || song < 0)
        return;
    const int before = synth.memory().song (song)[(size_t) held], after = juce::jlimit (0, numSequences - 1, before + (steps > 0 ? 1 : -1));
    synth.memory().setSongPlace (song, held, after);
    synth.edited();
    say ("Sq." + juce::String (after + 1).paddedLeft ('0', 2));
}

// ---- What the panel shows

juce::String VSampleEditor::funcHint (int key) const
{
    static constexpr const char* functions[] = { "LOOP:  the part goes round and round until it is played again", "MOTION SEQ:  whether the part's recorded knobs play", "MOTION SEQ CLEAR:  forgets the part's recorded knobs",
                                                 "CLEAR ACT.STEP:  no step is left out any more", "CLEAR PART:  the part's steps and recorded knobs", "CLEAR ALL:  every part's steps and recorded knobs" };
    return key < numParts ? "PART " + juce::String (key + 1) + ":  chooses it, without playing it" : juce::String (functions[key - numParts]);
}

juce::String VSampleEditor::ownJobHint (int key) const
{
    const auto number = juce::String (key + 1), song = juce::String (key - numSequences + 1);
    switch (job)
    {
        case load: return key < numSequences ? "SEQUENCE " + number : "SONG " + song;
        case save: return key < numSequences ? "copies this sequence to sequence " + number : "copies this song to song " + song;
        case mute: return key < numParts ? "PART " + number + ":  silent, or heard (lit)" : key == numKeys - 1 ? juce::String ("lets every part back in") : juce::String();
        default:   return key < numParts ? "PART " + number + " alone" : juce::String();
    }
}

juce::String VSampleEditor::stepRecordHint (int key) const
{
    return key < numParts ? "PART " + juce::String (key + 1) + ":  puts it on step " + juce::String (recordStep + 1) + " and goes on. PART > leaves the step as it is, PART < goes back, REC empties it, FUNC ends" : juce::String();
}

juce::String VSampleEditor::usualHint (int key) const
{
    const auto number = juce::String (key + 1);
    if (! keysAreSteps())
        return key < numParts ? "PART " + number + ":  " + synth.sampleName (sampleOf (key)) + "  |  plays it" : juce::String ("does nothing while playing live: STEP MODE makes it a step");
    if (songNow() >= 0)
    {
        const int plays = synth.memory().song (songNow())[(size_t) key];
        return "SONG " + juce::String (songNow() + 1) + ", PLACE " + number + ":  " + (plays < 0 ? juce::String ("empty") : "sequence " + juce::String (plays + 1)) + "  |  on or off. Right-click to hold it: the SAMPLE knob then picks its sequence";
    }
    return "STEP " + juce::String (stepOf (key) + 1) + ":  on or off for part " + juce::String (part() + 1) + ". Right-click to hold it: the knobs then set this step alone";
}

std::uint32_t VSampleEditor::ownJobLights() const
{
    if (job == load || job == save)
        return 1u << (songNow() >= 0 ? numSequences + songNow() : synth.shownSequence());
    std::uint32_t lights = 0;
    for (int p = 0; p < numParts; ++p)
        lights |= choiceOf (partId (p, "Mute")) == 0 ? 1u << p : 0u;
    return lights;
}

std::uint32_t VSampleEditor::usualLights() const
{
    if (! keysAreSteps())
        return synth.soundingParts();
    std::uint32_t lights = 0;
    if (const int song = songNow(); song >= 0)
    {
        const auto order = synth.memory().song (song);
        for (int i = 0; i < numKeys; ++i)
            lights |= order[(size_t) i] >= 0 ? 1u << i : 0u;
        return lights;
    }
    const auto pattern = synth.sequencer().pattern (synth.shownSequence());
    for (int i = 0; i < numKeys; ++i)
        lights |= ! isPast (i) && (pattern.hits[(size_t) part()] >> stepOf (i) & 1) != 0 ? 1u << i : 0u;
    return lights ^ onPage (synth.playingStep()); // the step now playing shows against the others
}

juce::Colour VSampleEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xffffe0d0) : red; }

std::uint32_t VSampleEditor::lowerLights() const
{
    const int now = synth.shownSequence(), p = part();
    const auto pattern = synth.sequencer().pattern (now);
    std::uint32_t lights = 1u << p;
    const auto light = [&lights] (int i, bool on) { lights |= on ? 1u << i : 0u; };
    const auto used = [&] (int which) { return pattern.hits[(size_t) which] != 0 || synth.memory().hasMoves (now, which); };
    light (10, choiceOf (partId (p, "Loop")) != 0);
    light (11, choiceOf (partId (p, "Motion")) != 0);
    light (12, synth.memory().hasMoves (now, p));
    light (13, pattern.skipped != 0);
    light (14, used (p));
    for (int i = 0; i < numParts; ++i)
        light (15, used (i));
    return lights;
}

juce::String VSampleEditor::moveText (int knob, float share) const { return shownValue (knob, share); }

void VSampleEditor::say (const juce::String& fourDigits)
{
    message = fourDigits;
    messageFor = messageTurns;
    digits->show (message);
}

// The display follows a knob while it is turned: the one value that has changed while the part and the sequence have not.
void VSampleEditor::showChangedValue()
{
    const int p = part(), now = synth.shownSequence();
    std::array<float, numWatched> values;
    values[0] = parameter (partId (p, "Sample"))->getValue();
    for (int k = 0; k < numPartKnobs; ++k)
        values[(size_t) k + 1] = parameter (partId (p, partKnobs[k].id))->getValue();
    for (int k = 0; k < numKnobs; ++k)
        values[(size_t) (1 + numPartKnobs + k)] = parameter (knobSpecs[k].id)->getValue();

    int changed = -1, count = 0;
    for (int i = 0; i < numWatched; ++i)
        if (values[(size_t) i] != valuesSeen[(size_t) i])
        {
            changed = i;
            ++count;
        }
    if (count == 1 && p == partSeen && now == sequenceSeen)
    {
        const float share = values[(size_t) changed];
        if (changed == 0)
            say (juce::String (sampleOf (p) + 1));
        else if (changed <= numPartKnobs)
            say (shownValue (changed - 1, share));
        else if (changed == 1 + numPartKnobs + tempo)
            say (juce::String (parameter (knobSpecs[tempo].id)->convertFrom0to1 (share), 1));
        else
            say (juce::String (juce::roundToInt (127.0f * share)));
    }
    valuesSeen = values;
    partSeen = p;
    sequenceSeen = now;
}

void VSampleEditor::showOwn()
{
    if (digits == nullptr) // still being made
        return;
    showChangedValue();
    const int song = songNow();
    if (messageFor > 0 && --messageFor > 0)
        digits->show (message);
    else
    {
        juce::String usually = song >= 0 ? "SonG" : ! keysAreSteps() ? "LIUE" : held >= 0 ? "St." + juce::String (held + 1).paddedLeft ('0', 2) : "StEP";
        switch (job)
        {
            case load:        usually = "LoAd"; break;
            case save:        usually = "SAUE"; break;
            case mute:        usually = "nnut"; break;
            case solo:        usually = "SoLo"; break;
            case activeSteps: usually = "Act"; break;
            case jumpJob:     usually = "JunP"; break;
            case stepRecord:  usually = "r." + juce::String (recordStep + 1).paddedLeft ('0', 2); break;
            case lengthJob:   usually = "L." + juce::String (lengthNow()).paddedLeft ('0', 2); break;
            default:          break;
        }
        digits->show (usually);
    }

    const bool isPlace = held >= 0 && song >= 0;
    for (int p = 0; p < numParts; ++p)
        sampleKnobs[(size_t) p]->setVisible (p == part() && ! isPlace);
    placeKnob->setVisible (isPlace);
    if (isPlace)
        placeKnob->setLine (turn * (2.0f * (float) std::max (0, (int) synth.memory().song (song)[(size_t) held]) / (float) (numSequences - 1) - 1.0f));

    funcKey->setLit (func);
    muteKey->setLit (job == mute || job == solo);
    memoryKey->setLit (job == load || job == save);
    stepModeKey->setLit (keysAreSteps());
    playKey->setLit (synth.runIsOn());
    recordKey->setLit (choiceOf ("record") != 0 || job == stepRecord);
}

// ---- Sounds of the player's own

void VSampleEditor::showSampleMenu()
{
    enum { fromFile = 1000, original, followHost, everyStep, everySecond };
    const int p = part(), current = sampleOf (p);
    juce::PopupMenu menu, sync;
    for (int ten = 0; ten < numPlaces; ten += 10)
    {
        juce::PopupMenu names;
        for (int i = ten; i < ten + 10; ++i)
            names.addItem (i + 1, juce::String (i + 1) + "  " + synth.sampleName (i), true, i == current);
        menu.addSubMenu (juce::String (ten + 1) + " to " + juce::String (ten + 10) + ":  " + synth.sampleName (ten) + "...", names, true, nullptr, current / 10 == ten / 10);
    }
    menu.addSeparator();
    menu.addItem (fromFile, "Load a sound file into place " + juce::String (current + 1) + "...");
    menu.addItem (original, "Put the original sound back there", synth.hasOwnSample (current));
    menu.addSeparator();
    menu.addItem (followHost, "Follow the DAW's tempo", true, choiceOf ("hostSync") != 0);
    sync.addItem (everyStep, "A pulse for every step", true, choiceOf ("syncRate") == 0);
    sync.addItem (everySecond, "A pulse for every second step", true, choiceOf ("syncRate") != 0);
    menu.addSubMenu ("SYNC sockets", sync);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (digits), [safe = juce::Component::SafePointer<VSampleEditor> (this), p, current] (int chosen)
    {
        if (safe == nullptr || chosen == 0)
            return;
        switch (chosen)
        {
            case fromFile:    safe->chooseFile (current); break;
            case original:    safe->synth.clearSample (current); break;
            case followHost:  safe->toggle ("hostSync"); break;
            case everyStep:   safe->setChoice ("syncRate", 0); break;
            case everySecond: safe->setChoice ("syncRate", 1); break;
            default:          safe->setChoice (partId (p, "Sample"), chosen - 1); break;
        }
    });
}

void VSampleEditor::chooseFile (int place)
{
    chooser = std::make_unique<juce::FileChooser> ("Load a sound into place " + juce::String (place + 1), juce::File(), soundFiles);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<VSampleEditor> (this), place] (const juce::FileChooser& c)
    {
        if (safe != nullptr && c.getResult() != juce::File())
            safe->loadFile (place, c.getResult());
    });
}

void VSampleEditor::loadFile (int place, const juce::File& file)
{
    const auto result = synth.loadSample (place, file);
    say (result.wasOk() ? juce::String (place + 1) : juce::String ("Err"));
    status.show (result.wasOk() ? "Place " + juce::String (place + 1) + " now plays " + synth.sampleName (place) : result.getErrorMessage());
}

bool VSampleEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    return std::any_of (files.begin(), files.end(), [] (const juce::String& f) { return juce::WildcardFileFilter (soundFiles, {}, {}).isFileSuitable (juce::File (f)); });
}

// A file dropped on one of the first ten keys goes to its part, anywhere else to the chosen one; more files, to the parts after it.
void VSampleEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    int to = part();
    for (int i = 0; i < numParts; ++i)
        if (keys[(size_t) i]->getScreenBounds().contains (localPointToGlobal (juce::Point<int> (x, y))))
            to = i;
    for (const auto& f : files)
        if (to < numParts && isInterestedInFileDrag ({ f }))
            loadFile (sampleOf (to++), juce::File (f));
}
} // namespace omega::vsample
