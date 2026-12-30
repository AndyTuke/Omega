#include "UI/VolcaSampleEditor.h"
#include "Plugin/VolcaSampleProcessor.h"
#include "UI/VolcaSamplePrint.h"

#include <omega_volcasample_art.h>

namespace omega::volcasample
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // a knob's travel, either way from the top
constexpr int smallKnob = 37, bigKnob = 64, keyHeight = 78;
const juce::Colour black (0xff1a1a1b), lineWhite (0xfff1f1ee), knobRed (0xffff5f58), red (0xffff3228);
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

VolcaSampleEditor::VolcaSampleEditor (VolcaSampleProcessor& p) : TouchKeyEditor (p, picture), synth (p)
{
    hideTitle();
    setFace ({ omega_volcasample_art::facevolcasample_jpg, omega_volcasample_art::facevolcasample_jpgSize }, true);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addButtons();
    addKeys();
    addPages (place::pages);
    addDisplay();

    static const PatchBay sockets = VolcaSampleEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, float x) { return JackPlace { id, output, (double) picture.x (x), (double) picture.y (place::socketY), true }; };
    patchBay (sockets, { at ("sync", false, 1234), at ("syncOut", true, 1333), at ("mix", true, 1433) }, false);
    setRoundJacks();

    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

juce::String VolcaSampleEditor::muteId (int p) const { return partId (p, "Mute"); }
int VolcaSampleEditor::songNow() const { return choiceOf ("song") - 1; }
int VolcaSampleEditor::sampleOf (int p) const { return choiceOf (partId (p, "Sample")); }

// ---- Making the controls

void VolcaSampleEditor::addKnobs()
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
    for (int p = 0; p < volcasample::numParts; ++p)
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
        for (int p = 0; p < volcasample::numParts; ++p)
            ids.add (partId (p, partKnobs[k].id));
        addMotionKnob (k, ids, columns[(k + 1) % 4], rows[(k + 1) / 4], smallKnob, [] (PanelKnob& made)
        {
            made.setCap (knobRed, lineWhite, true);
            made.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn);
        }, [] (EndlessKnob& made) { made.setCap (knobRed, lineWhite, true); });
    }
}

void VolcaSampleEditor::addButtons()
{
    using namespace place;
    const auto ofPart = [this] (const char* what) { return choiceOf (partId (part(), what)) != 0 ? juce::String ("on") : juce::String ("off"); };

    button (right[0], buttonRows[0], keyColours.rest, keyColours.lit, [this, ofPart] { return "PART <:  the part before; now part " + juce::String (part() + 1) + ". With FUNC, or a right-click, it plays backwards: " + ofPart ("Reverse"); })
        .onDown = [this] (bool secondary) { takeFunc (secondary) ? toggle (partId (part(), "Reverse")) : movePart (-1); };
    button (right[1], buttonRows[0], keyColours.rest, keyColours.lit, [this, ofPart] { return "PART >:  the next part; now part " + juce::String (part() + 1) + ". With FUNC, or a right-click, it goes through the reverb: " + ofPart ("Reverb"); })
        .onDown = [this] (bool secondary) { takeFunc (secondary) ? toggle (partId (part(), "Reverb")) : movePart (1); };
    addMuteKey (right[2], buttonRows[0]);
    addFuncKey (right[3], buttonRows[0]);
    addMemoryKey (right[0], buttonRows[1]);
    addStepModeKey (right[1], buttonRows[1]);
    addPlayKey (right[2], buttonRows[1]);
    addRecordKey (right[3], buttonRows[1]);
}

void VolcaSampleEditor::addKeys()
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

