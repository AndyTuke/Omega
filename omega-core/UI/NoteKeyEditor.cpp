#include "UI/NoteKeyEditor.h"

namespace omega::ui
{
namespace
{
juce::String nameOf (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 4); }
} // namespace

NoteKeyEditor::NoteKeyEditor (MotionProcessor& p, const PictureMap& picture, StepNotes& n) : TouchKeyEditor (p, picture), notes (n) {}

// No note is left sounding, and nothing goes on being emptied, with no window to stop it from.
NoteKeyEditor::~NoteKeyEditor()
{
    machine.letGoOfKeys();
    machine.letGoOfLatched();
    machine.setErasing (false);
}

void NoteKeyEditor::wireKey (LedButton& k, int index)
{
    k.setHint ([this, index] { return keyHint (index); }, &status);
    k.onDown = [this, index] (bool secondary) { pressKey (index, secondary); refresh(); };
    k.onUp = [this] { machine.letGoOfKeys(); };
    keys[(size_t) index] = &k;
}

void NoteKeyEditor::addMarkKey (int whichJob, float x, float y, const juce::String& hint)
{
    auto& k = button (x, y, keyColours.rest, keyColours.lit, [hint] { return hint; });
    k.onDown = [this, whichJob] (bool secondary) { takeFunc (secondary) ? scatter (whichJob) : setJob (whichJob); };
    markKeys.push_back ({ &k, whichJob });
}

void NoteKeyEditor::showOwnBefore()
{
    for (auto& [key, itsJob] : markKeys)
        key->setLit (job == itsJob);
}

// ---- The notes and their marks

int NoteKeyEditor::markOf (int whichJob, int step) const
{
    const auto n = notes.note (machine.shownSequence(), lineNow(), step);
    return n.isThere() && (whichJob == slideJob ? n.slide : n.accent) ? 1 : 0;
}

void NoteKeyEditor::setMark (int whichJob, int step, int value)
{
    const int now = machine.shownSequence();
    for (int i = 0; i < notes.notesPerStep(); ++i)
        if (auto n = notes.note (now, lineNow(), step, i); n.isThere())
        {
            (whichJob == slideJob ? n.slide : n.accent) = value > 0;
            notes.setNote (now, lineNow(), step, n, i);
        }
}

bool NoteKeyEditor::anyMarked (int whichJob) const
{
    for (int s = 0; s < StepNotes::maxSteps; ++s)
        if (markOf (whichJob, s) != 0)
            return true;
    return false;
}

void NoteKeyEditor::clearMarks (int whichJob)
{
    for (int s = 0; s < StepNotes::maxSteps; ++s)
        setMark (whichJob, s, 0);
    machine.edited();
}

// One step in four gets a mark, of any strength it has.
void NoteKeyEditor::scatter (int whichJob)
{
    for (int s = 0; s < lengthNow(); ++s)
        setMark (whichJob, s, random.nextInt (4) == 0 ? 1 + random.nextInt (mostOf (whichJob)) : 0);
    machine.edited();
    say ("rAnd");
}

void NoteKeyEditor::clearLine (int line)
{
    const int now = machine.shownSequence();
    for (int i = 0; i < StepNotes::maxSteps; ++i)
        machine.sequencer().setHit (now, line, i, false);
    notes.clear (now, line);
    machine.edited();
}

void NoteKeyEditor::clearAll()
{
    for (int l = 0; l < notes.numLines(); ++l)
        clearLine (l);
    machine.motion().clear (machine.shownSequence(), 0);
}

// ---- What the keys do

void NoteKeyEditor::playKey (int key)
{
    lastKey = key;
    machine.holdKey (noteOfKey (key));
}

void NoteKeyEditor::pressKeyboard (int key, bool secondary)
{
    wasSecondary = secondary;
    if (job == stepRecord)
        return pressStepRecord (key);
    if (noteOfKey (key) < 0)
        return;
    if (secondary && playsChords())
    {
        lastKey = key;
        return machine.latchKey (noteOfKey (key));
    }
    machine.letGoOfLatched();
    playKey (key);
}

void NoteKeyEditor::pressUsual (int key, bool secondary)
{
    if (! keysAreSteps())
        return pressKeyboard (key, secondary);
    const int now = machine.shownSequence(), step = stepOf (key), line = lineNow();
    const bool on = (machine.sequencer().pattern (now).hits[(size_t) line] >> step & 1) != 0;
    if (! on && ! notes.hasNotes (now, line, step))
    {
        StepNote n;
        n.note = noteOfKey (lastKey);
        n.velocity = 100;
        notes.setNote (now, line, step, n);
    }
    machine.sequencer().setHit (now, line, step, ! on);
    machine.edited();
}

