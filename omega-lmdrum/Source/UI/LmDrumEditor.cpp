#include "UI/LmDrumEditor.h"
#include "Plugin/LmDrumProcessor.h"

#include <UI/PanelArt.h>

#include <optional>

namespace omega::lmdrum
{
using namespace omega::ui;

namespace
{
// Lines, boxes, slots and knob marks are in the face's picture (lmdrum_ink in tools/panel-art/render.py): a control
// moved here moves there too.
const juce::Colour ink { 0xffeadfc9 }, paper { 0xff1a1816 }, tan { 0xffe08a4c };
const juce::Colour screenBack { 0xff0e1214 }, screenInk { 0xffa9d8e6 }, screenDim { 0xff2c3a40 }, screenLoud { 0xffeaf8fc };
const juce::Colour softLight = colour::accent, loudLight = colour::bitOn, playLight = colour::playHead, sendLight = colour::ownOutLit;

constexpr int smallKey = 28, padKey = 46, transportKey = 40, knobSize = 38;
constexpr int functionX = 76, functionPitch = 68, functionRow = 124, editRow = 218;
constexpr int programX = 66, programPitch = 48, programRow = 292, pageRow = 342, transportRow = 400;
constexpr int padX = 76, padPitch = 69, padRow = 478, padRowPitch = 84, padsPerPage = 16, numPages = DrumSequencer::maxSteps / padsPerPage;
constexpr int soundX = 660, soundRow = 128, tuneX = 660, tunePitch = 68, tuneRow = 212;
constexpr int mixX = 652, mixPitch = 33, panRow = 292, panTravel = 36, voiceRow = 352, levelRow = 482, levelTravel = 150;

struct Scale { int stepsPerQuarter; const char* name; };
constexpr Scale scales[] = { { 2, "1/8" }, { 3, "1/8 T" }, { 4, "1/16" }, { 6, "1/16 T" }, { 8, "1/32" } };

int scaleIndex (int stepsPerQuarter)
{
    for (int i = 0; i < (int) std::size (scales); ++i)
        if (scales[i].stepsPerQuarter == stepsPerQuarter)
            return i;
    return 2;
}

// Each pad's sound in PADS mode. The original's order would need a shift key: it has two of some drums, we have a soft click.
constexpr Voice padVoices[16] = { cabasa, tambourine, hiConga, loConga, cowbell, claps, ride, crash,
                                  bass, snare, sidestick, closedHat, openHat, hiTom, midTom, loTom };

// COPY and PASTE work between any two of these open in one program.
std::optional<DrumPattern>& clipboard()
{
    static std::optional<DrumPattern> copied;
    return copied;
}

// The pads' lights: each dark, soft, loud or playing.
class PadLights : public juce::Component
{
public:
    enum State { dark, soft, loud, playing };
    static constexpr int radius = 5;

    explicit PadLights (std::function<int (int)> stateOfPad) : stateOf (std::move (stateOfPad)) { setInterceptsMouseClicks (false, false); }

    void refresh()
    {
        std::array<int, 16> now {};
        for (int i = 0; i < 16; ++i)
            now[(size_t) i] = stateOf (i);
        if (now != shown)
        {
            shown = now;
            repaint();
        }
    }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < 16; ++i)
        {
            const auto c = juce::Point<int> (padX + i % 8 * padPitch, padRow + i / 8 * padRowPitch - padKey / 2 - 9) - getPosition();
            const int state = shown[(size_t) i];
            art::lens (g, c.toFloat(), (float) radius, state == playing ? playLight : state == loud ? loudLight : state == soft ? softLight : colour::bitOff.darker (0.5f),
                       state != dark, (float) radius * 1.9f);
        }
    }

private:
    std::function<int (int)> stateOf;
    std::array<int, 16> shown {};
};

// The screen: the pattern's name and size, and sixteen of its steps for every drum. Click a square for a full hit,
// right-click for a soft one, a drum's name to choose it.
class Screen : public juce::Component
{
public:
    struct Shown
    {
        juce::String title, right;
        DrumPattern pattern;
        int page = 0, voice = 0, playing = -1;
        bool operator== (const Shown&) const = default;
    };
    static constexpr int nameWidth = 54, headRow = 18, row = 8, cell = 18, edge = 5;
    static constexpr int width = nameWidth + 16 * cell + 2 * edge, height = headRow + numVoices * row + 2 * edge + 4;