void VolcaSampleEditor::addDisplay()
{
    addDigits (juce::Rectangle<int> (221, 80).withCentre (picture.spot (211, 654)), [this]
    {
        const int place = sampleOf (part());
        return "PART " + juce::String (part() + 1) + ":  sample " + juce::String (place + 1) + ", " + synth.sampleName (place) + "  |  click for the list, or to load a sound of your own; or drop a sound file on the panel. Scroll for another";
    }, [this] (int way) { setChoice (partId (part(), "Sample"), juce::jlimit (0, numPlaces - 1, sampleOf (part()) + way)); }, [this] { showSampleMenu(); });

    watchValue ([this] { return parameter (partId (part(), "Sample")); }, [this] (float) { return juce::String (sampleOf (part()) + 1); });
    for (int k = 0; k < numPartKnobs; ++k)
        watchValue ([this, k] { return parameter (partId (part(), partKnobs[k].id)); }, [k] (float share) { return shownValue (k, share); });
    for (int k = 0; k < numKnobs; ++k)
        if (k == tempo)
            watchValue ([this] { return parameter (knobSpecs[tempo].id); }, [this] (float share) { return juce::String (parameter (knobSpecs[tempo].id)->convertFrom0to1 (share), 1); });
        else
            watchValue (knobSpecs[k].id);
}

// ---- What the keys and buttons do

void VolcaSampleEditor::pressUsual (int key, bool secondary)
{
    const int song = songNow();
    if (song < 0 || ! keysAreSteps())
        return TouchKeyEditor::pressUsual (key, secondary);
    synth.memory().setSongPlace (song, key, synth.memory().song (song)[(size_t) key] >= 0 ? -1 : synth.shownSequence());
    synth.edited();
}

void VolcaSampleEditor::pressWithFunc (int key)
{
    auto& steps = synth.sequencer();
    const int now = synth.shownSequence(), p = part();
    if (key < volcasample::numParts)
        return setChoice ("part", key);
    switch (key)
    {
        case 10: return toggle (partId (p, "Loop"));
        case 11: return toggle (partId (p, "Motion"));
        case 12: synth.memory().clearMoves (now, p); break;
        case 13: steps.skipNone (now); break;
        case 14: clearPart (p); break;
        case 15:
            for (int i = 0; i < volcasample::numParts; ++i)
                clearPart (i);
            break;
        default: return;
    }
    synth.edited();
    say ("CLr");
}

