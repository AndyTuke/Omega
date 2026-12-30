#include "UI/GrindEditor.h"
#include "Plugin/GrindProcessor.h"
#include "UI/GrindPrint.h"

#include <omega_grind_art.h>

namespace omega::grind
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 150.0f; // a knob's travel, either way from the top
constexpr int bigKnob = 52, smallKnob = 25;                               // bodies: a ring is drawn round them
const juce::Colour capGrey (0xff1b1c1c), lineWhite (0xfff1f1ee), keyGrey (0xff1c1d1d), red (0xffff2a20), green (0xff35e052), yellow (0xffffc21c);
const juce::Colour bankColours[numBanks] = { red, green, yellow };
constexpr const char *tempoShort[] = { "STEPS", "2 PPQ", "24 PPQ", "48 PPQ", "CV" };
constexpr const char *assignShort[] = { "ACCENT", "CLOCK", "CLOCK/2", "CLOCK/4", "RAMP", "SAW", "TRIANGLE", "RANDOM", "STEP 1", "VELOCITY", "PRESSURE", "BEND", "CC1", "CC2", "CC4", "CC7" };

// A row of lamps that light in different colours; transparent is off.
class ColourLamps : public juce::Component
{
public:
    ColourLamps (std::vector<float> places, float radius) : xs (std::move (places)), r (radius), shown (xs.size()) { setInterceptsMouseClicks (false, false); }
    void show (const std::vector<juce::Colour>& colours)
    {
        if (colours != shown)
        {
            shown = colours;
            repaint();
        }
    }
    void paint (juce::Graphics& g) override
    {
        for (size_t i = 0; i < xs.size(); ++i)
        {
            const bool lit = ! shown[i].isTransparent();
            art::lens (g, { xs[i], (float) getHeight() * 0.5f }, r, lit ? shown[i] : juce::Colour (0xffc4c4c4), lit, r * 1.9f);
        }
    }

private:
    std::vector<float> xs;
    float r;
    std::vector<juce::Colour> shown;
};

juce::String noteText (int midi) { return juce::MidiMessage::getMidiNoteName (midi, true, true, 4); }
} // namespace

GrindEditor::GrindEditor (GrindProcessor& p) : PanelEditor (p), synth (p)
{
    hideTitle();
    setFace ({ omega_grind_art::facegrind_jpg, omega_grind_art::facegrind_jpgSize });
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    addKnobs();
    addSwitches();
    addLamps();
    addSequencer();
    addKeyboard();
    addSockets();
    showRoles();
    finish();
}

void GrindEditor::addKnobs()
{
    const auto add = [this] (const char* id, float x, float y, int size) -> PanelKnob&
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (id, "", at.x, at.y, size);
        k.setCap (capGrey, lineWhite);
        k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn);
        return k;
    };
    using namespace place;
    const auto id = [] (Knob k) { return knobSpecs[k].id; };
    timbreKnob = &add (id (timbre), columns[0], topRow, bigKnob);
    colourKnob = &add (id (gateColour), columns[0], topRow, bigKnob);
    harmonicsKnob = &add (id (harmonics), columns[1], topRow, bigKnob);
    rangeKnob = &add (choiceSpecs[range].id, columns[1], topRow, bigKnob);
    add (id (frequency), columns[2], topRow, bigKnob);
    morphKnob = &add (id (morph), columns[3], topRow, bigKnob);
    decayKnob = &add (id (gateDecay), columns[3], topRow, bigKnob);
    add (id (cutoff), columns[4], topRow, bigKnob);
    add (id (resonance), columns[5], topRow, bigKnob);
    add (id (filterMod), columns[6], topRow, bigKnob);
    add (id (volume), columns[7], topRow, bigKnob);
    add (id (attack), columns[0], lowRow, bigKnob);
    add (id (decay), columns[1], lowRow, bigKnob);
    add (id (sustain), columns[2], lowRow, bigKnob);
    add (id (oscMod), columns[3], lowRow, bigKnob);
    add (id (lfoRate), columns[4], lowRow, bigKnob);
    glideKnob = &add (id (glide), columns[6], lowRow, bigKnob);
    add (id (vcMix), columns[7], lowRow, bigKnob);
    tempoKnob = &add (id (tempo), columns[0], 853, bigKnob);
    swingKnob = &add (id (swing), columns[0], 853, bigKnob);

    add (id (fmAmount), 535, topRow, smallKnob);
    add (id (timbreAmount), columns[0], smallRow, smallKnob);
    add (id (morphAmount), columns[3], smallRow, smallKnob);

    // While a step is being edited, two of the knobs are for it.
    const auto endless = [this] (float x, float y, std::function<juce::String()> hint, std::function<void (int)> turned)
    {
        auto made = std::make_unique<EndlessKnob> (status, std::move (hint), std::move (turned));
        made->setCap (capGrey, lineWhite);
        auto* raw = made.get();
        const int size = juce::roundToInt (bigKnob * 1.22);
        addCustom (std::move (made), PanelKnob::boundsFor (picture.spot (x, y), size));
        return raw;
    };
    stepLengthKnob = endless (columns[0], 853, [this] { return editedStep() + "  |  turn for the gate's length, 8 to tie; with SHIFT, for how often it repeats"; }, [this] (int steps)
    {
        if (choiceOf (ids::shift) != 0)
            turnStep (PanelButton::ratchetUp, PanelButton::ratchetDown, steps);
        else
            turnStep (PanelButton::gateUp, PanelButton::gateDown, steps);
    });
    stepGlideKnob = endless (columns[6], lowRow, [this] { return editedStep() + "  |  turn to glide into this step, or not"; }, [this] (int steps)
    {
        if ((synth.view().step.glide != 0) != (steps > 0))
            presser (PanelButton::glide)();
    });
}

