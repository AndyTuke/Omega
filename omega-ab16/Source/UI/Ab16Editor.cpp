#include "UI/Ab16Editor.h"
#include "Plugin/Ab16Processor.h"
#include "UI/Ab16Print.h"

#include <omega_ab16_art.h>

namespace omega::ab16
{
using namespace omega::ui;

namespace
{
const juce::Colour red (0xffff3450), faintRed (0xff7c1c2c), capUnlit (0xff8d8c84), capLit (0xffff4050), notch (0xff1c1c1c),
                   lampRed (0xffff4a18), lampDark (0xff8c0d12), framePale (0xffc3d2e0), keyPale (0xffd9dfe3), keyCream (0xfff3e9b8);
constexpr int knobSize = 46, dialSize = 141, keyHeight = 46;
constexpr float degree = juce::MathConstants<float>::pi / 180.0f;

// The keys as a piano's: C to B along the lower row, the black ones above and between. -1: no note.
constexpr int noteOfKey[stepCount] = { -1, -1, 1, 3, -1, 6, 8, 10, -1, 0, 2, 4, 5, 7, 9, 11 };
constexpr const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

// The page of settings: what each key of the upper row switches, lit when it is on.
struct Global { const char *id, *hint; };
constexpr Global globals[numColumns] =
{
    { nullptr, "On the original, this switches it off by itself after a while. It does nothing here" },
    { ids::gatePolarity, "GATE: lit, a gate goes up while a note sounds; dark, it goes down" },
    { ids::syncPolarity, "SYNC: lit, pulses go up, in and out; dark, they go down" },
    { ids::tempoSource, "TEMPO: lit, it follows the song or MIDI clock; dark, SPEED sets it" },
    { ids::sendNotes, "MIDI NOTES: lit, it sends its notes and plays those that come in" },
    { ids::midiTransport, "MIDI START / STOP: lit, it follows them" },
    { nullptr, "Nothing on this key" }, { nullptr, "Nothing on this key" },
};
} // namespace

Ab16Editor::Ab16Editor (Ab16Processor& p) : PanelEditor (p), sequencer (p)
{
    hideTitle();
    setFace ({ omega_ab16_art::faceab16_jpg, omega_ab16_art::faceab16_jpgSize }, true);
    const auto& names = p.getProductInfo();
    paintExtras ([title = juce::String (names.panelTitle), line = juce::String (names.panelLine1)] (juce::Graphics& g) { printPanel (g, title, line); });
    addKnobs();
    addKeys();
    addSockets();
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

int Ab16Editor::whole (const char* id) const { return juce::roundToInt (parameter (id)->convertFrom0to1 (parameter (id)->getValue())); }

void Ab16Editor::setWhole (const char* id, int value)
{
    auto* p = parameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 ((float) value));
    p->endChangeGesture();
}

// ---- Making the controls

void Ab16Editor::addKnobs()
{
    using namespace place;
    const auto add = [this] (int which, float x, float y) -> PanelKnob&
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (knobSpecs[which].id, "", at.x, at.y, knobSize);
        k.setCap (capUnlit, notch, true);
        k.setTravel (-150.0f * degree, 150.0f * degree);
        return k;
    };
    for (int i = 0; i < stepCount; ++i)
        stepKnobs[(size_t) i] = &add (i, columns[i % numColumns], knobRows[i / numColumns]);
    add (speed, left - 1.0f, knobRows[1]).setNote ([this] { return whole (ids::tempoSource) == 1 && sequencer.canSyncToHost() ? juce::String ("following the song") : juce::String(); });
    add (duty, second - 1.0f, knobRows[1]).setNote ([this]
    {
        const int mode = choiceOf (ids::mode);
        return mode == cvDuty || mode == dutyRandom ? juce::String ("row B's knobs set it in this mode") : juce::String();
    });

    const auto at = picture.spot (dialX, dialY);
    auto& dial = knob (ids::mode, "", at.x, at.y, dialSize);
    dial.setBody (OmegaLookAndFeel::Body::dial);
    dial.setTravel (dialFrom * degree, (dialFrom + dialStep * (float) (numModes - 1)) * degree);

    for (int i = 0; i < numViews; ++i)
    {
        const auto lampAt = picture.spot (lampX, lampY + lampStep * (float) i);
        auto& l = lamp (lampAt.x, lampAt.y, lampRed, [this, i] { return lampIsLit (i); }, 24);
        l.setOblong();
        l.setUnlit (lampDark);
    }
}

