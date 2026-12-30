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
constexpr int smallKnob = 37, bigKnob = 64, keyHeight = 78, pageKeyHeight = 25;
constexpr int messageTurns = 24, stepsPerTurnOfWheel = 3;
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

VSampleEditor::VSampleEditor (VSampleProcessor& p) : PanelEditor (p), synth (p)
{
    hideTitle();
    setFace ({ omega_vsample_art::facevsample_jpg, omega_vsample_art::facevsample_jpgSize }, true);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addButtons();
    addKeys();
    addPages();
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

    // The sample, then the part's knobs in the order the panel has them.
    sampleClick.act = [this] { showSampleMenu(); };
    for (int v = 0; v <= numPartKnobs; ++v)
    {
        const float x = columns[v % 4], y = rows[v / 4];
        for (int p = 0; p < numParts; ++p)
        {
            auto& k = add (partId (p, v == 0 ? "Sample" : partKnobs[v - 1].id), x, y, smallKnob, v > 0);
            partKnobSets[(size_t) p][(size_t) v] = &k;
            if (v == 0)
            {
                k.setDescription ([this, p] { return "PART " + juce::String (p + 1) + " SAMPLE:  " + juce::String (sampleOf (p) + 1) + ", " + synth.sampleName (sampleOf (p)) + "  |  right-click for the list, or to load a sound of your own"; });
                k.addMouseListener (&sampleClick, true);
            }
        }

        auto made = std::make_unique<EndlessKnob> (status, [this, v]
        {
            const auto step = "STEP " + juce::String (held + 1);
            if (songNow() >= 0)
                return v == 0 ? step + " OF THE SONG  |  turn for the sequence it plays" : juce::String ("this knob does nothing in a song");
            if (v == 0)
                return juce::String ("the sample is the same for every step");
            const auto* own = parameter (partId (part(), partKnobs[v - 1].id));
            const auto kept = synth.memory().move (synth.shownSequence(), part(), v - 1, held);
            return step + "  " + own->getName (64).toUpperCase() + ":  " + (kept == 0 ? "as the knob is set" : own->getText (PartSound::shareOf (kept), 64)) + "  |  turn to set it for this step alone";
        }, [this, v] (int steps) { v == 0 ? turnSongPlace (steps) : turnHeld (v - 1, steps); });
        made->setCap (v == 0 ? black : knobRed, lineWhite, v > 0);
        made->setVisible (false);
        heldKnobs[(size_t) v] = made.get();
        addCustom (std::move (made), PanelKnob::boundsFor (picture.spot (x, y), juce::roundToInt ((float) smallKnob * 1.22f)));
        heldKnobs[(size_t) v]->setVisible (false);
    }
}

