#include "UI/TouchKeyEditor.h"

namespace omega::ui
{
namespace
{
constexpr int movesPerTurnOfWheel = 3;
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

void TouchKeyEditor::addMotionKnob (int lane, const juce::StringArray& ids, float x, float y, int size, const std::function<void (PanelKnob&)>& dress, const std::function<void (EndlessKnob&)>& dressHeld)
{
    const auto at = map.spot (x, y);
    MotionKnob k;
    k.lane = lane;
    k.ids = ids;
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
        const int voice = voiceNow();
        const auto kept = machine.motion().move (machine.shownSequence(), voice, mine.lane, held);
        return "STEP " + juce::String (held + 1) + "  " + parameter (mine.ids[voice])->getName (64).toUpperCase() + ":  " + (kept == 0 ? juce::String ("as the knob is set") : moveText (mine.lane, shareOfMotion (kept)))
             + "  |  turn to set it for this step alone";
    }, [this, which] (int by) { turnHeld (which, by); });
    dressHeld (*made);
    k.held = made.get();
    motionKnobs.push_back (std::move (k));
    addCustom (std::move (made), PanelKnob::boundsFor (at, juce::roundToInt ((float) size * 1.22f)));
    motionKnobs.back().held->setVisible (false);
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

// ---- What the keys and buttons do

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
    const int now = machine.shownSequence(), voice = voiceNow();
    const auto kept = m.move (now, voice, k.lane, held);
    const float from = kept != 0 ? shareOfMotion (kept) : parameter (k.ids[voice])->getValue();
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
        default:         return ownJobLights();
    }
}

// Which knobs there are, those of the voice or of the held step, and where the latter point.
void TouchKeyEditor::showKnobs()
{
    const int voice = voiceNow(), step = hasPages() ? held : -1;
    if (voice != shownVoice || step != shownHeld)
    {
        for (auto& k : motionKnobs)
        {
            for (size_t v = 0; v < k.ofVoices.size(); ++v)
                k.ofVoices[v]->setVisible ((int) v == voice && step < 0);
            k.held->setVisible (step >= 0);
        }
        shownVoice = voice;
        shownHeld = step;
    }
    if (step < 0)
        return;
    constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 145.0f; // either way from the top
    for (auto& k : motionKnobs)
    {
        const auto kept = machine.motion().move (machine.shownSequence(), voice, k.lane, held);
        k.held->setLine (turn * (2.0f * (kept != 0 ? shareOfMotion (kept) : parameter (k.ids[voice])->getValue()) - 1.0f));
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
    if (lengthKey != nullptr)
        lengthKey->setLit (job == lengthJob);
    showOwn();
}
} // namespace omega::ui