void Ab16Editor::addKeys()
{
    using namespace place;
    const auto key = [this] (float x, float y, LedButton::Look look = LedButton::Look::framedOblong, int size = keyHeight) -> LedButton&
    {
        const auto at = picture.spot (x, y);
        auto& k = led ({}, at.x, at.y, look, red, size, 90);
        return k.setBare();
    };
    for (int i = 0; i < stepCount; ++i)
    {
        auto& k = key (columns[i % numColumns], keyRows[i / numColumns]);
        k.setHint ([this, i] { return hintOf (i); }, &status);
        k.onDown = [this, i] (bool secondary) { pressStep (i, secondary); refresh(); };
        k.onUp = [this] { if (whole (ids::jump) != 0) setWhole (ids::jump, 0); };
        keys[(size_t) i] = &k;
    }
    const auto pale = [] (LedButton& k, juce::Colour plastic) { k.drawSign = [plastic] (juce::Graphics& g, juce::Point<float> c) { drawPaleKey (g, c, plastic); }; };

    auto& mode = key (second, keyRows[0]).setRestColour (framePale);
    pale (mode, keyPale);
    mode.setLitColour (framePale);
    mode.setHint ([this]
    {
        if (page == Page::scales)
            return "MODE: on to the next of the four scales. This is number " + juce::String (slot + 1);
        if (page != Page::steps)
            return juce::String ("MODE: back to the steps");
        constexpr const char* now[numViews] = { "play or rest", "in or out of the sequence", "slide into the next step", "jump to that step" };
        return "MODE: what the step keys do. Now: " + juce::String (now[view]) + (view == stepJump ? "" : ".  With FUNCTION, or a right-click: CLEAR, every step as it was");
    }, &status);
    mode.onDown = [this] (bool secondary) { pressMode (secondary); refresh(); };

    functionKey = &key (second, keyRows[1]).setRestColour (framePale);
    pale (*functionKey, keyPale);
    functionKey->setLitColour (juce::Colours::white);
    functionKey->setHint ([this] { return page != Page::steps ? juce::String ("FUNCTION: back to the steps")
        : juce::String ("FUNCTION: the keys do what is printed under them, until it is pressed again. A right-click on a key does the same at once"); }, &status);
    functionKey->onDown = [this] (bool)
    {
        if (page != Page::steps)
            turnTo (Page::steps);
        else
            functionOn = ! functionOn;
        refresh();
    };

    const auto playAt = picture.spot (left, keyRows[1]);
    playKey = &press (ids::start, {}, playAt.x, playAt.y, LedButton::Look::framedOblong, red, keyHeight, 90).setBare().setRestColour (framePale);
    pale (*playKey, keyCream);
    playKey->setHint ("PLAY / STOP. In a song it plays while the song does", &status);

    auto& power = key (columns[0], 225.0f, LedButton::Look::dome, 62);
    power.setHint ([this]
    {
        constexpr const char* now[] = { "", "", "SETTINGS are up: point at a key to see what it switches", "MIDI CHANNEL is up: 1 to 16, along both rows", "SCALES are up: the keys are a piano's, MODE goes to the next scale" };
        return page <= Page::transpose ? juce::String ("Power: settings, then MIDI channel, then four scales of your own. After FUNCTION, straight to the scales")
                                       : juce::String (now[(int) page]) + ".  Power: on to the next.  FUNCTION: back to the steps";
    }, &status);
    power.onDown = [this] (bool) { pressPower(); refresh(); };
}

void Ab16Editor::addSockets()
{
    using namespace place;
    static const PatchBay sockets = Ab16Engine::makePatchBay();
    const auto at = [] (const char* id, bool output, int which) { return JackPlace { id, output, (double) picture.x (jacks[which]), (double) picture.y (jackRow), true }; };
    patchBay (sockets, { at ("cvA", true, 2), at ("gateA", true, 3), at ("cvB", true, 4), at ("gateB", true, 5), at ("syncIn", false, 6), at ("syncOut", true, 7) }, false);
    setJacksInFace(); // MIDI IN and OUT with them, which are the host's and take no cable
}

// ---- What the keys do