void GrindEditor::addSwitches()
{
    using namespace place;
    slide (choiceSpecs[filterMode].id, picture.spot (columns[4], switchRow), 2, true, 14.0f, "low-pass or high-pass").setToggle();
    slide (choiceSpecs[filterSource].id, picture.spot (columns[5], switchRow), 2, true, 14.0f, "what VCF MOD moves the cutoff with").setToggle();
    slide (choiceSpecs[filterPolarity].id, picture.spot (columns[6], switchRow), 2, true, 14.0f, "which way it moves it").setToggle();
    slide (choiceSpecs[vcaMode].id, picture.spot (columns[7], switchRow), 3, true, 9.0f, "the envelope sets the loudness, opens a low-pass gate that dims the sound as it fades, or neither: always on").setToggle();
    slide (choiceSpecs[lfoShape].id, picture.spot (columns[5], shapeRow), 2, true, 14.0f, "the LFO's wave").setToggle();

    slide (choiceSpecs[hostSync].id, picture.spot (syncX, songY), 2, true, slidePitch, "the sequencer steps with the song, instead of at TEMPO");
    slide (choiceSpecs[hostSteps].id, picture.spot (stepsX, songY), 4, true, slidePitch, "how many steps in one of the song's beats: 1, 2, 4 or 8");
    const auto chooser = [this] (Choice c, float x, auto names, const char* hint)
    {
        const auto at = picture.spot (x, songY);
        auto& b = led ("", at.x, at.y, LedButton::Look::lettering, juce::Colour (0xffff5a30), 16, 94);
        b.setRestColour (juce::Colour (0xffff8a66));
        const juce::String id (choiceSpecs[c].id);
        const int count = choiceSpecs[c].count;
        b.onDown = [this, id, count] (bool back) { setChoice (id, (choiceOf (id) + (back ? count - 1 : 1)) % count); };
        b.onWheel = [this, id, count] (int way) { setChoice (id, juce::jlimit (0, count - 1, choiceOf (id) + way)); };
        b.setHint ([this, id, hint] { return parameter (id)->getName (64).toUpperCase() + ":  " + parameter (id)->getCurrentValueAsText() + "  |  " + hint; }, &status);
        watch (id, [&b, names] (float v) { b.setName (names (juce::roundToInt (v))); });
    };
    chooser (tempoInput, tempoX, [] (int i) { return juce::String (tempoShort[i]); }, "click for the next: the TEMPO socket takes a pulse for each step, 2, 24 or 48 in a beat, or a voltage that changes the speed");
    chooser (assign, assignX, [] (int i) { return juce::String (assignShort[i]); }, "click for the next: what the ASSIGN socket gives out");
}