// Keys 1 to 10 are the sequences, 11 to 16 the songs.
void VolcaSampleEditor::loadOrSave (int key, bool saves)
{
    if (key < numSequences)
    {
        if (saves)
        {
            const int from = synth.shownSequence();
            for (int p = 0; p < volcasample::numParts; ++p)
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

void VolcaSampleEditor::turnSongPlace (int steps)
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

juce::String VolcaSampleEditor::funcHint (int key) const
{
    static constexpr const char* functions[] = { "LOOP:  the part goes round and round until it is played again", "MOTION SEQ:  whether the part's recorded knobs play", "MOTION SEQ CLEAR:  forgets the part's recorded knobs",
                                                 "CLEAR ACT.STEP:  no step is left out any more", "CLEAR PART:  the part's steps and recorded knobs", "CLEAR ALL:  every part's steps and recorded knobs" };
    return key < volcasample::numParts ? "PART " + juce::String (key + 1) + ":  chooses it, without playing it" : juce::String (functions[key - volcasample::numParts]);
}

juce::String VolcaSampleEditor::memoryHint (int key) const { return key < numSequences ? "SEQUENCE " + juce::String (key + 1) : "SONG " + juce::String (key - numSequences + 1); }
juce::String VolcaSampleEditor::memoryNow() const { return songNow() >= 0 ? "song " + juce::String (songNow() + 1) : TouchKeyEditor::memoryNow(); }
std::uint32_t VolcaSampleEditor::memoryLight() const { return 1u << (songNow() >= 0 ? numSequences + songNow() : synth.shownSequence()); }

juce::String VolcaSampleEditor::usualHint (int key) const
{
    const auto number = juce::String (key + 1);
    if (! keysAreSteps())
        return key < volcasample::numParts ? "PART " + number + ":  " + synth.sampleName (sampleOf (key)) + "  |  plays it" : TouchKeyEditor::usualHint (key);
    if (songNow() >= 0)
    {
        const int plays = synth.memory().song (songNow())[(size_t) key];
        return "SONG " + juce::String (songNow() + 1) + ", PLACE " + number + ":  " + (plays < 0 ? juce::String ("empty") : "sequence " + juce::String (plays + 1)) + "  |  on or off. Right-click to hold it: the SAMPLE knob then picks its sequence";
    }
    return TouchKeyEditor::usualHint (key);
}

std::uint32_t VolcaSampleEditor::partsHeard() const { return synth.soundingParts(); }
std::uint32_t VolcaSampleEditor::usualLights() const
{
    const int song = songNow();
    if (song < 0 || ! keysAreSteps())
        return TouchKeyEditor::usualLights();
    std::uint32_t lights = 0;
    const auto order = synth.memory().song (song);
    for (int i = 0; i < numKeys; ++i)
        lights |= order[(size_t) i] >= 0 ? 1u << i : 0u;
    return lights;
}

juce::Colour VolcaSampleEditor::keyColour (bool isHeld) const { return isHeld ? juce::Colour (0xffffe0d0) : red; }

std::uint32_t VolcaSampleEditor::lowerLights() const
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
    for (int i = 0; i < volcasample::numParts; ++i)
        light (15, used (i));
    return lights;
}

juce::String VolcaSampleEditor::moveText (int knob, float share) const { return shownValue (knob, share); }

juce::String VolcaSampleEditor::usualWord() const { return songNow() >= 0 ? juce::String ("SonG") : TouchKeyEditor::usualWord(); }

void VolcaSampleEditor::showOwn()
{
    const int song = songNow();
    const bool isPlace = held >= 0 && song >= 0;
    for (int p = 0; p < volcasample::numParts; ++p)
        sampleKnobs[(size_t) p]->setVisible (p == part() && ! isPlace);
    placeKnob->setVisible (isPlace);
    if (isPlace)
        placeKnob->setLine (turn * (2.0f * (float) std::max (0, (int) synth.memory().song (song)[(size_t) held]) / (float) (numSequences - 1) - 1.0f));
}

// ---- Sounds of the player's own

void VolcaSampleEditor::showSampleMenu()
{
    enum { fromFile = 1000, original };
    const int p = part(), current = sampleOf (p);
    juce::PopupMenu menu;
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
    showSyncMenu (menu);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (digits), [safe = juce::Component::SafePointer<VolcaSampleEditor> (this), p, current] (int chosen)
    {
        if (safe == nullptr || chosen == 0)
            return;
        switch (chosen)
        {
            case fromFile:    safe->chooseFile (current); break;
            case original:    safe->synth.clearSample (current); break;
            default:
                if (chosen >= firstSyncItem)
                    safe->pickSync (chosen);
                else
                    safe->setChoice (partId (p, "Sample"), chosen - 1);
        }
    });
}

void VolcaSampleEditor::chooseFile (int place)
{
    chooser = std::make_unique<juce::FileChooser> ("Load a sound into place " + juce::String (place + 1), juce::File(), soundFiles);
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<VolcaSampleEditor> (this), place] (const juce::FileChooser& c)
    {
        if (safe != nullptr && c.getResult() != juce::File())
            safe->loadFile (place, c.getResult());
    });
}

void VolcaSampleEditor::loadFile (int place, const juce::File& file)
{
    const auto result = synth.loadSample (place, file);
    say (result.wasOk() ? juce::String (place + 1) : juce::String ("Err"));
    status.show (result.wasOk() ? "Place " + juce::String (place + 1) + " now plays " + synth.sampleName (place) : result.getErrorMessage());
}

bool VolcaSampleEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    return std::any_of (files.begin(), files.end(), [] (const juce::String& f) { return juce::WildcardFileFilter (soundFiles, {}, {}).isFileSuitable (juce::File (f)); });
}

// A file dropped on one of the first ten keys goes to its part, anywhere else to the chosen one; more files, to the parts after it.
void VolcaSampleEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    int to = part();
    for (int i = 0; i < volcasample::numParts; ++i)
        if (keys[(size_t) i]->getScreenBounds().contains (localPointToGlobal (juce::Point<int> (x, y))))
            to = i;
    for (const auto& f : files)
        if (to < volcasample::numParts && isInterestedInFileDrag ({ f }))
            loadFile (sampleOf (to++), juce::File (f));
}
} // namespace omega::volcasample