void Ab16Editor::pressStep (int key, bool secondary)
{
    const int column = key % numColumns, itsRow = key / numColumns;
    switch (page)
    {
        case Page::steps:
            if (functionOn || secondary)
                return pressFunctionKey (itsRow, column);
            if (view == stepJump)
                return setWhole (ids::jump, key + 1);
            return setWhole (ids::stepSwitches[view][key], 1 - whole (ids::stepSwitches[view][key]));
        case Page::transpose:
        {
            const auto* id = ids::transpose[row];
            const int now = whole (id);
            if (column == 0 && itsRow == row)
                return setWhole (id, now < 0 ? now + 12 : now - 12);
            if (column == 0)
                row = itsRow;
            else if (const int note = noteOfKey[key]; note >= 0)
                setWhole (id, now < 0 ? note - 12 : note);
            return;
        }
        case Page::global:
            if (itsRow == 1 && column < numSpeeds)
                setChoice (ids::speeds, column);
            else if (itsRow == 0 && globals[column].id != nullptr)
                setWhole (globals[column].id, 1 - whole (globals[column].id));
            return;
        case Page::channel:
            return setWhole (ids::channel, key + 1);
        case Page::scales:
            if (const int note = noteOfKey[key]; note >= 0)
                setWhole (ids::scales[slot], whole (ids::scales[slot]) ^ (1 << note));
            return;
    }
}

// What is printed under the keys. Pressed again, a range is 8 V and a scale is one's own, as on the original, where the
// three ranges are pressed together.
void Ab16Editor::pressFunctionKey (int itsRow, int column)
{
    if (column == 0)
    {
        row = itsRow;
        return turnTo (Page::transpose);
    }
    if (column <= volts5 + 1)
        return setChoice (ids::ranges[itsRow], choiceOf (ids::ranges[itsRow]) == column - 1 ? (int) hertzPerVolt : column - 1);
    const int which = column - 4;
    setChoice (ids::behaviours[itsRow], choiceOf (ids::behaviours[itsRow]) == which ? custom1 + which : which);
}

void Ab16Editor::pressMode (bool secondary)
{
    if (page == Page::scales)
    {
        slot = (slot + 1) % numCustomScales;
        return;
    }
    if (page != Page::steps)
        return turnTo (Page::steps);
    if (! functionOn && ! secondary)
    {
        view = (view + 1) % numViews;
        return;
    }
    if (view != stepJump)
        for (const auto* id : ids::stepSwitches[view])
            if (const int to = view == slides ? 0 : 1; whole (id) != to)
                setWhole (id, to);
}

void Ab16Editor::pressPower()
{
    const auto next = functionOn ? Page::scales : page == Page::global ? Page::channel : page == Page::channel ? Page::scales : page == Page::scales ? Page::steps : Page::global;
    turnTo (next);
}

// ---- What they show

Ab16Editor::Light Ab16Editor::lightOf (int key) const
{
    const auto lit = [] (bool on) { return on ? Light::on : Light::off; };
    const int column = key % numColumns, itsRow = key / numColumns, note = noteOfKey[key];
    switch (page)
    {
        case Page::steps:
            if (functionOn)
            {
                const int by = whole (ids::transpose[itsRow]), range = choiceOf (ids::ranges[itsRow]), behaviour = choiceOf (ids::behaviours[itsRow]);
                if (column == 0)
                    return by < 0 ? Light::blinking : lit (by > 0);
                if (column <= volts5 + 1)
                    return lit (range == hertzPerVolt || range == column - 1);
                return behaviour == custom1 + column - 4 ? Light::blinking : lit (behaviour == column - 4);
            }
            if (view == stepJump)
                return lit (((sequencer.litSteps() >> key) & 1u) != 0);
            return lit (whole (ids::stepSwitches[view][key]) == 1);
        case Page::transpose:
        {
            const int by = whole (ids::transpose[row]);
            if (column == 0)
                return itsRow != row ? Light::off : by < 0 ? Light::blinking : Light::on;
            return note < 0 ? Light::off : note == (by < 0 ? by + 12 : by) ? Light::on : Light::faint;
        }
        case Page::global:
            if (itsRow == 1)
                return lit (column == choiceOf (ids::speeds));
            return lit (globals[column].id != nullptr && whole (globals[column].id) == 1);
        case Page::channel: return lit (whole (ids::channel) == key + 1);
        case Page::scales:  return note < 0 ? Light::off : ((whole (ids::scales[slot]) >> note) & 1) != 0 ? Light::on : Light::faint;
    }
    return Light::off;
}