LedButton& VSampleEditor::button (float x, float y, juce::Colour rest, juce::Colour lit, std::function<juce::String()> hint, int height)
{
    const auto at = picture.spot (x, y);
    auto& b = led ("", at.x, at.y, LedButton::Look::keyBroad, lit, height, juce::roundToInt ((float) height * 52.0f / 30.0f));
    b.setRestColour (rest);
    b.setHint (std::move (hint), &status);
    b.setBare();
    return b;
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
    muteKey->onDown = [this] (bool secondary) { setKeys (takeFunc (secondary) ? Keys::solo : Keys::mute); };
    funcKey = &button (right[3], buttonRows[0], keyWhite, warm, fixed ("FUNC:  the next key or button does what is printed under it, or in white. A right-click on a button does the same in one go"));
    funcKey->onDown = [this] (bool)
    {
        if (keysAre == Keys::stepRecord)
            setKeys (Keys::usual);
        else
            func = ! func;
        refresh();
    };

    memoryKey = &button (right[0], buttonRows[1], keyWhite, warm, [this]
    {
        const int song = songNow();
        return "MEMORY:  " + (song >= 0 ? "song " + juce::String (song + 1) : "sequence " + juce::String (synth.shownSequence() + 1)) + "  |  then a key: 1 to 10 for a sequence, 11 to 16 for one of the six songs. With FUNC, WRITE: copies this one there";
    });
    memoryKey->onDown = [this] (bool secondary) { setKeys (takeFunc (secondary) ? Keys::save : Keys::load); };
    stepModeKey = &button (right[1], buttonRows[1], keyWhite, warm, fixed ("STEP MODE:  lit, the keys are the part's steps, sixteen at a time; not lit, keys 1 to 10 play the parts. With FUNC, STEP JUMP: a key makes the sequence jump to its step"));
    stepModeKey->onDown = [this] (bool secondary)
    {
        if (takeFunc (secondary))
            return setKeys (Keys::jump);
        if (keysAre != Keys::usual)
            setKeys (Keys::usual);
        else
            toggle ("stepMode");
        hold (-1);
    };
    playKey = &button (right[2], buttonRows[1], darkRed, red, fixed ("PLAY / STOP:  in a DAW it plays while the song does. With FUNC, ACTIVE STEP: the keys leave steps out, and the sequence closes over them"));
    playKey->onDown = [this] (bool secondary)
    {
        if (takeFunc (secondary))
            return setKeys (Keys::activeSteps);
        synth.toggleRun();
        refresh();
    };
    recordKey = &button (right[3], buttonRows[1], darkRed, red, fixed ("REC:  writes down the parts you play and the knobs you turn while the sequence goes round. With FUNC, STEP REC: one step after another, while it is stopped"));
    recordKey->onDown = [this] (bool secondary)
    {
        if (keysAre == Keys::stepRecord) // takes the step out and goes on
        {
            synth.sequencer().setHit (synth.shownSequence(), part(), recordStep, false);
            synth.edited();
            return goToRecordStep (recordStep + 1);
        }
        if (! takeFunc (secondary))
            return toggle ("record");
        setKeys (Keys::stepRecord);
        goToRecordStep (0);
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

// Ours: up to 64 steps, where the original has sixteen.
void VSampleEditor::addPages()
{
    using namespace place;
    lengthKey = &button (lengthX, pageY, keyWhite, warm, [this]
    {
        return "LENGTH:  " + juce::String (lengthNow()) + " steps  |  click, go to a page with the arrows, then press the last step's key: 1 to 64. With FUNC, or a right-click, DOUBLE: twice as long, with everything in it copied";
    }, pageKeyHeight);
    lengthKey->onDown = [this] (bool secondary)
    {
        if (takeFunc (secondary))
            return doubleLength();
        setKeys (Keys::length);
    };
    for (const int way : { -1, 1 })
        button (pageKeys[way < 0 ? 0 : 1], pageY, keyWhite, warm, [this, way]
        {
            return juce::String (way < 0 ? "PAGE <" : "PAGE >") + ":  the keys are now steps " + juce::String (page * numKeys + 1) + " to " + juce::String ((page + 1) * numKeys) + ". With FUNC, or a right-click, the page follows the step now playing: " + (following ? "on" : "off");
        }, pageKeyHeight).onDown = [this, way] (bool secondary)
        {
            if (takeFunc (secondary))
                following = ! following;
            else
                turnPage (way);
            refresh();
        };

    // The page shown is lit; the one now playing blinks.
    std::vector<juce::Point<int>> places;
    for (int i = 0; i < numPages; ++i)
        places.push_back (picture.spot (pageLampX + pageLampStep * (float) i, pageLampY));
    lightRow (places, red, [this]
    {
        const int playing = songNow() >= 0 ? -1 : synth.playingStep();
        return 1u << page ^ (playing >= 0 && playing / numKeys != page && turnsOfTimer / 4 % 2 == 0 ? 1u << playing / numKeys : 0u);
    }, 9);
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

bool VSampleEditor::takeFunc (bool secondary)
{
    const bool was = func || secondary;
    func = false;
    return was;
}

void VSampleEditor::setKeys (Keys k)
{
    keysAre = keysAre == k ? Keys::usual : k;
    hold (-1);
    refresh();
}

int VSampleEditor::lengthNow() const { return synth.sequencer().lengthOf (synth.shownSequence()); }
int VSampleEditor::stepOf (int key) const { return songNow() >= 0 ? key : page * numKeys + key; }

void VSampleEditor::turnPage (int way)
{
    // Setting the length can go past the sequence's end; looking at it cannot.
    const int pages = keysAre == Keys::length ? numPages : (lengthNow() + numKeys - 1) / numKeys;
    following = false;
    page = (page + way + pages) % pages;
    hold (-1);
    if (keysAre == Keys::stepRecord)
        recordStep = page * numKeys;
}

// Twice as long, the second half the same as the first: the steps, what is left out and every recorded knob.
void VSampleEditor::doubleLength()
{
    const int now = synth.shownSequence(), length = lengthNow();
    if (2 * length > stepCount)
        return say ("FuLL");
    auto pattern = synth.sequencer().pattern (now);
    const auto first = (std::uint64_t { 1 } << length) - 1;
    const auto twice = [&] (std::uint64_t& row) { row = (row & first) | (row & first) << length; };
    for (auto& row : pattern.hits)
        twice (row);
    twice (pattern.skipped);
    pattern.length = 2 * length;
    auto& m = synth.memory();
    for (int p = 0; p < numParts; ++p)
        for (int l = 0; l < numLanes; ++l)
            for (int i = 0; i < length; ++i)
                m.setMove (now, p, l, i + length, m.move (now, p, l, i));
    synth.sequencer().setPattern (now, pattern);
    synth.edited();
    say ("L." + juce::String (2 * length));
}

void VSampleEditor::movePart (int way)
{
    if (keysAre == Keys::stepRecord)
        return goToRecordStep (recordStep + way);
    setChoice ("part", (part() + way + numParts) % numParts);
    refresh();
}

void VSampleEditor::goToRecordStep (int step)
{
    recordStep = (step + lengthNow()) % lengthNow();
    page = recordStep / numKeys;
    refresh();
}

void VSampleEditor::pressKey (int key, bool secondary)
{
    auto& steps = synth.sequencer();
    const int now = synth.shownSequence(), song = songNow(), step = stepOf (key);
    const bool isPast = song < 0 && step >= lengthNow();
    if (func)
    {
        func = false;
        return pressWithFunc (key);
    }
    switch (keysAre)
    {
        case Keys::load:
        case Keys::save: return loadOrSave (key);
        case Keys::mute:
            if (key < numParts)
                toggle (partId (key, "Mute"));
            else if (key == numKeys - 1)
                for (int p = 0; p < numParts; ++p)
                    setChoice (partId (p, "Mute"), 0);
            return;
        case Keys::solo:
            if (key < numParts)
                for (int p = 0; p < numParts; ++p)
                    setChoice (partId (p, "Mute"), p == key ? 0 : 1);
            return;
        case Keys::activeSteps:
            if (isPast)
                return;
            steps.setSkipped (now, step, ! steps.isSkipped (now, step));
            return synth.edited();
        case Keys::jump: return steps.jumpTo (step);
        case Keys::length:
            steps.setLength (now, step + 1);
            synth.edited();
            setKeys (Keys::usual);
            return say ("L." + juce::String (step + 1).paddedLeft ('0', 2));
        case Keys::stepRecord:
            if (key >= numParts)
                return;
            setChoice ("part", key);
            steps.setHit (now, key, recordStep, true);
            synth.hitPad (key);
            synth.edited();
            return goToRecordStep (recordStep + 1);
        case Keys::usual: break;
    }

    if (choiceOf ("stepMode") == 0)
    {
        if (key < numParts)
        {
            setChoice ("part", key);
            synth.hitPad (key);
        }
        return;
    }
    if (isPast)
        return;
    if (secondary)
        return hold (held == step ? -1 : step);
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
    const bool saves = keysAre == Keys::save;
    keysAre = Keys::usual;
    hold (-1);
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

// A step held down: the knobs are for it alone, until it is let go.
void VSampleEditor::hold (int step)
{
    if (held != step)
        held = step;
    showKnobs();
}

void VSampleEditor::turnHeld (int which, int steps)
{
    if (held < 0 || songNow() >= 0)
        return;
    auto& m = synth.memory();
    const int now = synth.shownSequence(), p = part();
    const auto kept = m.move (now, p, which, held);
    const float from = kept != 0 ? PartSound::shareOf (kept) : partKnobs[which].toShare (m.knob (now, p, which));
    const float share = juce::jlimit (0.0f, 1.0f, from + (float) (steps * stepsPerTurnOfWheel) / 127.0f);
    m.setMove (now, p, which, held, PartSound::stored (share));
    if (const int end = endLaneOf (which); end >= 0)
        m.setMove (now, p, end, held, 0);
    synth.edited();
    say (shownValue (which, share));
    showKnobs();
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

juce::String VSampleEditor::keyHint (int key) const
{
    const auto number = juce::String (key + 1), step = juce::String (stepOf (key) + 1);
    const bool isPast = songNow() < 0 && stepOf (key) >= lengthNow();
    const auto past = "STEP " + step + ":  after the sequence's end; LENGTH makes it longer";
    static constexpr const char* functions[] = { "LOOP:  the part goes round and round until it is played again", "MOTION SEQ:  whether the part's recorded knobs play", "MOTION SEQ CLEAR:  forgets the part's recorded knobs",
                                                 "CLEAR ACT.STEP:  no step is left out any more", "CLEAR PART:  the part's steps and recorded knobs", "CLEAR ALL:  every part's steps and recorded knobs" };
    if (func)
        return key < numParts ? "PART " + number + ":  chooses it, without playing it" : juce::String (functions[key - numParts]);
    switch (keysAre)
    {
        case Keys::load: return key < numSequences ? "SEQUENCE " + number : "SONG " + juce::String (key - numSequences + 1);
        case Keys::save: return key < numSequences ? "copies this sequence to sequence " + number : "copies this song to song " + juce::String (key - numSequences + 1);
        case Keys::mute: return key < numParts ? "PART " + number + ":  silent, or heard (lit)" : key == numKeys - 1 ? juce::String ("lets every part back in") : juce::String();
        case Keys::solo: return key < numParts ? "PART " + number + " alone" : juce::String();
        case Keys::activeSteps: return isPast ? past : "STEP " + step + ":  played (lit), or left out";
        case Keys::jump: return "the sequence jumps to STEP " + step;
        case Keys::length: return "LENGTH:  the sequence ends after step " + step;
        case Keys::stepRecord: return key < numParts ? "PART " + number + ":  puts it on step " + juce::String (recordStep + 1) + " and goes on. PART > leaves the step as it is, PART < goes back, REC empties it, FUNC ends" : juce::String();
        case Keys::usual: break;
    }
    if (choiceOf ("stepMode") == 0)
        return key < numParts ? "PART " + number + ":  " + synth.sampleName (sampleOf (key)) + "  |  plays it" : juce::String ("does nothing while playing live: STEP MODE makes it a step");
    if (songNow() >= 0)
    {
        const int plays = synth.memory().song (songNow())[(size_t) key];
        return "SONG " + juce::String (songNow() + 1) + ", PLACE " + number + ":  " + (plays < 0 ? juce::String ("empty") : "sequence " + juce::String (plays + 1)) + "  |  on or off. Right-click to hold it: the SAMPLE knob then picks its sequence";
    }
    if (isPast)
        return past;
    return "STEP " + step + ":  on or off for part " + juce::String (part() + 1) + ". Right-click to hold it: the knobs then set this step alone";
}

std::uint32_t VSampleEditor::keyLights() const
{
    const auto& steps = synth.sequencer();
    const int now = synth.shownSequence(), song = songNow();
    const auto playing = synth.playingStep();
    const int first = stepOf (0), length = lengthNow();
    const auto onPage = [first] (int step) { return step >= first && step < first + numKeys ? 1u << (step - first) : 0u; };
    std::uint32_t lights = 0;
    const auto light = [&lights] (int i, bool on) { lights |= on ? 1u << i : 0u; };
    switch (keysAre)
    {
        case Keys::load:
        case Keys::save: return 1u << (song >= 0 ? numSequences + song : now);
        case Keys::mute:
        case Keys::solo:
            for (int p = 0; p < numParts; ++p)
                light (p, choiceOf (partId (p, "Mute")) == 0);
            return lights;
        case Keys::activeSteps:
            for (int i = 0; i < numKeys; ++i)
                light (i, first + i < length && ! steps.isSkipped (now, first + i));
            return lights;
        case Keys::length:
            for (int i = 0; i < numKeys; ++i)
                light (i, first + i < length);
            return lights;
        case Keys::jump: return onPage (playing);
        case Keys::stepRecord: return onPage (recordStep);
        case Keys::usual: break;
    }
    if (choiceOf ("stepMode") == 0)
        return synth.soundingParts();
    if (song >= 0)
    {
        const auto order = synth.memory().song (song);
        for (int i = 0; i < numKeys; ++i)
            light (i, order[(size_t) i] >= 0);
    }
    else
    {
        const auto pattern = steps.pattern (now);
        for (int i = 0; i < numKeys; ++i)
            light (i, first + i < length && (pattern.hits[(size_t) part()] >> (first + i) & 1) != 0);
        lights ^= onPage (playing); // the step now playing shows against the others
    }
    return lights;
}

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

// Which knobs stand in the grey field, and where those of a held step point.
void VSampleEditor::showKnobs()
{
    const int p = part(), song = songNow();
    if (p != shownPart || held != shownHeld || song != shownSong)
    {
        for (int i = 0; i < numParts; ++i)
            for (int v = 0; v <= numPartKnobs; ++v)
                partKnobSets[(size_t) i][(size_t) v]->setVisible (i == p && (held < 0 || (v == 0 && song < 0)));
        for (int v = 0; v <= numPartKnobs; ++v)
            heldKnobs[(size_t) v]->setVisible (held >= 0 && (v > 0 || song >= 0));
        shownPart = p;
        shownHeld = held;
        shownSong = song;
    }
    if (held < 0)
        return;
    const auto point = [] (float share) { return turn * (2.0f * share - 1.0f); };
    const auto& m = synth.memory();
    const int now = synth.shownSequence();
    for (int k = 0; k < numPartKnobs; ++k)
    {
        const auto kept = m.move (now, p, k, held);
        heldKnobs[(size_t) k + 1]->setLine (point (kept != 0 ? PartSound::shareOf (kept) : partKnobs[k].toShare (m.knob (now, p, k))));
    }
    if (song >= 0)
        heldKnobs[0]->setLine (point ((float) std::max (0, (int) m.song (song)[(size_t) held]) / (float) (numSequences - 1)));
}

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

void VSampleEditor::refresh()
{
    if (digits == nullptr) // still being made
        return;
    showChangedValue();
    ++turnsOfTimer;
    const int playing = synth.playingStep(), lastPage = keysAre == Keys::length ? numPages - 1 : (lengthNow() - 1) / numKeys;
    if (following && songNow() < 0 && playing >= 0 && held < 0 && keysAre == Keys::usual)
        page = playing / numKeys;
    if (songNow() < 0 && held >= lengthNow())
        held = -1;
    page = std::min (page, lastPage);
    if (messageFor > 0 && --messageFor > 0)
        digits->show (message);
    else
    {
        const bool steps = choiceOf ("stepMode") != 0;
        juce::String usual = songNow() >= 0 ? "SonG" : ! steps ? "LIUE" : held >= 0 ? "St." + juce::String (held + 1).paddedLeft ('0', 2) : "StEP";
        switch (keysAre)
        {
            case Keys::load:        usual = "LoAd"; break;
            case Keys::save:        usual = "SAUE"; break;
            case Keys::mute:        usual = "nnut"; break;
            case Keys::solo:        usual = "SoLo"; break;
            case Keys::activeSteps: usual = "Act"; break;
            case Keys::jump:        usual = "JunP"; break;
            case Keys::stepRecord:  usual = "r." + juce::String (recordStep + 1).paddedLeft ('0', 2); break;
            case Keys::length:      usual = "L." + juce::String (lengthNow()).paddedLeft ('0', 2); break;
            case Keys::usual:       break;
        }
        digits->show (usual);
    }
    if (keysAre != Keys::usual || choiceOf ("stepMode") == 0)
        held = -1;
    showKnobs();

    const auto lights = keyLights();
    for (int i = 0; i < numKeys; ++i)
    {
        const bool isHeld = held >= 0 && stepOf (i) == held;
        keys[(size_t) i]->setLit ((lights >> i & 1u) != 0 || isHeld);
        keys[(size_t) i]->setLitColour (isHeld ? juce::Colour (0xffffe0d0) : red);
    }
    funcKey->setLit (func);
    muteKey->setLit (keysAre == Keys::mute || keysAre == Keys::solo);
    memoryKey->setLit (keysAre == Keys::load || keysAre == Keys::save);
    lengthKey->setLit (keysAre == Keys::length);
    stepModeKey->setLit (choiceOf ("stepMode") != 0);
    playKey->setLit (synth.runIsOn());
    recordKey->setLit (choiceOf ("record") != 0 || keysAre == Keys::stepRecord);
}

// ---- Sounds of the player's own

void VSampleEditor::showSampleMenu()
{
    enum { loadFile = 1000, original, followHost, everyStep, everySecond };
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
    menu.addItem (loadFile, "Load a sound file into place " + juce::String (current + 1) + "...");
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
            case loadFile:    safe->chooseFile (current); break;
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
            safe->load (place, c.getResult());
    });
}

void VSampleEditor::load (int place, const juce::File& file)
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
            load (sampleOf (to++), juce::File (f));
}
} // namespace omega::vsample