void GrindEditor::addLamps()
{
    using namespace place;
    const auto row = [this] (float x, float step, int count, float y, float radius)
    {
        std::vector<float> xs;
        const float first = picture.x (x), across = step * picture.scaleX;
        for (int i = 0; i < count; ++i)
            xs.push_back (12.0f + across * (float) i);
        auto made = std::make_unique<ColourLamps> (xs, radius);
        auto* raw = made.get();
        addCustom (std::move (made), juce::Rectangle<float> (first - 12.0f, picture.y (y) - 12.0f, 24.0f + across * (float) (count - 1), 24.0f).toNearestInt());
        return raw;
    };
    auto* models = row (modelLampX, modelLampStep, modelsPerBank, smallRow, 4.6f);
    auto* places = row (locationX, locationStep, 8, keyRowTop, 5.2f);
    const auto lfo = picture.spot (1190, 596), power = picture.spot (1832, 806);
    lamp (lfo.x, lfo.y, red, [this] { return synth.view().lfoHigh; }, 12);
    lamp (power.x, power.y, juce::Colour (0xffffb21e), [] { return true; }, 12);

    onTimer = [this, models, places]
    {
        const auto v = synth.view();
        std::vector<juce::Colour> m (modelsPerBank);
        const int bank = v.model / modelsPerBank;
        m[(size_t) (v.model % modelsPerBank)] = bankColours[bank];
        models->show (m);
        bankKey->setLitColour (bankColours[choiceOf (choiceSpecs[Choice::model].id) / modelsPerBank]);

        // The eight lamps: the pattern or the bank while one is picked, else the keyboard's octave, or the page and the step it plays.
        std::vector<juce::Colour> l (8);
        const int pattern = choiceOf (ids::pattern);
        const bool steps = choiceOf (choiceSpecs[stepMode].id) != 0;
        if (patternArmed || bankArmed)
            l[(size_t) (bankArmed ? pattern / 8 : pattern % 8)] = yellow;
        else if (! steps)
            l[(size_t) choiceOf (choiceSpecs[octave].id)] = red;
        else
        {
            l[v.page] = red;
            if (v.running && v.playStep >= 0)
                l[(size_t) (v.playStep / 8)] = v.playStep / 8 == v.page ? yellow : green;
        }
        places->show (l);
        showRoles();
        if (shiftFor > 0 && --shiftFor == 0)
            setToggle (ids::shift, false);
    };
}

LedButton& GrindEditor::key (const juce::String& hint, float x, float y, LedButton::Look look, int height, juce::Colour lit)
{
    const auto at = picture.spot (x, y);
    auto& b = led ("", at.x, at.y, look, lit, height, look == LedButton::Look::keyBroad ? juce::roundToInt ((float) height * 52.0f / 30.0f) : height);
    b.setRestColour (keyGrey);
    b.setHint (hint, &status);
    b.setBare();
    return b;
}

std::function<void()> GrindEditor::presser (PanelButton button)
{
    if (pressers.empty())
        for (int i = 0; i < (int) PanelButton::numButtons; ++i)
            pressers.push_back (std::make_unique<ButtonPulse> (state(), buttonId ((PanelButton) i)));
    return [pulse = pressers[(size_t) button].get()] { pulse->fire(); };
}

void GrindEditor::turnStep (PanelButton up, PanelButton down, int steps) { presser (steps > 0 ? up : down)(); }

void GrindEditor::setToggle (const juce::String& id, bool on)
{
    auto* p = parameter (id);
    if ((p->getValue() > 0.5f) == on)
        return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (on ? 1.0f : 0.0f);
    p->endChangeGesture();
}

bool GrindEditor::shifted (bool secondary) const { return secondary || choiceOf (ids::shift) != 0; }

juce::String GrindEditor::editedStep() const
{
    const auto v = synth.view();
    return "STEP " + juce::String (v.editStep + 1) + ":  " + (v.step.rest != 0 ? juce::String ("rest") : noteText (v.step.note)) + ", gate " + juce::String (v.step.gateLength) + "/8"
           + (v.step.ratchet > 1 ? ", x" + juce::String (v.step.ratchet) : juce::String()) + (v.step.accent != 0 ? ", accent" : "") + (v.step.glide != 0 ? ", glide" : "");
}