juce::String Ab16Editor::hintOf (int key) const
{
    const int column = key % numColumns, itsRow = key / numColumns, note = noteOfKey[key];
    const juce::String name = juce::String (itsRow == 0 ? "A" : "B") + juce::String (column + 1), cv = itsRow == 0 ? "CV A " : "CV B ";
    const auto function = [&] () -> juce::String
    {
        if (column == 0)
            return cv + "TRANSPOSE: the keys become a piano's";
        if (column <= volts5 + 1)
            return cv + "RANGE: how many volts its knobs reach. Pressed again: 8V, for hertz per volt. Now " + parameter (ids::ranges[itsRow])->getCurrentValueAsText();
        return cv + "BEHAVIOR: the scale its knobs keep to. Pressed again: the scale of your own on that key. Now " + parameter (ids::behaviours[itsRow])->getCurrentValueAsText();
    };
    switch (page)
    {
        case Page::steps:
        {
            if (functionOn)
                return function();
            const juce::String other = ".  With FUNCTION, or a right-click: " + function().upToFirstOccurrenceOf (":", false, false) + (column == 0 ? juce::String() : ".  Now " + parameter (column <= volts5 + 1 ? ids::ranges[itsRow] : ids::behaviours[itsRow])->getCurrentValueAsText());
            if (view == stepJump)
                return "Step " + name + ": jump to it, and start from it if it stands still" + other;
            constexpr const char* names[3] = { "GATE", "ACTIVE STEP", "SLIDE" };
            constexpr const char* off[3] = { "rests", "left out of the sequence", "steps to the next" };
            constexpr const char* on[3] = { "plays", "in the sequence", "slides to the next" };
            return "Step " + name + ":  " + names[view] + ", " + (whole (ids::stepSwitches[view][key]) == 1 ? on : off)[view] + other;
        }
        case Page::transpose:
        {
            const int by = whole (ids::transpose[row]);
            const juce::String now = (row == 0 ? "CV A now " : "CV B now ") + juce::String (by > 0 ? "+" : "") + juce::String (by) + " semitones.  FUNCTION: done";
            if (column == 0)
                return (itsRow == row ? juce::String ("TRANSPOSE: up (lit) or down (blinking). ") : "TRANSPOSE " + cv.trim() + " instead. ") + now;
            return (note >= 0 ? "TRANSPOSE to " + juce::String (noteNames[note]) + ". " : juce::String ("No note here. ")) + now;
        }
        case Page::global:
            if (itsRow == 0)
                return globals[column].hint;
            return column < numSpeeds ? juce::String ("STEP LENGTH: 1/4, 1/8 or 1/16; the first three take two steps for each pulse at SYNC IN, the others one. Now ") + parameter (ids::speeds)->getCurrentValueAsText() : juce::String ("Nothing on this key");
        case Page::channel: return "MIDI CHANNEL " + juce::String (key + 1) + " for row A; row B is on the one after it";
        case Page::scales:
            return note < 0 ? juce::String ("No note here") : "Scale " + juce::String (slot + 1) + ":  " + noteNames[note] + ". Chosen with FUNCTION and " + juce::StringArray ("LINEAR", "MINOR", "MAJOR", "CHROMA")[slot] + ", pressed twice";
    }
    return {};
}

bool Ab16Editor::lampIsLit (int which) const
{
    switch (page)
    {
        case Page::steps:
        case Page::transpose: return which == view;
        case Page::global:    return which <= activeSteps;
        case Page::channel:   return which >= slides;
        case Page::scales:    return which == slot && ticks % 10 < 6;
    }
    return false;
}

void Ab16Editor::refresh()
{
    ++ticks;
    for (int i = 0; i < stepCount; ++i)
    {
        const auto light = lightOf (i);
        auto& k = *keys[(size_t) i];
        k.setLitColour (light == Light::faint ? faintRed : red);
        k.setLit (light == Light::on || light == Light::faint || (light == Light::blinking && ticks % 10 < 6));
    }
    functionKey->setLit (functionOn || page != Page::steps);
    playKey->setLit (sequencer.isRunning());

    const unsigned steps = sequencer.litSteps();
    for (int i = 0; i < stepCount; ++i)
        if (((steps ^ shownSteps) >> i) & 1u)
            stepKnobs[(size_t) i]->setCap (((steps >> i) & 1u) != 0 ? capLit : capUnlit, notch, true);
    shownSteps = steps;
}
} // namespace omega::ab16