void NoteKeyEditor::pressStepRecord (int key)
{
    if (noteOfKey (key) < 0)
        return;
    playKey (key);
    StepNote n;
    n.note = noteOfKey (key);
    n.velocity = 100;
    const int now = machine.shownSequence();
    const bool joins = wasSecondary && playsChords();
    if (chordStep != recordStep)
        notes.clear (now, lineNow(), recordStep);
    notes.add (now, lineNow(), recordStep, n);
    machine.sequencer().setHit (now, lineNow(), recordStep, true);
    machine.edited();
    chordStep = joins ? recordStep : -1;
    if (! joins)
        goToRecordStep (recordStep + 1);
}

void NoteKeyEditor::pressOwnJob (int key, bool)
{
    if (isPast (key) || mostOf (job) == 0)
        return;
    const int step = stepOf (key), next = (markOf (job, step) + 1) % (mostOf (job) + 1);
    setMark (job, step, next);
    machine.edited();
}

// ---- What they show

std::uint32_t NoteKeyEditor::usualLights() const
{
    if (! keysAreSteps())
    {
        std::uint32_t lights = 0;
        for (int i = 0; i < numKeys; ++i)
            lights |= noteOfKey (i) >= 0 && machine.isSounding (noteOfKey (i)) ? 1u << i : 0u;
        return lights;
    }
    const auto row = machine.sequencer().pattern (machine.shownSequence()).hits[(size_t) lineNow()];
    std::uint32_t lights = 0;
    for (int i = 0; i < numKeys; ++i)
        lights |= ! isPast (i) && (row >> stepOf (i) & 1) != 0 ? 1u << i : 0u;
    return lights ^ onPage (machine.playingStep());
}

// Lit for a mark, blinking for the stronger one of a kind that has two.
std::uint32_t NoteKeyEditor::ownJobLights() const
{
    std::uint32_t lights = 0;
    for (int i = 0; i < numKeys; ++i)
        if (const int mark = isPast (i) ? 0 : markOf (job, stepOf (i)); mark == 1 || (mark > 1 && blinkIsOn()))
            lights |= 1u << i;
    return mostOf (job) > 1 ? lights : lights ^ onPage (machine.playingStep());
}

juce::String NoteKeyEditor::keyboardHint (int key) const
{
    if (job == stepRecord)
        return stepRecordHint (key);
    return noteOfKey (key) >= 0 ? nameOf (noteOfKey (key)) + ":  plays it" + (playsChords() ? juce::String (machine.isLatched (noteOfKey (key)) ? ". It is held down; right-click to let go" : ". Right-click to hold it down, for a chord") : juce::String()) : juce::String();
}

juce::String NoteKeyEditor::usualHint (int key) const
{
    if (! keysAreSteps())
        return keyboardHint (key);
    const auto of = lineName().isEmpty() ? juce::String() : " of " + lineName();
    juce::StringArray there;
    for (int i = 0; i < notes.notesPerStep(); ++i)
        if (const auto n = notes.note (machine.shownSequence(), lineNow(), stepOf (key), i); n.isThere())
            there.add (nameOf (n.note));
    return "STEP " + juce::String (stepOf (key) + 1) + of + ":  " + (there.isEmpty() ? "no note yet, a click gives it " + nameOf (noteOfKey (lastKey)) + ", the key played last" : there.joinIntoString (" ") + ", on or off")
         + ". Right-click to hold it: the knobs then set this step alone";
}

juce::String NoteKeyEditor::ownJobHint (int key) const
{
    const auto step = "STEP " + juce::String (stepOf (key) + 1) + ":  ";
    return job == slideJob ? step + "glides into the next step's note, or not" : job == accentJob ? step + "stressed, or not" : juce::String();
}

juce::String NoteKeyEditor::stepRecordHint (int key) const
{
    return noteOfKey (key) >= 0 ? nameOf (noteOfKey (key)) + ":  puts it on step " + juce::String (recordStep + 1) + " and goes on" + (playsChords() ? ". Right-click first for the other notes of a chord" : "") + ". REC empties the step and goes on, FUNC ends" : juce::String();
}

juce::String NoteKeyEditor::usualWord() const { return keysAreSteps() ? TouchKeyEditor::usualWord() : juce::String ("PLAy"); }
} // namespace omega::ui
