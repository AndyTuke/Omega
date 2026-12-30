#include "UI/NoteKeyEditor.h"

namespace omega::ui
{
namespace
{
juce::String nameOf (int note) { return juce::MidiMessage::getMidiNoteName (note, true, true, 4); }
} // namespace

NoteKeyEditor::NoteKeyEditor (MotionProcessor& p, const PictureMap& picture, StepNotes& n) : TouchKeyEditor (p, picture), notes (n) {}

void NoteKeyEditor::wireKey (LedButton& k, int index)
{
    k.setHint ([this, index] { return keyHint (index); }, &status);
    k.onDown = [this, index] (bool secondary) { pressKey (index, secondary); refresh(); };
    k.onUp = [this] { machine.letGoOfKeys(); };
    keys[(size_t) index] = &k;
}

void NoteKeyEditor::addSlideKey (float x, float y)
{
    slideKey = &button (x, y, keyColours.rest, keyColours.lit, [] { return juce::String ("SLIDES:  then a step's key makes its note glide into the next one. With FUNC, RAND: slides by chance"); });
    slideKey->onDown = [this] (bool secondary) { takeFunc (secondary) ? scatter (slideJob) : setJob (slideJob); };
}

void NoteKeyEditor::addAccentKey (float x, float y)
{
    accentKey = &button (x, y, keyColours.rest, keyColours.lit, [] { return juce::String ("ACCENTS:  then a step's key stresses its note. With FUNC, RAND: accents by chance"); });
    accentKey->onDown = [this] (bool secondary) { takeFunc (secondary) ? scatter (accentJob) : setJob (accentJob); };
}

void NoteKeyEditor::showOwnBefore()
{
    if (slideKey != nullptr)
        slideKey->setLit (job == slideJob);
    if (accentKey != nullptr)
        accentKey->setLit (job == accentJob);
}

// ---- The notes and their marks

bool NoteKeyEditor::isMarked (int whichJob, int step) const
{
    const auto n = notes.note (machine.shownSequence(), lineNow(), step);
    return n.isThere() && (whichJob == slideJob ? n.slide : n.accent);
}

bool NoteKeyEditor::anyMarked (int whichJob) const
{
    for (int s = 0; s < StepNotes::maxSteps; ++s)
        if (isMarked (whichJob, s))
            return true;
    return false;
}

void NoteKeyEditor::clearMarks (int whichJob)
{
    for (int s = 0; s < StepNotes::maxSteps; ++s)
        if (isMarked (whichJob, s))
            pressOwnJobOn (whichJob, s);
    machine.edited();
}

void NoteKeyEditor::scatter (int whichJob)
{
    for (int s = 0; s < lengthNow(); ++s)
        if (isMarked (whichJob, s) != (random.nextInt (4) == 0))
            pressOwnJobOn (whichJob, s);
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

// Turns a mark on or off, on every note of a step.
void NoteKeyEditor::pressOwnJobOn (int whichJob, int step)
{
    const int now = machine.shownSequence();
    const bool on = ! isMarked (whichJob, step);
    for (int i = 0; i < notes.notesPerStep(); ++i)
        if (auto n = notes.note (now, lineNow(), step, i); n.isThere())
        {
            (whichJob == slideJob ? n.slide : n.accent) = on;
            notes.setNote (now, lineNow(), step, n, i);
        }
}

// ---- What the keys do

void NoteKeyEditor::playKey (int key)
{
    lastKey = key;
    machine.holdKey (noteOfKey (key));
}

void NoteKeyEditor::pressUsual (int key, bool)
{
    if (! keysAreSteps())
    {
        if (noteOfKey (key) >= 0)
            playKey (key);
        return;
    }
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
    notes.clear (now, lineNow(), recordStep);
    notes.setNote (now, lineNow(), recordStep, n);
    machine.sequencer().setHit (now, lineNow(), recordStep, true);
    machine.edited();
    goToRecordStep (recordStep + 1);
}

void NoteKeyEditor::pressOwnJob (int key, bool)
{
    if (isPast (key) || (job != slideJob && job != accentJob))
        return;
    pressOwnJobOn (job, stepOf (key));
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

std::uint32_t NoteKeyEditor::ownJobLights() const
{
    std::uint32_t lights = 0;
    for (int i = 0; i < numKeys; ++i)
        lights |= ! isPast (i) && isMarked (job, stepOf (i)) ? 1u << i : 0u;
    return lights ^ onPage (machine.playingStep());
}

juce::String NoteKeyEditor::usualHint (int key) const
{
    if (! keysAreSteps())
        return noteOfKey (key) >= 0 ? nameOf (noteOfKey (key)) + ":  plays it" : juce::String();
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
    return noteOfKey (key) >= 0 ? nameOf (noteOfKey (key)) + ":  puts it on step " + juce::String (recordStep + 1) + " and goes on. REC empties the step and goes on, FUNC ends" : juce::String();
}

juce::String NoteKeyEditor::usualWord() const { return keysAreSteps() ? TouchKeyEditor::usualWord() : juce::String ("PLAy"); }
} // namespace omega::ui