void GrindEditor::addSequencer()
{
    using namespace place;
    using Look = LedButton::Look;
    const juce::String modelId (choiceSpecs[Choice::model].id), arpId (choiceSpecs[arpMode].id), orderId (choiceSpecs[arpOrder].id), octaveId (choiceSpecs[octave].id), modeId (choiceSpecs[stepMode].id);
    const auto modelNow = [this, modelId] { return choiceOf (modelId); };
    const auto chooseModel = [this, modelId] (int bank, int place) { setChoice (modelId, bank * modelsPerBank + (place + modelsIn (bank)) % modelsIn (bank)); };

    bankKey = &key ({}, 305, smallRow, Look::keyBlock, 50, red);
    bankKey->setHint ([this, modelId] { return "BANK:  " + parameter (modelId)->getCurrentValueAsText() + "  |  click for the next bank: red, green or yellow. Right-click to hold it down: TIMBRE and MORPH then set the low-pass gate's colour and decay"; }, &status);
    bankKey->onDown = [this, modelNow, chooseModel] (bool secondary)
    {
        if (secondary || bankHeld)
            bankHeld = ! bankHeld;
        else
        {
            const int bank = (modelNow() / modelsPerBank + 1) % numBanks;
            chooseModel (bank, std::min (modelNow() % modelsPerBank, modelsIn (bank) - 1));
        }
        showRoles();
    };
    modelKey = &key ({}, 766, smallRow, Look::keyBlock, 50, juce::Colour (0xffd9d9d4));
    modelKey->setHint ([this, modelId] { return "MODEL:  " + parameter (modelId)->getCurrentValueAsText() + "  |  click or scroll for another sound. Right-click to hold it down: HARMONICS then sets FREQUENCY's range"; }, &status);
    modelKey->onDown = [this, modelNow, chooseModel] (bool secondary)
    {
        if (secondary || modelHeld)
            modelHeld = ! modelHeld;
        else
            chooseModel (modelNow() / modelsPerBank, modelNow() % modelsPerBank + 1);
        showRoles();
    };
    modelKey->onWheel = [modelNow, chooseModel] (int way) { chooseModel (modelNow() / modelsPerBank, modelNow() % modelsPerBank + way); };

    // A click with SHIFT, whichever way it comes; the parameter stays on just long enough for the sequencer to see both.
    const auto withShift = [this] (bool secondary, std::function<void()> act)
    {
        if (secondary && choiceOf (ids::shift) == 0)
        {
            setToggle (ids::shift, true);
            shiftFor = 4;
        }
        act();
    };
    const auto small = [this] (const char* hint, int column, float y, juce::Colour lit = red) -> LedButton& { return key (hint, smallKeys[column], y, Look::keyBroad, 23, lit); };

    auto& hold = small ("HOLD / REST:  repeats the step while it is held; makes the step being edited or recorded a rest. With SHIFT it mutes the sequencer", 0, keyRowTop);
    hold.onDown = [this, empty = presser (PanelButton::clear)] (bool secondary)
    {
        if (std::exchange (patternArmed, false))
            return empty();
        const juce::String muteId (choiceSpecs[mute].id);
        if (shifted (secondary))
            setChoice (muteId, 1 - choiceOf (muteId));
        else
            setToggle (buttonId (PanelButton::hold), true);
    };
    hold.onUp = [this] { setToggle (buttonId (PanelButton::hold), false); };
    auto& reset = small ("RESET / ACCENT:  back to step 1; accents the step being edited, or the notes being recorded. With SHIFT it accents every step", 1, keyRowTop);
    reset.onDown = [withShift, fire = presser (PanelButton::reset)] (bool secondary) { withShift (secondary, fire); };
    auto& arp = small ("", 2, keyRowTop);
    arp.setHint ([this, arpId, orderId] { return "ARPEGGIATOR:  " + parameter (arpId)->getCurrentValueAsText() + ", " + parameter (orderId)->getCurrentValueAsText()
                                                 + "  |  click for on, hold and off, scroll for its order. With SHIFT, SET END: then press the key of the last step"; }, &status);
    arp.onDown = [this, arpId, fire = presser (PanelButton::setEnd)] (bool secondary)
    {
        if (shifted (secondary))
            fire();
        else
            setChoice (arpId, (choiceOf (arpId) + 1) % 3);
    };
    arp.onWheel = [this, orderId] (int way) { setChoice (orderId, juce::jlimit (0, choiceSpecs[arpOrder].count - 1, choiceOf (orderId) + way)); };
    auto& pattern = small ("", 3, keyRowTop, yellow);
    pattern.setHint ([this] { return "PATTERN:  " + parameter (ids::pattern)->getCurrentValueAsText() + "  |  then press a key from 1 to 8, or HOLD / REST to empty this one. With SHIFT, one of the eight banks"; }, &status);
    pattern.onDown = [this] (bool secondary)
    {
        bool &wanted = shifted (secondary) ? bankArmed : patternArmed, &other = shifted (secondary) ? patternArmed : bankArmed;
        wanted = ! wanted;
        other = false;
    };

    auto& shiftKey = small ("SHIFT:  click it on for what is printed in white boxes, and off again. A right click, or your own Shift key and a click, does it for one press", 0, keyRowLow, juce::Colour (0xffd9d9d4));
    shiftKey.onDown = [this] (bool) { shiftFor = 0; setToggle (ids::shift, choiceOf (ids::shift) == 0); };
    auto& page = small ("PAGE:  the next eight steps", 1, keyRowLow);
    page.onDown = [fire = presser (PanelButton::page)] (bool) { fire(); };
    auto& play = small ("PLAY / STOP:  starts and stops the sequencer. With SHIFT it plays backwards", 2, keyRowLow, green);
    play.onDown = [this, fire = presser (PanelButton::playStop)] (bool secondary)
    {
        const juce::String reverseId (choiceSpecs[reverse].id);
        if (shifted (secondary))
            setChoice (reverseId, 1 - choiceOf (reverseId));
        else
            fire();
    };
    auto& record = small ("REC:  with the keys in KYBD mode, writes the notes you play into the pattern", 3, keyRowLow);
    record.onDown = [this, modeId, fire = presser (PanelButton::record)] (bool)
    {
        if (! synth.view().recording)
            setChoice (modeId, 0);
        fire();
    };

    const auto arrow = [this, octaveId, modeId] (bool secondary, int way, PanelButton move)
    {
        if (shifted (secondary))
            setChoice (modeId, way < 0 ? 0 : 1);
        else if (choiceOf (modeId) == 0)
            setChoice (octaveId, juce::jlimit (0, choiceSpecs[octave].count - 1, choiceOf (octaveId) + way));
        else
            presser (move)();
    };
    auto& kybd = key ("KYBD:  an octave down, or the page or step before. With SHIFT, the keys play notes", 821, keyRowLow, Look::keyBroad, 23, green);
    kybd.onDown = [arrow] (bool secondary) { arrow (secondary, -1, PanelButton::left); };
    auto& stepKey = key ("STEP:  an octave up, or the next page or step. With SHIFT, the keys are the pattern's steps", 908, keyRowLow, Look::keyBroad, 23, yellow);
    stepKey.onDown = [arrow] (bool secondary) { arrow (secondary, 1, PanelButton::right); };

    const auto before = onTimer;
    onTimer = [this, before, arpId, modeId, &hold, &reset, &arp, &pattern, &shiftKey, &play, &record, &kybd, &stepKey]
    {
        before();
        const auto v = synth.view();
        const bool editing = v.editStep >= 0;
        hold.setLit (choiceOf (choiceSpecs[mute].id) != 0 || (editing && v.step.rest != 0));
        reset.setLit (v.accentArmed || (editing && v.step.accent != 0));
        arp.setLitColour (v.setEnd ? yellow : choiceOf (arpId) == arpHold ? green : red);
        arp.setLit (v.setEnd || choiceOf (arpId) != arpOff);
        pattern.setLit (patternArmed || bankArmed);
        shiftKey.setLit (choiceOf (ids::shift) != 0);
        play.setLitColour (choiceOf (choiceSpecs[reverse].id) != 0 ? yellow : green);
        play.setLit (v.running);
        record.setLit (v.recording);
        kybd.setLit (choiceOf (modeId) == 0);
        stepKey.setLit (choiceOf (modeId) != 0);
    };
}