    explicit Screen (StatusBar& s) : status (s) {}

    std::function<void (int voice, int step, bool soft)> onStep;
    std::function<void (int voice)> onVoice;
    void show (const Shown& s) { if (! (s == now)) { now = s; repaint(); } }

    void paint (juce::Graphics& g) override
    {
        const auto all = getLocalBounds().toFloat();
        g.setColour (screenBack);
        g.fillRoundedRectangle (all, 3.0f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (all.reduced (0.75f), 3.0f, 1.5f);

        g.setColour (screenInk);
        g.setFont (panelFont (12.5f));
        g.drawText (now.title, edge + 2, edge - 1, 200, headRow - 2, juce::Justification::centredLeft, false);
        g.drawText (now.right, width - edge - 202, edge - 1, 200, headRow - 2, juce::Justification::centredRight, false);

        g.setFont (panelFont (9.0f));
        for (int v = 0; v < numVoices; ++v)
        {
            const int y = edge + headRow + v * row;
            const bool chosen = v == now.voice;
            if (chosen)
            {
                g.setColour (screenInk);
                g.fillRect (edge, y, nameWidth - 3, row);
            }
            g.setColour (chosen ? screenBack : screenInk);
            g.drawText (juce::String (voiceNames[v]).toUpperCase(), edge + 2, y - 1, nameWidth - 5, row + 2, juce::Justification::centredLeft, false);
            for (int i = 0; i < padsPerPage; ++i)
            {
                const int step = now.page * padsPerPage + i;
                if (step >= now.pattern.length)
                    break;
                const auto box = juce::Rectangle<int> (edge + nameWidth + i * cell, y, cell, row).toFloat().reduced (1.0f, 1.0f);
                const auto what = stepOf (now.pattern, v, step);
                const bool beat = step % now.pattern.stepsPerQuarter == 0;
                g.setColour (step == now.playing ? playLight.withAlpha (0.55f) : beat ? screenDim.brighter (0.35f) : screenDim);
                g.fillRect (box);
                if (what == Loudness::off)
                    continue;
                g.setColour (step == now.playing ? playLight.brighter (0.5f) : screenLoud);
                g.fillRect (what == Loudness::loud ? box : box.withSizeKeepingCentre (box.getWidth() * 0.5f, 3.0f));
            }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const int v = (e.y - edge - headRow) / row, i = (e.x - edge - nameWidth) / cell;
        if (e.y < edge + headRow || v >= numVoices)
            return;
        if (e.x < edge + nameWidth)
            onVoice (v);
        else if (const int step = now.page * padsPerPage + i; i < padsPerPage && step < now.pattern.length)
            onStep (v, step, e.mods.isPopupMenu() || e.mods.isShiftDown());
    }
    void mouseMove (const juce::MouseEvent& e) override
    {
        const int v = (e.y - edge - headRow) / row, i = (e.x - edge - nameWidth) / cell;
        if (e.y < edge + headRow || v >= numVoices || i >= padsPerPage)
            status.show ({});
        else if (e.x < edge + nameWidth)
            status.show (juce::String (voiceNames[v]).toUpperCase() + ": click to work on it");
        else
            status.show (juce::String (voiceNames[v]).toUpperCase() + ", STEP " + juce::String (now.page * padsPerPage + i + 1)
                         + ": click for a loud hit, right-click for a soft one, again to take it off");
    }
    void mouseExit (const juce::MouseEvent&) override { status.show ({}); }

private:
    StatusBar& status;
    Shown now;
};
} // namespace

LmDrumEditor::LmDrumEditor (LmDrumProcessor& p) : PanelEditor (p), processor (p)
{
    dice = (std::uint32_t) juce::Random::getSystemRandom().nextInt() | 1u;
    setInk (ink, paper, tan);
    setFace ("lmdrum");
    setTitlePosition (46, 40, 1120, 36);
    printColoured ("8-BIT SAMPLED DRUM MACHINE", 330, 55, 12.0f, tan);
    addFunctions();
    addProgramming();
    addPads();
    addSound();
    addMixer();
    addJacks();
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

int LmDrumEditor::voice() const { return choiceOf ("voice"); }

LedButton& LmDrumEditor::key (int x, int y, int size, const juce::String& name, const juce::String& hint)
{
    auto& k = led ({}, x, y, LedButton::Look::keyBig, colour::accent, size, size + 4);
    k.setRestColour (colour::padBlack);
    k.setHint (hint, &status);
    // Two words go on two lines, as there is little room beside them.
    const int above = y - size / 2 - 9;
    if (const int gap = name.indexOfChar (' '); gap > 0 && size <= smallKey)
    {
        printLabel (name.substring (0, gap), x, above - 10, 10.5f);
        printLabel (name.substring (gap + 1), x, above, 10.5f);
    }
    else if (name.isNotEmpty())
        printLabel (name, x, above, 10.5f);
    return k;
}

void LmDrumEditor::addFunctions()
{
    const auto at = [] (int i) { return functionX + i * functionPitch; };
    const auto onOff = [this] (const char* id, int x, int y, const char* name, const juce::String& what) -> LedButton&
    {
        const juce::String title (name);
        auto& k = key (x, y, smallKey, title, {});
        k.setHint ([this, id, title, what] { return title + ":  " + (choiceOf (id) != 0 ? "On" : "Off") + "  |  " + what; }, &status);
        k.onDown = [this, id] (bool) { setChoice (id, choiceOf (id) == 0 ? 1 : 0); };
        watch (id, [&k] (float v) { k.setLit (v > 0.5f); });
        return k;
    };
    onOff ("hostSync", at (0), functionRow, "HOST SYNC", "play with the DAW, at its tempo");

    key (at (1), functionRow, smallKey, "RANDOM", "RANDOM: new steps for the chosen drum in this pattern. Right-click: for every drum").onDown = [this] (bool all)
    {
        disarm();
        const int pattern = processor.selectedPattern();
        for (int v = 0; v < numVoices; ++v)
            if (all || v == voice())
                randomiseVoice (processor.sequencer(), pattern, v, dice);
        processor.patternChanged();
        refresh();
    };

    const auto repeat = [this] (const char* id, int x, const char* name, const juce::String& what)
    {
        const juce::String title (name);
        auto& k = key (x, functionRow, smallKey, title, {});
        const auto step = [this, id] (int by) { setChoice (id, (choiceOf (id) + by + 5) % 5); };
        k.setHint ([this, id, title, what] { return title + ":  " + parameter (id)->getCurrentValueAsText() + "  |  " + what; }, &status);
        k.onDown = [step] (bool back) { step (back ? -1 : 1); };
        k.onWheel = step;
        auto readout = std::make_unique<juce::Label>();
        readout->setFont (panelFont (10.0f));
        readout->setJustificationType (juce::Justification::centred);
        readout->setBorderSize ({});
        readout->setColour (juce::Label::textColourId, tan);
        readout->setInterceptsMouseClicks (false, false);
        auto* text = readout.get();
        addCustom (std::move (readout), { x - 20, functionRow + smallKey / 2 + 2, 40, 12 });
        watch (id, [this, id, &k, text] (float v)
        {
            k.setLit (v > 0.5f);
            text->setText (parameter (id)->getCurrentValueAsText().toUpperCase(), juce::dontSendNotification);
        });
    };
    repeat ("stepRepeat", at (2), "STEP REPEAT", "while TRIGGER is held, this many steps go round and round. Click or scroll to change");
    repeat ("noteRepeat", at (3), "NOTE REPEAT", "while TRIGGER is held, the chosen drum plays this many times a step. Click or scroll to change");

    fillKey = &press ("btnFill", {}, at (4), functionRow, LedButton::Look::keyBig, colour::accent, smallKey, smallKey + 4);
    fillKey->setRestColour (colour::padBlack);
    fillKey->setHint ("AUTOFILL: a drum fill from here to the end of the bar, while a pattern plays", &status);
    printLabel ("AUTO", at (4), functionRow - smallKey / 2 - 19, 10.5f);
    printLabel ("FILL", at (4), functionRow - smallKey / 2 - 9, 10.5f);

    auto& trigger = hold ("trigger", {}, at (5), functionRow, LedButton::Look::keyBig, colour::bitOn, smallKey);
    trigger.setRestColour (colour::padBlack);
    trigger.setHint ("TRIGGER: hold for the step and note repeats; with both off it plays the chosen drum", &status);
    printLabel ("TRIGGER", at (5), functionRow - smallKey / 2 - 9, 10.5f);

    // ---- EDIT and MODE
    printColoured ("EDIT", at (1), 179, 11.0f, tan);
    printColoured ("PADS DO", at (4), 179, 11.0f, tan);
    key (at (0), editRow, smallKey, "COPY", "COPY: remember this pattern").onDown = [this] (bool)
    {
        disarm();
        clipboard() = processor.sequencer().pattern (processor.selectedPattern());
        refresh();
    };
    pasteKey = &key (at (1), editRow, smallKey, "PASTE", "PASTE: put the remembered pattern here, over what is in this one");
    pasteKey->onDown = [this] (bool)
    {
        disarm();
        if (clipboard())
            processor.setPattern (processor.selectedPattern(), *clipboard());
        refresh();
    };
    eraseKey = &key (at (2), editRow, smallKey, "ERASE", "ERASE: press twice to empty this pattern. Or press it and then one of the keys over the sliders to erase that drum");
    eraseKey->onDown = [this] (bool)
    {
        const bool again = eraseArmed;
        disarm();
        eraseArmed = ! again;
        if (again)
        {
            auto p = processor.sequencer().pattern (processor.selectedPattern());
            p.hits.fill (0);
            p.soft.fill (0);
            processor.setPattern (processor.selectedPattern(), p);
        }
        refresh();
    };

    static constexpr struct { const char *name, *hint; } modes[] = {
        { "PATTERN", "PATTERN: a pad chooses a pattern, from the next time round" },
        { "STEP", "STEP: a pad puts the chosen drum on a step. Click for a loud hit, right-click for a soft one" },
        { "PADS", "PADS: a pad plays its drum, and writes it in the pattern while REC is on. Right-click for a soft hit" } };
    for (int m = 0; m < 3; ++m)
    {
        auto& k = key (at (3 + m), editRow, smallKey, modes[m].name, modes[m].hint);
        k.onDown = [this, m] (bool) { disarm(); setChoice ("mode", m); refresh(); };
        watch ("mode", [&k, m] (float v) { k.setLit (juce::roundToInt (v) == m); });
    }

    // ---- TEMPO
    knob ("tempo", {}, 508, functionRow + 4, knobSize).setBody (OmegaLookAndFeel::Body::skirted);
    knob ("swing", {}, 572, functionRow + 4, knobSize).setBody (OmegaLookAndFeel::Body::skirted);
    printLabel ("TEMPO", 508, 92, 10.5f);
    printLabel ("SWING", 572, 92, 10.5f);
    key (508, editRow, smallKey, "TAP", "TAP: click three times or more in time to set the tempo").onDown = [this] (bool) { tapTempo(); };
    onOff ("click", 572, editRow, "CLICK", "the metronome, on each beat; its level is the last slider");
}

void LmDrumEditor::addProgramming()
{
    const auto at = [] (int i) { return programX + i * programPitch; };
    lengthKey = &key (at (0), programRow, smallKey, "LENGTH", "LENGTH: press it, then the pad to end the pattern on");
    lengthKey->onDown = [this] (bool) { const bool was = lengthArmed; disarm(); lengthArmed = ! was; refresh(); };
    scaleKey = &key (at (1), programRow, smallKey, "SCALE", {});
    scaleKey->setHint ([this]
    {
        return "SCALE:  " + juce::String (scales[scaleIndex (processor.sequencer().pattern (processor.selectedPattern()).stepsPerQuarter)].name)
             + "  |  how long this pattern's steps are; T is triplets. Click or scroll for the next";
    }, &status);
    scaleKey->onDown = [this] (bool back) { changeScale (back ? -1 : 1); };
    scaleKey->onWheel = [this] (int by) { changeScale (by); };

    auto& bank = key (at (2), programRow, smallKey, "BANK", "BANK: patterns A-1 to A-16 (dark) or B-1 to B-16 (lit)");
    bank.onDown = [this] (bool) { disarm(); setChoice ("pattern", (processor.selectedPattern() + 16) % DrumSequencer::numPatterns); refresh(); };
    watch ("pattern", [&bank] (float v) { bank.setLit (v > 15.5f); });
    followKey = &key (at (3), programRow, smallKey, "FOLLOW", "FOLLOW: the pads and the screen turn their page with the playing step");
    followKey->onDown = [this] (bool) { following = ! following; refresh(); };

    key (at (0), pageRow, smallKey, "<<", "<<: the sixteen steps before these").onDown = [this] (bool) { turnPage (-1); };
    key (at (3), pageRow, smallKey, ">>", ">>: the next sixteen steps").onDown = [this] (bool) { turnPage (1); };
    muteKey = &key (at (1), pageRow, smallKey, "MUTE", "MUTE: the keys over the sliders silence drums. Press again to choose drums with them");
    muteKey->onDown = [this] (bool) { useVoiceKeysFor (VoiceKeys::mute); };
    muteKey->setLitColour (colour::muteLit);
    soloKey = &key (at (2), pageRow, smallKey, "SOLO", "SOLO: the keys over the sliders let only the drums you pick be heard. Press again to choose drums with them");
    soloKey->onDown = [this] (bool) { useVoiceKeysFor (VoiceKeys::solo); };
    soloKey->setLitColour (colour::soloLit);

    // ---- REC, STOP and PLAY, their signs on the panel above them
    auto& rec = key (78, transportRow, transportKey, {}, {});
    rec.setLitColour (loudLight);
    rec.setHint ([this] { return juce::String ("REC:  ") + (choiceOf ("record") != 0 ? "On" : "Off") + "  |  drums played on the pads or by MIDI go into the pattern while it plays"; }, &status);
    rec.onDown = [this] (bool) { setChoice ("record", choiceOf ("record") == 0 ? 1 : 0); };
    watch ("record", [&rec] (float v) { rec.setLit (v > 0.5f); });
    auto& stop = key (138, transportRow, transportKey, {}, "STOP: with HOST SYNC on, the pattern rests though the DAW goes on");
    stop.onDown = [this] (bool) { setChoice ("run", 0); setChoice ("record", 0); };
    auto& play = key (198, transportRow, transportKey, {}, "PLAY: with HOST SYNC on, the pattern plays while the DAW does");
    play.setLitColour (playLight);
    play.onDown = [this] (bool) { setChoice ("run", 1); };
    watch ("run", [&play] (float v) { play.setLit (v > 0.5f); });

    auto made = std::make_unique<Screen> (status);
    auto* screen = made.get();
    screen->onVoice = [this] (int v) { setChoice ("voice", v); refresh(); };
    screen->onStep = [this] (int v, int step, bool soft)
    {
        const int pattern = processor.selectedPattern();
        const auto wanted = soft ? Loudness::soft : Loudness::loud;
        setChoice ("voice", v);
        setStep (processor.sequencer(), pattern, v, step, stepOf (processor.sequencer().pattern (pattern), v, step) == wanted ? Loudness::off : wanted);
        processor.patternChanged();
        refresh();
    };
    addCustom (std::move (made), juce::Rectangle<int> (Screen::width, Screen::height).withCentre ({ 425, 343 }));
    refreshScreen = [this, screen]
    {
        const int now = processor.selectedPattern();
        Screen::Shown s;
        s.pattern = processor.sequencer().pattern (now);
        s.title = processor.patternTitle (now);
        s.right = juce::String (scales[scaleIndex (s.pattern.stepsPerQuarter)].name) + "    STEPS " + juce::String (page * padsPerPage + 1) + "-"
                + juce::String (juce::jmin ((page + 1) * padsPerPage, juce::jmax (s.pattern.length, page * padsPerPage + 1))) + " OF " + juce::String (s.pattern.length);
        s.page = page;
        s.voice = voice();
        s.playing = processor.playingPattern() == now ? processor.playingStep() : -1;
        screen->show (s);
    };
}

void LmDrumEditor::addPads()
{
    for (int i = 0; i < 16; ++i)
    {
        const int x = padX + i % 8 * padPitch, y = padRow + i / 8 * padRowPitch;
        auto& pad = key (x, y, padKey, {}, {});
        pads[(size_t) i] = &pad;
        pad.onDown = [this, i] (bool secondary) { padPressed (i, secondary); };
        pad.setHint ([this, i]() -> juce::String
        {
            const auto n = juce::String (page * padsPerPage + i + 1);
            if (lengthArmed) return "LENGTH: end the pattern on step " + n;
            if (choiceOf ("mode") == playPads) return juce::String (voiceNames[padVoices[i]]).toUpperCase() + ": click to play it, right-click for softly";
            const int pattern = processor.selectedPattern() / 16 * 16 + i;
            if (choiceOf ("mode") == choosePattern) return "PATTERN " + processor.patternTitle (pattern) + ": click to play it";
            return "STEP " + n + ": click for a loud " + juce::String (voiceNames[voice()]).toLowerCase() + ", right-click for a soft one, again to take it off";
        }, &status);
        printColoured (juce::String (i + 1), x - 17, y - padKey / 2 - 9, 10.5f, tan);
        printLabel (juce::String (voiceNames[padVoices[i]]).toUpperCase(), x, y + padKey / 2 + 9, 10.5f);
    }
    auto made = std::make_unique<PadLights> ([this] (int pad) { return padLight (pad); });
    auto* lights = made.get();
    addCustom (std::move (made), { 40, 440, 570, 110 });
    refreshPadLights = [lights] { lights->refresh(); };
}

void LmDrumEditor::addSound()
{
    const auto small = [this] (const char* id, const char* name, int x, int y)
    {
        knob (id, {}, x, y, knobSize).setBody (OmegaLookAndFeel::Body::skirted);
        printLabel (name, x, y - 34, 10.5f);
    };
    printColoured ("WAVE DESIGNER", soundX + 56, 82, 11.0f, tan);
    small ("waveAttack", "ATTACK", soundX, soundRow);
    sendKey = &key (soundX + 56, soundRow + 4, smallKey, "SEND", "SEND: the keys over the sliders send drums through the wave designer and the filter. Press again to choose drums with them");
    sendKey->onDown = [this] (bool) { useVoiceKeysFor (VoiceKeys::send); };
    sendKey->setLitColour (sendLight);
    lamp (soundX + 82, soundRow - 19, loudLight, [this] { return processor.isSending(); }, 8);
    small ("waveSustain", "SUSTAIN", soundX + 112, soundRow);

    printColoured ("FILTER", soundX + 262, 82, 11.0f, tan);
    small ("cutoff", "CUTOFF", soundX + 180, soundRow);
    auto& high = key (soundX + 236, soundRow + 4, smallKey, "HPF", {});
    high.setHint ([this] { return "HPF:  " + parameter ("filterType")->getCurrentValueAsText() + "  |  dark, the filter takes off the top; lit, the bottom"; }, &status);
    high.onDown = [this] (bool) { setChoice ("filterType", 1 - choiceOf ("filterType")); };
    watch ("filterType", [&high] (float v) { high.setLit (v > 0.5f); });
    auto& on = key (soundX + 288, soundRow + 4, smallKey, "ON", {});
    on.setHint ([this] { return juce::String ("FILTER:  ") + (choiceOf ("filterOn") != 0 ? "On" : "Off") + "  |  for the drums sent to it with SEND"; }, &status);
    on.onDown = [this] (bool) { setChoice ("filterOn", 1 - choiceOf ("filterOn")); };
    watch ("filterOn", [&on] (float v) { on.setLit (v > 0.5f); });
    small ("resonance", "RESONANCE", soundX + 344, soundRow);

    small ("volume", "VOLUME", soundX + 452, soundRow);

    static constexpr struct { const char *id, *name; } tunes[] = { { "snareTune", "SNARE" }, { "hiTomTune", "HI TOM" }, { "midTomTune", "MID TOM" },
        { "loTomTune", "LO TOM" }, { "hiCongaTune", "HI CONGA" }, { "loCongaTune", "LO CONGA" }, { "hatDecay", "HAT DECAY" }, { "drumClock", "ALL OTHERS" } };
    for (int i = 0; i < 8; ++i)
        small (tunes[i].id, tunes[i].name, tuneX + i * tunePitch - (i > 0 ? 2 : 0), tuneRow + 6);
}

void LmDrumEditor::addMixer()
{
    static constexpr const char* names[numChannels] = { "BASS", "SNARE", "SIDE", "HI-HAT", "HI", "MID", "LO", "RIDE", "CRASH", "CABASA", "TAMB", "HI", "LO", "COWB", "CLAPS" };
    for (int c = 0; c < numChannels; ++c)
    {
        const int x = mixX + c * mixPitch;
        const juce::String id (channelNames[c].id);
        slimFader (id + "Pan", x, panRow, panTravel).setUpsideDown(); // left at the top, as on the machine
        slimFader (id + "Level", x, levelRow, levelTravel);
        auto& k = key (x, voiceRow, 24, {}, {});
        k.setHint ([this, c, id]() -> juce::String
        {
            const auto name = juce::String (channelNames[c].name).toUpperCase();
            const auto state = [&] (const char* what, const char* click) { return name + " " + juce::String (what).toUpperCase() + ":  " + (choiceOf (id + what) != 0 ? "On" : "Off") + "  |  " + click; };
            if (eraseArmed) return "ERASE: take " + name + " out of this pattern";
            if (voiceKeysDo == VoiceKeys::mute) return state ("Mute", "click to silence it");
            if (voiceKeysDo == VoiceKeys::solo) return state ("Solo", "click to hear only the drums picked");
            if (voiceKeysDo == VoiceKeys::send) return state ("Send", "click to send it through the wave designer and filter");
            return name + (c == hiHatOut ? ": click to work on the closed one, again for the open one" : ": click to work on it")
                 + (choiceOf (id + "Mute") != 0 ? "  |  muted (red)" : "");
        }, &status);
        k.onDown = [this, c] (bool) { voiceKeyPressed (c); };
        voiceKeys[(size_t) c] = &k;
        printLabel (names[c], x, voiceRow + 22, 9.5f);
    }
    const int clickX = mixX + numChannels * mixPitch;
    slimFader ("clickLevel", clickX, levelRow, levelTravel);
    printLabel ("CLICK", clickX, voiceRow + 22, 9.5f);

    printLabel ("L", 630, panRow - 18, 10.0f);
    printLabel ("R", 630, panRow + 18, 10.0f);
    printColoured ("TOMS", mixX + 5 * mixPitch, voiceRow + 35, 10.0f, tan);
    printColoured ("CONGAS", (int) (mixX + 11.5 * mixPitch), voiceRow + 35, 10.0f, tan);
    printColoured ("PAN", 900, 262, 11.0f, tan);
    printColoured ("LEVEL", 900, 594, 11.0f, tan);
}

void LmDrumEditor::addJacks()
{
    static const auto bay = LmDrumEngine::makePatchBay();
    constexpr double left = 1220, across = 57, top = 112, down = 66;
    const auto place = [&] (const char* id, bool output, int column, int row)
    {
        patchBay (bay, { { id, output, left + column * across, top + row * down, true } }, false);
    };
    for (int v = 0; v < numVoices; ++v)
        place (bay.input (v).id.c_str(), false, v / 8, v % 8);
    for (int c = 0; c < numChannels; ++c)
        place (channelNames[c].id, true, 3 + c / 8, c % 8);
    place ("snareCv", false, 2, 0);
    place ("tomCv", false, 2, 1);
    place ("filterCv", false, 2, 2);
    place ("sync", false, 2, 3);
    place ("clock", true, 2, 5);
    place ("mixLeft", true, 2, 6);
    place ("mixRight", true, 2, 7);
    printColoured ("TRIGGER IN", (int) (left + 0.5 * across), 66, 11.0f, tan);
    printColoured ("VOICE OUT", (int) (left + 3.5 * across), 66, 11.0f, tan);
}

// ---- What the keys do

void LmDrumEditor::disarm() { eraseArmed = lengthArmed = false; }

void LmDrumEditor::useVoiceKeysFor (VoiceKeys use)
{
    disarm();
    voiceKeysDo = voiceKeysDo == use ? VoiceKeys::choose : use;
    refresh();
}

void LmDrumEditor::turnPage (int by)
{
    disarm();
    following = false;
    page = (page + by + numPages) % numPages;
    refresh();
}

void LmDrumEditor::changeScale (int by)
{
    const int now = processor.selectedPattern(), count = (int) std::size (scales);
    auto p = processor.sequencer().pattern (now);
    p.stepsPerQuarter = scales[(scaleIndex (p.stepsPerQuarter) + by + count) % count].stepsPerQuarter;
    processor.setPattern (now, p);
    refresh();
}

void LmDrumEditor::tapTempo()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    if (! taps.empty() && now - taps.back() > 3000.0) // slower than 20 a minute: a new start
        taps.clear();
    taps.push_back (now);
    if (taps.size() > 8)
        taps.erase (taps.begin());
    if (taps.size() < 3)
        return;
    const double bpm = 60000.0 * (double) (taps.size() - 1) / (taps.back() - taps.front());
    auto* p = parameter ("tempo");
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (20.0, 240.0, bpm)));
    p->endChangeGesture();
    status.show ("TEMPO:  " + p->getCurrentValueAsText());
}

