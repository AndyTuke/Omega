#include "UI/TouchKeyEditor.h"

namespace omega::ui
{
namespace
{
constexpr int movesPerTurnOfWheel = 3, messageTurns = 24, motionPlaysItem = 5010, motionEndsItem = 5011;
juce::String padded (int number) { return juce::String (number).paddedLeft ('0', 2); }
} // namespace

TouchKeyEditor::TouchKeyEditor (MotionProcessor& p, const PictureMap& picture) : PanelEditor (p), machine (p), map (picture) {}

// ---- Making the controls

LedButton& TouchKeyEditor::button (float x, float y, juce::Colour rest, juce::Colour lit, std::function<juce::String()> hint, int height)
{
    const auto at = map.spot (x, y);
    auto& b = led ("", at.x, at.y, LedButton::Look::keyBroad, lit, height, juce::roundToInt ((float) height * 52.0f / 30.0f));
    b.setRestColour (rest);
    b.setHint (std::move (hint), &status);
    b.setBare();
    return b;
}

void TouchKeyEditor::addMotionKnob (int lane, const juce::StringArray& ids, float x, float y, int size, const std::function<void (PanelKnob&)>& dress, const std::function<void (EndlessKnob&)>& dressHeld,
                                    int firstVoice, std::function<int()> whose)
{
    const auto at = map.spot (x, y);
    MotionKnob k;
    k.lane = lane;
    k.ids = ids;
    k.firstVoice = firstVoice;
    k.voice = std::move (whose);
    for (const auto& id : ids)
    {
        auto& made = knob (id, "", at.x, at.y, size);
        dress (made);
        k.ofVoices.push_back (&made);
    }
    const int which = (int) motionKnobs.size();
    auto made = std::make_unique<EndlessKnob> (status, [this, which]
    {
        const auto& mine = motionKnobs[(size_t) which];
        const int voice = voiceOf (mine);
        const auto kept = machine.motion().move (machine.shownSequence(), voice, mine.lane, held);
        return "STEP " + juce::String (held + 1) + "  " + parameter (mine.ids[voice - mine.firstVoice])->getName (64).toUpperCase() + ":  " + (kept == 0 ? juce::String ("as the knob is set") : moveText (mine.lane, shareOfMotion (kept)))
             + "  |  turn to set it for this step alone";
    }, [this, which] (int by) { turnHeld (which, by); });
    dressHeld (*made);
    k.held = made.get();
    motionKnobs.push_back (std::move (k));
    addCustom (std::move (made), PanelKnob::boundsFor (at, juce::roundToInt ((float) size * 1.22f)));
    motionKnobs.back().held->setVisible (false);
}

void TouchKeyEditor::pairWithFunc (int lane, int laneWithFunc)
{
    for (auto& k : motionKnobs)
        k.side = k.lane == lane ? 1 : k.lane == laneWithFunc ? 2 : k.side;
}

juce::String TouchKeyEditor::moveText (int, float share) const { return juce::String (juce::roundToInt (127.0f * share)); }

void TouchKeyEditor::printPages (const PanelPrinter& p, const PageStrip& s)
{
    const auto say = [&] (const char* text, float x, float y, float size, int align = 0) { p.say (text, x, y, size, Face::narrowBold, s.ink, align); };
    say ("LENGTH", s.lengthX - 42, s.y, 15.5f, -1);
    say ("DOUBLE", s.lengthX + 42, s.y, 14.5f, 1);
    for (const int way : { 1, -1 })
    {
        const float at = way > 0 ? s.keys[0] - 52 : s.keys[1] + 52;
        p.line ({ { at + (float) way * 7, s.y - 9 }, { at - (float) way * 7, s.y }, { at + (float) way * 7, s.y + 9 } }, s.ink, 1.6f);
    }
    for (int i = 0; i < numPages; ++i)
        say (juce::String (i + 1).toRawUTF8(), s.lampX + s.lampStep * (float) i, s.lampY - 21, 14.5f);
}

void TouchKeyEditor::addPages (const PageStrip& s)
{
    lengthKey = &button (s.lengthX, s.y, s.keyRest, s.keyLit, [this]
    {
        return "LENGTH:  " + juce::String (lengthNow()) + " steps  |  click, go to a page with the arrows, then press the last step's key: 1 to 64. With FUNC, or a right-click, DOUBLE: twice as long, with everything in it copied";
    }, s.keyHeight);
    lengthKey->onDown = [this] (bool secondary)
    {
        if (takeFunc (secondary))
            return doubleLength();
        setJob (lengthJob);
    };
    for (const int way : { -1, 1 })
        button (s.keys[way < 0 ? 0 : 1], s.y, s.keyRest, s.keyLit, [this, way]
        {
            return juce::String (way < 0 ? "PAGE <" : "PAGE >") + ":  the keys are now steps " + juce::String (page * numKeys + 1) + " to " + juce::String ((page + 1) * numKeys) + ". With FUNC, or a right-click, the page follows the step now playing: " + (following ? "on" : "off");
        }, s.keyHeight).onDown = [this, way] (bool secondary)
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
        places.push_back (map.spot (s.lampX + s.lampStep * (float) i, s.lampY));
    lightRow (places, s.lamp, [this]
    {
        const int playing = hasPages() ? machine.playingStep() : -1;
        return 1u << page ^ (playing >= 0 && playing / numKeys != page && turnsOfTimer / 4 % 2 == 0 ? 1u << playing / numKeys : 0u);
    }, 9);
}

void TouchKeyEditor::addFuncKey (float x, float y)
{
    funcKey = &button (x, y, keyColours.rest, keyColours.lit, [] { return juce::String ("FUNC:  the next key or button does what is printed under it. A right-click on a button does the same in one go"); });
    funcKey->onDown = [this] (bool)
    {
        if (job == stepRecord)
            setJob (usual);
        else
            func = ! func;
        refresh();
    };
}

void TouchKeyEditor::addFuncAndStepKey (float x, float y)
{
    addFuncKey (x, y);
    funcKey->setHint ([this] { return "FUNC:  the next key or button does what is printed under it; a right-click on a button does the same in one go. Right-click here to make the keys " + juce::String (keysAreSteps() ? "a keyboard again" : "the steps, sixteen at a time"); }, &status);
    funcKey->onDown = [this, press = funcKey->onDown] (bool secondary)
    {
        if (! secondary || job == stepRecord)
            return press (secondary);
        setJob (usual);
        toggle ("stepMode");
        refresh();
    };
}

void TouchKeyEditor::addMuteKey (float x, float y)
{
    muteKey = &button (x, y, keyColours.rest, keyColours.lit, [this] { return "MUTE:  then the keys 1 to " + juce::String (numParts()) + " silence a part or let it back in, and 16 lets them all in. With FUNC, SOLO: the key's part alone. Press it again when done"; });
    muteKey->onDown = [this] (bool secondary) { setJob (takeFunc (secondary) ? soloJob : muteJob); };
}

void TouchKeyEditor::addMemoryKey (float x, float y)
{
    memoryKey = &button (x, y, keyColours.rest, keyColours.lit, [this] { return "MEMORY:  now " + memoryNow() + "  |  then a key for another one" + (machine.getState().getParameter ("chain") != nullptr ? ", or a right-click on it to play them all from this one to that" : "") + ". With FUNC, WRITE: copies this one there"; });
    memoryKey->onDown = [this] (bool secondary) { setJob (takeFunc (secondary) ? saveJob : loadJob); };
}

// What a job of the keys is, after "With FUNC, "
static juce::String wordsOf (bool jump)
{
    return jump ? "STEP JUMP: a key makes the sequence jump to its step" : "ACTIVE STEP: the keys leave steps out, and the sequence closes over them";
}

void TouchKeyEditor::addStepModeKey (float x, float y, int second, const juce::String& own)
{
    stepModeKey = &button (x, y, keyColours.rest, keyColours.lit, [this, words = own.isEmpty() ? wordsOf (second == jumpJob) : own]
    {
        return "STEP MODE:  lit, the keys are the steps, sixteen at a time; not lit, " + (numParts() > 0 ? "keys 1 to " + juce::String (numParts()) + " play the parts" : juce::String ("they play notes")) + ". With FUNC, " + words;
    });
    stepModeKey->onDown = [this, second] (bool secondary)
    {
        if (takeFunc (secondary))
            return setJob (second);
        if (job != usual)
            setJob (usual);
        else
            toggle ("stepMode");
        hold (-1);
    };
}

void TouchKeyEditor::addPlayKey (float x, float y, int second)
{
    playKey = &button (x, y, keyColours.strongRest, keyColours.strongLit, [second] { return "PLAY / STOP:  in a DAW it plays while the song does. With FUNC, " + wordsOf (second == jumpJob); });
    playKey->onDown = [this, second] (bool secondary)
    {
        if (takeFunc (secondary))
            return setJob (second);
        machine.toggleRun();
        refresh();
    };
}

void TouchKeyEditor::addRecordKey (float x, float y, bool erases)
{
    recordKey = &button (x, y, keyColours.strongRest, keyColours.strongLit, [erases] { return "REC:  writes down what you play and the knobs you turn while the sequence goes round. With FUNC, " + juce::String (erases ? "ERASE: empties every step it plays until you click again; while it is stopped, one step after another is recorded" : "STEP REC: one step after another, while it is stopped"); });
    recordKey->onDown = [this, erases] (bool secondary)
    {
        if (job == stepRecord) // takes the step out and goes on
        {
            machine.sequencer().setHit (machine.shownSequence(), lineRecorded(), recordStep, false);
            machine.edited();
            return goToRecordStep (recordStep + 1);
        }
        if (machine.isErasing())
            return machine.setErasing (false);
        if (! takeFunc (secondary))
            return toggle ("record");
        if (erases && machine.playingStep() >= 0)
            return machine.setErasing (true);
        setJob (stepRecord);
    };
}

void TouchKeyEditor::addDigits (juce::Rectangle<int> bounds, std::function<juce::String()> hint, std::function<void (int)> turned, std::function<void()> clicked, int howMany)
{
    auto made = std::make_unique<DigitDisplay> (status, std::move (hint), std::move (turned), howMany);
    digits = made.get();
    digits->onClick = std::move (clicked);
    addCustom (std::move (made), bounds);
}

void TouchKeyEditor::watchValue (std::function<juce::RangedAudioParameter*()> which, std::function<juce::String (float)> text) { values.push_back ({ std::move (which), std::move (text), -1.0f }); }
void TouchKeyEditor::watchValue (const juce::String& id)
{
    watchValue ([p = parameter (id)] { return p; }, [] (float share) { return juce::String (juce::roundToInt (127.0f * share)); });
}

void TouchKeyEditor::showSyncMenu (juce::PopupMenu& onto)
{
    juce::PopupMenu sync;
    onto.addItem (firstSyncItem, "Follow the DAW's tempo", true, choiceOf ("hostSync") != 0);
    sync.addItem (firstSyncItem + 1, "A pulse for every step", true, choiceOf ("syncRate") == 0);
    sync.addItem (firstSyncItem + 2, "A pulse for every second step", true, choiceOf ("syncRate") != 0);
    onto.addSubMenu ("SYNC sockets", sync);
}
void TouchKeyEditor::pickSync (int item)
{
    if (item == firstSyncItem)
        toggle ("hostSync");
    else if (item == firstSyncItem + 1 || item == firstSyncItem + 2)
        setChoice ("syncRate", item - firstSyncItem - 1);
    else if (item > firstSyncItem)
    {
        auto& m = machine.motion();
        const int now = machine.shownSequence();
        for (int v = 0; v < m.numVoices(); ++v)
            if (item == motionPlaysItem)
                m.setOn (now, v, ! m.isOn (now, v));
            else
                m.clear (now, v);
        machine.edited();
    }
}

void TouchKeyEditor::showMotionMenu (juce::PopupMenu& onto)
{
    const auto& m = machine.motion();
    const int now = machine.shownSequence();
    bool any = false;
    for (int v = 0; v < m.numVoices(); ++v)
        any = any || m.hasMoves (now, v);
    onto.addItem (motionPlaysItem, "Play this sequence's recorded knobs", any, m.isOn (now, 0));
    onto.addItem (motionEndsItem, "Clear this sequence's recorded knobs", any);
}

bool TouchKeyEditor::chainTo (int key)
{
    if (machine.getState().getParameter ("chain") == nullptr)
        return false;
    setChoice ("chain", key == machine.shownSequence() ? 0 : key + 1);
    say ("ch." + padded (key + 1));
    return true;
}

bool TouchKeyEditor::loadOrSaveSequence (int key, bool saves, int count)
{
    if (key >= count)
        return false;
    if (machine.getState().getParameter ("chain") != nullptr)
        setChoice ("chain", 0);
    if (saves && key != machine.shownSequence())
        machine.copySequence (machine.shownSequence(), key);
    if (saves)
        machine.edited();
    setChoice ("sequence", key);
    say ("Sq." + padded (key + 1));
    return true;
}

// ---- What the keys and buttons do

void TouchKeyEditor::movePart (int way)
{
    if (job == stepRecord)
        return goToRecordStep (recordStep + way);
    setChoice ("part", (part() + way + numParts()) % numParts());
    refresh();
}

void TouchKeyEditor::clearPart (int which)
{
    const int now = machine.shownSequence();
    for (int i = 0; i < DrumPattern::maxSteps; ++i)
        machine.sequencer().setHit (now, which, i, false);
    machine.motion().clear (now, which);
}

void TouchKeyEditor::pressUsual (int key, bool)
{
    if (! keysAreSteps())
    {
        if (key < numParts())
        {
            setChoice ("part", key);
            machine.hitPad (key);
        }
        return;
    }
    auto& steps = machine.sequencer();
    const int now = machine.shownSequence(), step = stepOf (key);
    steps.setHit (now, part(), step, (steps.pattern (now).hits[(size_t) part()] >> step & 1) == 0);
    machine.edited();
}

void TouchKeyEditor::pressStepRecord (int key)
{
    if (key >= numParts())
        return;
    setChoice ("part", key);
    machine.sequencer().setHit (machine.shownSequence(), key, recordStep, true);
    machine.hitPad (key);
    machine.edited();
    goToRecordStep (recordStep + 1);
}

bool TouchKeyEditor::takeFunc (bool secondary)
{
    const bool was = func || secondary;
    func = false;
    return was;
}

void TouchKeyEditor::setJob (int j)
{
    job = job == j ? (int) usual : j;
    hold (-1);
    if (job == stepRecord)
        goToRecordStep (0);
    refresh();
}

int TouchKeyEditor::lengthNow() const { return machine.sequencer().lengthOf (machine.shownSequence()); }

void TouchKeyEditor::turnPage (int way)
{
    // Setting the length can go past the sequence's end; looking at it cannot.
    const int pages = job == lengthJob ? numPages : (lengthNow() + numKeys - 1) / numKeys;
    following = false;
    page = (page + way + pages) % pages;
    hold (-1);
    if (job == stepRecord)
        recordStep = page * numKeys;
}

void TouchKeyEditor::goToRecordStep (int step)
{
    recordStep = (step + lengthNow()) % lengthNow();
    page = recordStep / numKeys;
    refresh();
}

void TouchKeyEditor::doubleLength()
{
    const int now = machine.shownSequence(), length = lengthNow();
    if (2 * length > DrumPattern::maxSteps)
        return say ("FuLL");
    doubleExtras (now, length);
    machine.doubleSequence (now);
    machine.edited();
    say ("L." + juce::String (2 * length));
}

void TouchKeyEditor::pressKey (int key, bool secondary)
{
    auto& steps = machine.sequencer();
    const int now = machine.shownSequence(), step = stepOf (key);
    wasSecondary = secondary;
    if (func)
    {
        func = false;
        return pressWithFunc (key);
    }
    switch (job)
    {
        case activeSteps:
            if (isPast (key))
                return;
            steps.setSkipped (now, step, ! steps.isSkipped (now, step));
            return machine.edited();
        case jumpJob: return steps.jumpTo (step);
        case lengthJob:
            steps.setLength (now, step + 1);
            machine.edited();
            setJob (usual);
            return say ("L." + padded (step + 1));
        case stepRecord: return pressStepRecord (key);
        case loadJob:
        case saveJob:
        {
            const bool saves = job == saveJob;
            setJob (usual);
            if (! saves && secondary && chainTo (key))
                return;
            return loadOrSave (key, saves);
        }
        case muteJob:
            if (key < numParts())
                toggle (muteId (key));
            else if (key == numKeys - 1)
                for (int p = 0; p < numParts(); ++p)
                    setChoice (muteId (p), 0);
            return;
        case soloJob:
            if (key < numParts())
                for (int p = 0; p < numParts(); ++p)
                    setChoice (muteId (p), p == key ? 0 : 1);
            return;
        case usual: break;
        default: return pressOwnJob (key, secondary);
    }
    if (keysAreSteps())
    {
        if (isPast (key))
            return;
        if (secondary)
            return hold (held == step ? -1 : step);
    }
    pressUsual (key, secondary);
}

// A step held down: the knobs are for it alone, until it is let go.
void TouchKeyEditor::hold (int step)
{
    held = step;
    showKnobs();
}

void TouchKeyEditor::turnHeld (int which, int by)
{
    if (held < 0)
        return;
    const auto& k = motionKnobs[(size_t) which];
    auto& m = machine.motion();
    const int now = machine.shownSequence(), voice = voiceOf (k);
    const auto kept = m.move (now, voice, k.lane, held);
    const float from = kept != 0 ? shareOfMotion (kept) : parameter (k.ids[voice - k.firstVoice])->getValue();
    const float share = juce::jlimit (0.0f, 1.0f, from + (float) (by * movesPerTurnOfWheel) / 127.0f);
    m.setMove (now, voice, k.lane, held, motionOf (share));
    if (const int end = machine.endLaneOf (k.lane); end >= 0)
        m.setMove (now, voice, end, held, 0);
    machine.edited();
    say (moveText (k.lane, share));
    showKnobs();
}

// ---- What the panel shows

juce::String TouchKeyEditor::keyHint (int key) const
{
    const auto step = juce::String (stepOf (key) + 1);
    const auto past = "STEP " + step + ":  after the sequence's end; LENGTH makes it longer";
    if (func)
        return funcHint (key);
    switch (job)
    {
        case activeSteps: return isPast (key) ? past : "STEP " + step + ":  played (lit), or left out";
        case jumpJob:     return "the sequence jumps to STEP " + step;
        case lengthJob:   return "LENGTH:  the sequence ends after step " + step;
        case stepRecord:  return stepRecordHint (key);
        case loadJob:     return memoryHint (key);
        case saveJob:     return memoryHint (key).isEmpty() ? juce::String() : memoryHint (key) + ":  copies this one there";
        case muteJob:     return key < numParts() ? partName (key).toUpperCase() + ":  silent, or heard (lit)" : key == numKeys - 1 ? juce::String ("lets every part back in") : juce::String();
        case soloJob:     return key < numParts() ? partName (key).toUpperCase() + " alone" : juce::String();
        case usual:       return keysAreSteps() && isPast (key) ? past : usualHint (key);
        default:          return ownJobHint (key);
    }
}

std::uint32_t TouchKeyEditor::keyLights() const
{
    const auto& steps = machine.sequencer();
    const int now = machine.shownSequence(), first = stepOf (0), length = lengthNow();
    std::uint32_t lights = 0;
    switch (job)
    {
        case activeSteps:
            for (int i = 0; i < numKeys; ++i)
                lights |= first + i < length && ! steps.isSkipped (now, first + i) ? 1u << i : 0u;
            return lights;
        case lengthJob:
            for (int i = 0; i < numKeys; ++i)
                lights |= first + i < length ? 1u << i : 0u;
            return lights;
        case jumpJob:    return onPage (machine.playingStep());
        case stepRecord: return onPage (recordStep);
        case usual:      return usualLights();
        case loadJob:
        case saveJob:    return memoryLight();
        case muteJob:
        case soloJob:
            for (int p = 0; p < numParts(); ++p)
                lights |= choiceOf (muteId (p)) == 0 ? 1u << p : 0u;
            return lights;
        default:         return ownJobLights();
    }
}

juce::String TouchKeyEditor::usualHint (int key) const
{
    if (! keysAreSteps())
        return key < numParts() ? partName (key).toUpperCase() + ":  plays it" : juce::String ("does nothing while playing live: STEP MODE makes it a step");
    return "STEP " + juce::String (stepOf (key) + 1) + ":  on or off for " + partName (part()) + ". Right-click to hold it: the knobs then set this step alone";
}

juce::String TouchKeyEditor::stepRecordHint (int key) const
{
    return key < numParts() ? partName (key).toUpperCase() + ":  puts it on step " + juce::String (recordStep + 1) + " and goes on. PART > leaves the step as it is, PART < goes back, REC empties it, FUNC ends" : juce::String();
}

std::uint32_t TouchKeyEditor::usualLights() const
{
    if (! keysAreSteps())
        return partsHeard();
    const auto row = machine.sequencer().pattern (machine.shownSequence()).hits[(size_t) part()];
    std::uint32_t lights = 0;
    for (int i = 0; i < numKeys; ++i)
        lights |= ! isPast (i) && (row >> stepOf (i) & 1) != 0 ? 1u << i : 0u;
    return lights ^ onPage (machine.playingStep()); // the step now playing shows against the others
}

juce::String TouchKeyEditor::usualWord() const { return ! keysAreSteps() ? juce::String ("LIUE") : held >= 0 ? "St." + padded (held + 1) : juce::String ("StEP"); }

void TouchKeyEditor::say (const juce::String& fourDigits)
{
    message = fourDigits;
    messageFor = messageTurns;
    if (digits != nullptr)
        digits->show (message);
}

void TouchKeyEditor::showValues()
{
    const int p = part(), now = machine.shownSequence();
    Value* changed = nullptr;
    int count = 0;
    for (auto& v : values)
        if (const float share = v.which()->getValue(); ! juce::exactlyEqual (share, v.seen))
        {
            v.seen = share;
            changed = &v;
            ++count;
        }
    if (count == 1 && p == partSeen && now == sequenceSeen)
        say (changed->text (changed->seen));
    partSeen = p;
    sequenceSeen = now;
}

void TouchKeyEditor::showDigits()
{
    if (digits == nullptr)
        return;
    showValues();
    if (messageFor > 0 && --messageFor > 0)
        return digits->show (message);
    switch (job)
    {
        case loadJob:     return digits->show ("LoAd");
        case saveJob:     return digits->show ("SAUE");
        case muteJob:     return digits->show ("nnut");
        case soloJob:     return digits->show ("SoLo");
        case activeSteps: return digits->show ("Act");
        case jumpJob:     return digits->show ("JunP");
        case stepRecord:  return digits->show ("r." + padded (recordStep + 1));
        case lengthJob:   return digits->show ("L." + padded (lengthNow()));
        default:          return digits->show (usualWord());
    }
}

// Which knobs there are, those of the voice or of the held step, and where the latter point.
void TouchKeyEditor::showKnobs()
{
    const int step = hasPages() ? held : -1;
    for (auto& k : motionKnobs)
        if (const int voice = voiceOf (k); voice != k.shownVoice || step != k.shownHeld || func != shownFunc)
        {
            const bool isIts = k.side == 0 || (k.side == 2) == func;
            for (size_t v = 0; v < k.ofVoices.size(); ++v)
                k.ofVoices[v]->setVisible (isIts && (int) v == voice - k.firstVoice && step < 0);
            k.held->setVisible (isIts && step >= 0);
            k.shownVoice = voice;
            k.shownHeld = step;
        }
    shownFunc = func;
    for (auto& [plain, withFunc] : plainPairs)
    {
        if (plain != nullptr)
            plain->setVisible (! func);
        withFunc->setVisible (func);
    }
    if (step < 0)
        return;
    constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // either way from the top
    for (auto& k : motionKnobs)
    {
        const int voice = voiceOf (k);
        const auto kept = machine.motion().move (machine.shownSequence(), voice, k.lane, held);
        k.held->setLine (turn * (2.0f * (kept != 0 ? shareOfMotion (kept) : parameter (k.ids[voice - k.firstVoice])->getValue()) - 1.0f));
    }
}

void TouchKeyEditor::refresh()
{
    if (keys[0] == nullptr) // still being made
        return;
    ++turnsOfTimer;
    const int playing = machine.playingStep(), lastPage = job == lengthJob ? numPages - 1 : (lengthNow() - 1) / numKeys;
    if (following && hasPages() && playing >= 0 && held < 0 && job == usual)
        page = playing / numKeys;
    page = std::min (page, lastPage);
    if (job != usual || ! keysAreSteps() || (hasPages() && held >= lengthNow()))
        held = -1;
    showKnobs();

    const auto lights = keyLights();
    for (int i = 0; i < numKeys; ++i)
    {
        const bool isHeld = held >= 0 && stepOf (i) == held;
        keys[(size_t) i]->setLit ((lights >> i & 1u) != 0 || isHeld);
        keys[(size_t) i]->setLitColour (keyColour (isHeld));
    }
    const auto light = [] (LedButton* b, bool on) { if (b != nullptr) b->setLit (on); };
    light (lengthKey, job == lengthJob);
    light (funcKey, func);
    light (muteKey, job == muteJob || job == soloJob);
    light (memoryKey, job == loadJob || job == saveJob || machine.sequencer().hasSong());
    light (stepModeKey, keysAreSteps());
    light (playKey, machine.runIsOn());
    if (machine.isErasing() && playing < 0)
        machine.setErasing (false);
    light (recordKey, machine.isErasing() ? blinkIsOn() : choiceOf ("record") != 0 || job == stepRecord);
    showDigits();
    showOwnBefore();
    showOwn();
}
} // namespace omega::ui