void GrindEditor::addKeyboard()
{
    using namespace place;
    std::array<LedButton*, numKeys> keys {};
    static constexpr int blackOrder[] = { 1, 3, 6, 8, 10 };
    const juce::String modeId (choiceSpecs[stepMode].id);
    for (int k = 0; k < numKeys; ++k)
    {
        const int white = whiteKeyOf (k), black = (int) (std::find (std::begin (blackOrder), std::end (blackOrder), k) - std::begin (blackOrder));
        auto& made = white >= 0 ? key ({}, lowerX + socketStep * (float) white, lowerY, LedButton::Look::keyBlock, 48, red) : key ({}, upperKeys[black], upperY, LedButton::Look::keyBlock, 48, red);
        keys[(size_t) k] = &made;
        made.setHint ([this, k, white, modeId]
        {
            const auto note = noteText (12 * (choiceOf (choiceSpecs[octave].id) + 1) + k);
            const auto v = synth.view();
            if (choiceOf (modeId) == 0)
                return "KEY " + note + ":  plays it" + (v.recording ? " into the pattern" : "");
            if (v.editStep >= 0)
                return editedStep() + "  |  this key makes it " + note + ". With SHIFT, edits another step";
            return white < 0 ? "KEY " + note + ":  plays in KYBD mode" : "STEP " + juce::String (v.page * 8 + white + 1) + ":  on or off. With SHIFT, or a right click, edits it";
        }, &status);
        made.onDown = [this, k, white] (bool secondary)
        {
            if ((patternArmed || bankArmed) && white >= 0)
            {
                const int now = choiceOf (ids::pattern);
                setChoice (ids::pattern, bankArmed ? white * 8 + now % 8 : now / 8 * 8 + white);
                patternArmed = bankArmed = false;
                return;
            }
            if (secondary && choiceOf (ids::shift) == 0)
            {
                setToggle (ids::shift, true);
                shiftFor = 4;
            }
            setToggle (keyId (k), true);
        };
        made.onUp = [this, k] { setToggle (keyId (k), false); };
    }

    const auto before = onTimer;
    onTimer = [this, before, keys, modeId]
    {
        before();
        const auto v = synth.view();
        const bool steps = choiceOf (modeId) != 0;
        for (int k = 0; k < numKeys; ++k)
        {
            const int white = whiteKeyOf (k), place = v.page * 8 + white;
            bool lit = false;
            juce::Colour colour = red;
            if (! steps || v.editStep >= 0)
                lit = v.editStep >= 0 && steps ? v.step.rest == 0 && v.step.note == 12 * (choiceOf (choiceSpecs[octave].id) + 1) + k : parameter (keyId (k))->getValue() > 0.5f;
            else if (white >= 0)
            {
                const bool playing = v.running && place == v.playStep;
                lit = (v.stepsOn >> white & 1) != 0 || playing;
                colour = playing ? yellow : red;
            }
            keys[(size_t) k]->setLitColour (v.editStep >= 0 && steps ? green : colour);
            keys[(size_t) k]->setLit (lit);
        }
    };
}