void LmDrumEditor::voiceKeyPressed (int c)
{
    const juce::String id (channelNames[c].id);
    const auto flip = [&] (const char* what) { setChoice (id + what, 1 - choiceOf (id + what)); };
    if (eraseArmed)
    {
        const int now = processor.selectedPattern();
        auto p = processor.sequencer().pattern (now);
        for (int v = 0; v < numVoices; ++v)
            if (channelOf (v) == c)
                p.hits[(size_t) v] = p.soft[(size_t) v] = 0;
        processor.setPattern (now, p);
    }
    else if (voiceKeysDo == VoiceKeys::mute) flip ("Mute");
    else if (voiceKeysDo == VoiceKeys::solo) flip ("Solo");
    else if (voiceKeysDo == VoiceKeys::send) flip ("Send");
    else
        setChoice ("voice", c == hiHatOut ? (voice() == closedHat ? openHat : closedHat) : c < hiHatOut ? c : c + 1);
    disarm();
    refresh();
}

void LmDrumEditor::padPressed (int pad, bool secondary)
{
    const int now = processor.selectedPattern(), step = page * padsPerPage + pad;
    auto& patterns = processor.sequencer();
    if (lengthArmed)
    {
        auto p = patterns.pattern (now);
        p.length = step + 1;
        processor.setPattern (now, p);
    }
    else if (choiceOf ("mode") == playPads)
    {
        processor.hitPad (padVoices[pad], secondary);
        setChoice ("voice", padVoices[pad]);
    }
    else if (choiceOf ("mode") == choosePattern)
        setChoice ("pattern", now / 16 * 16 + pad);
    else if (step < patterns.lengthOf (now))
    {
        const auto wanted = secondary ? Loudness::soft : Loudness::loud;
        setStep (patterns, now, voice(), step, stepOf (patterns.pattern (now), voice(), step) == wanted ? Loudness::off : wanted);
        processor.patternChanged();
    }
    disarm();
    refresh();
}