void GrindEditor::addSockets()
{
    static const PatchBay sockets = GrindEngine::makePatchBay();
    static constexpr const char* ids[2][17] = {
        { "timbre", "harmonics", "fm", "morph", "vcfIn", "cutoff", "resonance", "mix1", "mix2", "mixControl", "vcMix", "lfoTri", "osc1", "osc2", "env", "vca", "phones" },
        { "model", "vOct", "level", "trig", "tempo", "play", "reset", "hold", "envGate", "vcaCv", "lfoRate", "lfoSq", "noise", "assign", "kb", "gate", "vcf" } };
    const auto at = [] (int row, int i) { return JackPlace { ids[row][i], i >= (row == 0 ? 10 : 11), (double) picture.x (place::socketX + place::socketStep * (float) i), (double) picture.y (place::socketY[row]), true }; };
    patchBay (sockets, { at (0, 0), at (0, 1), at (0, 2), at (0, 3), at (0, 4), at (0, 5), at (0, 6), at (0, 7), at (0, 8), at (0, 9), at (0, 10), at (0, 11), at (0, 12), at (0, 13), at (0, 14), at (0, 15), at (0, 16),
                         at (1, 0), at (1, 1), at (1, 2), at (1, 3), at (1, 4), at (1, 5), at (1, 6), at (1, 7), at (1, 8), at (1, 9), at (1, 10), at (1, 11), at (1, 12), at (1, 13), at (1, 14), at (1, 15), at (1, 16) }, false);
    setRoundJacks();
}

// Which of the knobs that share a place is there now.
void GrindEditor::showRoles()
{
    const bool edits = synth.view().editStep >= 0, shift = choiceOf (ids::shift) != 0;
    bankKey->setLit (true);
    modelKey->setLit (modelHeld);
    timbreKnob->setVisible (! bankHeld);
    colourKnob->setVisible (bankHeld);
    morphKnob->setVisible (! bankHeld);
    decayKnob->setVisible (bankHeld);
    harmonicsKnob->setVisible (! modelHeld);
    rangeKnob->setVisible (modelHeld);
    stepLengthKnob->setVisible (edits);
    stepGlideKnob->setVisible (edits);
    glideKnob->setVisible (! edits);
    tempoKnob->setVisible (! edits && ! shift);
    swingKnob->setVisible (! edits && shift);
}
} // namespace omega::grind