int LmDrumEditor::padLight (int pad) const
{
    const int now = processor.selectedPattern(), playing = processor.playingStep(), step = page * padsPerPage + pad;
    const auto p = processor.sequencer().pattern (now);
    if (lengthArmed)
        return step == p.length - 1 ? PadLights::loud : PadLights::dark;
    switch (choiceOf ("mode"))
    {
        case playPads:
            return padVoices[pad] == voice() ? PadLights::loud : PadLights::dark;
        case choosePattern:
            if (playing >= 0 && processor.playingPattern() == now / 16 * 16 + pad)
                return PadLights::playing;
            return now % 16 == pad ? PadLights::loud : PadLights::dark;
        default:
            if (playing == step && processor.playingPattern() == now)
                return PadLights::playing;
            if (step >= p.length)
                return PadLights::dark;
            const auto what = stepOf (p, voice(), step);
            return what == Loudness::loud ? PadLights::loud : what == Loudness::soft ? PadLights::soft : PadLights::dark;
    }
}

void LmDrumEditor::refresh()
{
    const int now = processor.selectedPattern(), playing = processor.playingStep();
    if (following && ! lengthArmed)
        page = playing >= 0 && processor.playingPattern() == now ? playing / padsPerPage : juce::jmin (page, (processor.sequencer().lengthOf (now) - 1) / padsPerPage);

    eraseKey->setLit (eraseArmed);
    lengthKey->setLit (lengthArmed);
    pasteKey->setLit (clipboard().has_value());
    followKey->setLit (following);
    fillKey->setLit (processor.isFilling());
    muteKey->setLit (voiceKeysDo == VoiceKeys::mute);
    soloKey->setLit (voiceKeysDo == VoiceKeys::solo);
    sendKey->setLit (voiceKeysDo == VoiceKeys::send);
    for (int c = 0; c < numChannels; ++c)
    {
        auto& k = *voiceKeys[(size_t) c];
        const juce::String id (channelNames[c].id);
        const auto on = [&] (const char* what) { return choiceOf (id + what) != 0; };
        const bool muted = on ("Mute");
        switch (voiceKeysDo)
        {
            case VoiceKeys::mute: k.setLitColour (colour::muteLit); k.setLit (muted); break;
            case VoiceKeys::solo: k.setLitColour (colour::soloLit); k.setLit (on ("Solo")); break;
            case VoiceKeys::send: k.setLitColour (sendLight); k.setLit (on ("Send")); break;
            case VoiceKeys::choose:
                const bool chosen = channelOf (voice()) == c;
                k.setLitColour (chosen ? colour::accent : colour::muteLit);
                k.setLit (chosen || muted);
                break;
        }
    }
    refreshScreen();
    refreshPadLights();
}
} // namespace omega::lmdrum
