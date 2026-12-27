#include "UI/LmDrumEditor.h"
#include "Plugin/LmDrumProcessor.h"
#include "UI/LmDrumPrint.h"
#include "UI/LmDrumScreen.h"

#include <optional>

namespace omega::lmdrum
{
using namespace omega::ui;
using print::spot;
using Look = LedButton::Look;

namespace
{
constexpr int padsPerPage = 16;
constexpr int padHeight = 58, smallHeight = 27, miniHeight = 27, knobSize = 31; // a knob's foot fills 0.93 x 0.61 of its size either side
const juce::Colour whiteLight { 0xfffafcff }, loudLight { 0xffff6e1c }, softLight { 0xff9a4414 }, playLight { 0xffffffff }, recordLight { 0xffff3a40 };

struct Scale { int stepsPerQuarter; const char* name; };
constexpr Scale scales[] = { { 2, "1/8" }, { 3, "1/8 T" }, { 4, "1/16" }, { 6, "1/16 T" }, { 8, "1/32" } };

int scaleIndex (int stepsPerQuarter)
{
    for (int i = 0; i < (int) std::size (scales); ++i)
        if (scales[i].stepsPerQuarter == stepsPerQuarter)
            return i;
    return 2;
}

// Each pad's sound in PADS mode, as printed round it: 1, 2 and 3 are softer to louder. PERCUSSION, the last, changes the upper row.
struct PadSound { Voice voice; LmDrumProcessor::Strength strength; };
constexpr auto faint = LmDrumProcessor::faint, soft = LmDrumProcessor::soft, loud = LmDrumProcessor::loud;
constexpr int percussionPad = 15;
constexpr PadSound drumPads[percussionPad] = { { closedHat, soft }, { closedHat, loud }, { openHat, loud }, { hiTom, loud }, { midTom, loud }, { loTom, loud }, { ride, soft }, { ride, loud },
                                               { sidestick, loud }, { snare, faint }, { snare, soft }, { snare, loud }, { bass, soft }, { bass, loud }, { crash, loud } };
constexpr PadSound percussionPads[8] = { { cabasa, soft }, { cabasa, loud }, { tambourine, soft }, { tambourine, loud }, { hiConga, loud }, { loConga, loud }, { cowbell, loud }, { claps, loud } };
constexpr PadSound padSound (int pad, bool percussion) { return percussion && pad < 8 ? percussionPads[pad] : drumPads[pad]; }

// COPY works between any two of these open in one program.
std::optional<DrumPattern>& clipboard()
{
    static std::optional<DrumPattern> copied;
    return copied;
}

std::function<juce::String()> fixed (const char* text) { return [text] { return juce::String (text); }; }

// A setting's knob: the drum's own where it has one, else the clock every other drum shares.
const char* tuneIdOf (int voice)
{
    switch (voice)
    {
        case snare: case sidestick: return "snareTune";
        case hiTom:   return "hiTomTune";
        case midTom:  return "midTomTune";
        case loTom:   return "loTomTune";
        case hiConga: return "hiCongaTune";
        case loConga: return "loCongaTune";
        default:      return "drumClock";
    }
}
} // namespace

LmDrumEditor::LmDrumEditor (LmDrumProcessor& p) : PanelEditor (p), processor (p)
{
    dice = (std::uint32_t) juce::Random::getSystemRandom().nextInt() | 1u;
    setInk (print::orange, print::panel, print::orange);
    setFace ("lmdrum");
    hideTitle();
    const auto& product = p.getProductInfo();
    paintExtras ([title = juce::String (product.panelTitle), subtitle = juce::String (product.panelLine1)] (juce::Graphics& g) { print::paint (g, title, subtitle); });
    addFunctions();
    addProgramming();
    addPads();
    addSound();
    addMixer();
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

int LmDrumEditor::voice() const { return choiceOf ("voice"); }

LedButton& LmDrumEditor::key (float px, float py, Look look, const juce::String& name, std::function<juce::String()> hint)
{
    const auto c = spot (px, py);
    const int height = look == Look::framedSmall ? smallHeight : look == Look::framedMini ? miniHeight : padHeight;
    auto& k = led (name, c.x, c.y, look, whiteLight, height);
    k.setRestColour (colour::frameGrey);
    k.setHint (std::move (hint), &status);
    return k;
}

LedButton& LmDrumEditor::smallKey (float px, float py, const juce::String& name, std::function<juce::String()> hint)
{
    return key (px, py, Look::framedSmall, name, std::move (hint));
}

PanelKnob& LmDrumEditor::round (const char* id, float px, float py)
{
    constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
    const auto c = spot (px, py);
    auto& k = knob (id, {}, c.x, c.y, knobSize);
    k.setBody (OmegaLookAndFeel::Body::ringed);
    k.setTravel (210.0f * degree, 510.0f * degree); // from the first printed mark to the last
    return k;
}

void LmDrumEditor::addFunctions()
{
    constexpr float row = 231.0f, editRow = 347.0f;
    const float columns[] = { 118, 217, 316, 415, 516, 615, 715, 814 };

    smallKey (columns[0], row, {}, fixed ("MIDI: a MIDI clock is followed whenever one arrives, so this has nothing to switch"));
    auto& usb = smallKey (columns[1], row, {}, [this]
    {
        return juce::String ("USB:  ") + (choiceOf ("hostSync") != 0 ? "On" : "Off") + "  |  lit, it plays with the DAW, at its tempo; dark, at its own TEMPO";
    });
    usb.onDown = [this] (bool) { setChoice ("hostSync", 1 - choiceOf ("hostSync")); };
    watch ("hostSync", [&usb] (float v) { usb.setLit (v > 0.5f); });
    smallKey (columns[2], row, {}, fixed ("SYNC: for the sync socket at the back of the original, which is not here"));

    smallKey (columns[3], row, {}, fixed ("RAND: new steps for the chosen drum in this pattern. Right-click: for every drum")).onDown = [this] (bool all)
    {
        arm (Armed::nothing);
        for (int v = 0; v < numVoices; ++v)
            if (all || v == voice())
                randomiseVoice (processor.sequencer(), processor.selectedPattern(), v, dice);
        processor.patternChanged();
        refresh();
    };

    const auto repeat = [this] (const char* id, float px, const char* name, const char* what)
    {
        auto& k = smallKey (px, row, {}, [this, id, name, what] { return juce::String (name) + ":  " + parameter (id)->getCurrentValueAsText() + "  |  " + what; });
        const auto step = [this, id] (int by) { setChoice (id, (choiceOf (id) + by + 5) % 5); };
        k.onDown = [step] (bool back) { step (back ? -1 : 1); };
        k.onWheel = step;
        watch (id, [this, id, &k] (float v)
        {
            k.setLit (v > 0.5f);
            k.setName (v > 0.5f ? parameter (id)->getCurrentValueAsText() : juce::String::charToString (0x2014)); // a dash, as printed on the key
        });
    };
    repeat ("stepRepeat", columns[4], "STEP REPEAT", "while TRIGGER is held, this many steps go round and round. Click or scroll to change");
    repeat ("noteRepeat", columns[5], "NOTE REPEAT", "while TRIGGER is held, the chosen drum plays this many times a step. Click or scroll to change");

    const auto fillAt = spot (columns[6], row), triggerAt = spot (columns[7], row);
    fillKey = &press ("btnFill", {}, fillAt.x, fillAt.y, Look::framedSmall, whiteLight, smallHeight);
    fillKey->setRestColour (colour::frameGrey);
    fillKey->setHint ("AUTO FILL: a drum fill from here to the end of the bar, while a pattern plays", &status);
    auto& trigger = hold ("trigger", {}, triggerAt.x, triggerAt.y, Look::framedSmall, loudLight, smallHeight);
    trigger.setRestColour (colour::frameGrey);
    trigger.setHint ("TRIGGER: hold for the step and note repeats; with both off it plays the chosen drum", &status);

    // ---- EDIT and MODE
    smallKey (columns[0], editRow, "SAVE", fixed ("SAVE: keep the sound and all 32 patterns as a preset. A project keeps them by itself")).onDown = [this] (bool) { savePreset(); };
    copyKey = &smallKey (columns[1], editRow, "COPY", [this]
    {
        return armed == Armed::copy ? juce::String ("COPY: now press the pad of the pattern to put it in, or BANK first for the other sixteen")
                                    : juce::String ("COPY: remember this pattern, then press a pad to put it there. Right-click: put the last one copied here");
    });
    copyKey->onDown = [this] (bool pasteHere)
    {
        const bool was = armed == Armed::copy;
        arm (Armed::nothing);
        const int now = processor.selectedPattern();
        if (pasteHere)
        {
            if (clipboard())
                processor.setPattern (now, *clipboard());
        }
        else if (! was)
        {
            clipboard() = processor.sequencer().pattern (now);
            arm (Armed::copy);
        }
        refresh();
    };
    eraseKey = &smallKey (columns[2], editRow, "ERASE", fixed ("ERASE: press twice to empty this pattern. Or press it and then a VOICE SELECT key to erase that drum"));
    eraseKey->onDown = [this] (bool)
    {
        if (armed != Armed::erase)
            return arm (Armed::erase);
        auto p = processor.sequencer().pattern (processor.selectedPattern());
        p.hits.fill (0);
        p.soft.fill (0);
        processor.setPattern (processor.selectedPattern(), p);
        arm (Armed::nothing);
    };
    smallKey (columns[3], editRow, "DUMP", fixed ("DUMP: for sending samples and patterns out of the original by MIDI. It does nothing here"));

    smallKey (columns[4], editRow, "SONG", fixed ("SONG: patterns in a row. Not here yet"));
    static constexpr struct { const char *name, *hint; } modes[] = {
        { "PATT", "PATT: a pad chooses a pattern, from the next time round" },
        { "STEP", "STEP: a pad puts the chosen drum on a step. Click for a loud hit, right-click for a soft one" },
        { "PADS", "PADS: a pad plays the drum printed by it, and writes it in the pattern while recording" } };
    for (int m = 0; m < 3; ++m)
    {
        auto& k = smallKey (columns[5 + m], editRow, modes[m].name, fixed (modes[m].hint));
        k.onDown = [this, m] (bool) { arm (Armed::nothing); setChoice ("mode", m); refresh(); };
        watch ("mode", [&k, m] (float v) { k.setLit (juce::roundToInt (v) == m); });
    }

    // ---- TEMPO
    round ("tempo", 955, 253).setBody (OmegaLookAndFeel::Body::endless);
    smallKey (955, editRow, "TAP", fixed ("TAP: click three times or more in time to set the tempo")).onDown = [this] (bool) { tapTempo(); };
}

void LmDrumEditor::addProgramming()
{
    constexpr float top = 451.0f, second = 530.0f, bottom = 660.0f, transport = 636.0f;
    lengthKey = &smallKey (118, top, "LENGTH", fixed ("LENGTH: press it, then the pad to end the pattern on. << and >> reach longer ones, up to 64 steps"));
    lengthKey->onDown = [this] (bool) { arm (armed == Armed::length ? Armed::nothing : Armed::length); };
    soundKey = &smallKey (203, top, "SAMP", fixed ("SAMP: the chosen drum's settings on the screen. Press again for the steps"));
    soundKey->onDown = [this] (bool) { openPage (shownPage == Page::sound ? Page::steps : Page::sound); };
    auto& bank = smallKey (287, top, "BANK", fixed ("BANK: patterns A-1 to A-16 (dark) or B-1 to B-16 (lit)"));
    bank.onDown = [this] (bool)
    {
        const auto was = armed; // COPY can put a pattern in the other bank
        choosePatternNumber (processor.selectedPattern() + 16);
        arm (was == Armed::copy ? was : Armed::nothing);
    };
    watch ("pattern", [&bank] (float v) { bank.setLit (v > 15.5f); });
    auto& quantise = smallKey (372, top, "QUAN", [this]
    {
        return "QUAN:  " + juce::String (scales[scaleIndex (processor.sequencer().pattern (processor.selectedPattern()).stepsPerQuarter)].name)
             + "  |  how long this pattern's steps are; T is triplets. Click or scroll for the next";
    });
    quantise.onDown = [this] (bool back) { changeScale (back ? -1 : 1); };
    quantise.onWheel = [this] (int by) { changeScale (by); };

    // Two small triangles, drawn as the key's sign.
    const auto twice = [] (float way)
    {
        return [way] (juce::Graphics& g, juce::Point<float> c)
        {
            juce::Path p;
            for (const float dx : { -3.6f, 3.6f })
                p.addTriangle (c.translated (dx - way * 3.2f, -4.0f), c.translated (dx + way * 3.6f, 0.0f), c.translated (dx - way * 3.2f, 4.0f));
            g.fillPath (p);
        };
    };
    auto& back = smallKey (118, second, {}, fixed ("<<: the sixteen steps before these"));
    back.onDown = [this] (bool) { turnPage (-1); };
    back.drawSign = twice (-1.0f);
    auto& forward = smallKey (372, second, {}, fixed (">>: the next sixteen steps"));
    forward.onDown = [this] (bool) { turnPage (1); };
    forward.drawSign = twice (1.0f);
    muteKey = &smallKey (203, second, "MUTE", fixed ("MUTE: the VOICE SELECT keys silence drums. Press again to choose drums with them"));
    muteKey->onDown = [this] (bool) { useVoiceKeysFor (VoiceKeys::mute); };
    muteKey->setLitColour (colour::muteLit);
    soloKey = &smallKey (287, second, "SOLO", fixed ("SOLO: the VOICE SELECT keys let only the drums you pick be heard. Press again to choose drums with them"));
    soloKey->onDown = [this] (bool) { useVoiceKeysFor (VoiceKeys::solo); };
    soloKey->setLitColour (colour::soloLit);

    // ---- Record, stop and play
    auto& rec = key (print::padX (0), transport, Look::framedSquare, {}, [this]
    {
        return juce::String ("RECORD:  ") + (choiceOf ("record") != 0 ? "On" : "Off") + "  |  drums played on the pads or by MIDI go into the pattern while it plays";
    });
    rec.setLitColour (recordLight);
    rec.drawSign = [] (juce::Graphics& g, juce::Point<float> c)
    {
        g.setColour (juce::Colour (0xffff6a68));
        g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (c));
    };
    rec.onDown = [this] (bool) { setChoice ("record", 1 - choiceOf ("record")); };
    watch ("record", [&rec] (float v) { rec.setLit (v > 0.5f); });

    auto& stop = key (print::padX (1), transport, Look::framedSquare, {}, fixed ("STOP: in a DAW the pattern rests though the DAW goes on"));
    stop.drawSign = [] (juce::Graphics& g, juce::Point<float> c) { g.fillRect (juce::Rectangle<float> (14.0f, 14.0f).withCentre (c)); };
    stop.onDown = [this] (bool) { processor.stopSequencer(); setChoice ("record", 0); };
    auto& play = key (print::padX (2), transport, Look::framedSquare, {}, fixed ("PAUSE / PLAY: in a DAW the pattern plays while the DAW does, and this stops it or brings it back in time. Without one, it starts and stops it"));
    play.drawSign = [] (juce::Graphics& g, juce::Point<float> c)
    {
        for (const float dx : { -18.0f, -10.5f })
            g.fillRect (juce::Rectangle<float> (4.2f, 14.0f).withCentre (c.translated (dx, 0.0f)));
        g.drawLine ({ c.translated (-4.5f, 7.0f), c.translated (1.5f, -7.0f) }, 2.0f);
        juce::Path p;
        p.addTriangle (c.translated (6.0f, -7.5f), c.translated (20.0f, 0.0f), c.translated (6.0f, 7.5f));
        g.fillPath (p);
    };
    play.onDown = [this] (bool) { processor.toggleRun(); refresh(); };
    playKey = &play;
    stopKey = &stop;

    // ---- The screen, and the keys round it
    auto made = std::make_unique<LmDrumScreen> (status);
    screen = made.get();
    screen->onVoice = [this] (int v) { setChoice ("voice", v); refresh(); };
    screen->onStep = [this] (int v, int step, bool softly)
    {
        const int pattern = processor.selectedPattern();
        const auto wanted = softly ? Loudness::soft : Loudness::loud;
        setChoice ("voice", v);
        cursor = step;
        setStep (processor.sequencer(), pattern, v, step, stepOf (processor.sequencer().pattern (pattern), v, step) == wanted ? Loudness::off : wanted);
        processor.patternChanged();
        refresh();
    };
    screen->onSetting = [this] (int which) { chosenSetting = which; refresh(); showSettingInStatus(); };
    screen->onWheel = [this] (int by) { changeSetting (by); };
    addCustom (std::move (made), juce::Rectangle<int> (LmDrumScreen::width, LmDrumScreen::height).withCentre (spot (579, 497)));

    const auto yesNo = [this] (float px, const char* name, int by)
    {
        smallKey (px, bottom, name, [this, name]
        {
            return juce::String (name) + (shownPage == Page::steps ? ": make the hit at the arrows' step stronger (YES) or weaker, then none (NO)" : ": change the chosen setting");
        }).onDown = [this, by] (bool) { shownPage == Page::steps ? changeStep (by) : changeSetting (by); };
    };
    yesNo (475, "NO -", -1);
    menuKey = &smallKey (578, bottom, "MENU", fixed ("MENU: tempo, swing, step length, click and more on the screen. Press again for the steps"));
    menuKey->onDown = [this] (bool) { openPage (shownPage == Page::menu ? Page::steps : Page::menu); };
    yesNo (682, "YES +", 1);

    // The arrows: a step and a drum, or a setting.
    const auto arrow = [this] (float px, float py, juce::Point<float> way, const char* what, std::function<void()> onSteps, int settingBy)
    {
        auto& k = smallKey (px, py, {}, [this, what] { return shownPage == Page::steps ? juce::String (what) : juce::String ("Another of the settings on the screen"); });
        k.drawSign = [way] (juce::Graphics& g, juce::Point<float> c)
        {
            const juce::Point<float> side (way.y, -way.x);
            juce::Path p;
            p.addTriangle (c + way * 4.0f, c - way * 3.0f + side * 5.0f, c - way * 3.0f - side * 5.0f);
            g.fillPath (p);
        };
        k.onDown = [this, onSteps = std::move (onSteps), settingBy] (bool)
        {
            if (shownPage == Page::steps)
                return onSteps();
            const int count = (int) settingsNow().size();
            chosenSetting = juce::jlimit (0, count - 1, chosenSetting + settingBy);
            refresh();
            showSettingInStatus();
        };
    };
    arrow (870, 470, { 0.0f, -1.0f }, "UP: the drum above on the screen", [this] { setChoice ("voice", (voice() + numVoices - 1) % numVoices); refresh(); }, -5);
    arrow (870, 630, { 0.0f, 1.0f }, "DOWN: the drum below on the screen", [this] { setChoice ("voice", (voice() + 1) % numVoices); refresh(); }, 5);
    arrow (780, 550, { -1.0f, 0.0f }, "LEFT: the step before, which NO and YES change", [this] { moveCursor (-1); }, -1);
    arrow (960, 550, { 1.0f, 0.0f }, "RIGHT: the next step, which NO and YES change", [this] { moveCursor (1); }, 1);

    addCustom (std::make_unique<EndlessKnob> (status, [this]() -> juce::String
    {
        if (shownPage == Page::steps)
            return "WHEEL: choose a pattern. Now " + processor.patternTitle (processor.selectedPattern());
        const auto all = settingsNow();
        const auto& s = all[(size_t) juce::jlimit (0, (int) all.size() - 1, chosenSetting)];
        return "WHEEL: " + s.name + ":  " + s.value();
    }, [this] (int by) { shownPage == Page::steps ? choosePatternNumber (processor.selectedPattern() + by) : changeSetting (by); }),
               juce::Rectangle<int> (35, 35).withCentre (spot (870, 549)));
}

void LmDrumEditor::addPads()
{
    for (int i = 0; i < padsPerPage; ++i)
    {
        auto& pad = key (print::padX (i), print::padY (i), Look::framedPad, juce::String (i + 1), [this, i] { return padHint (i); });
        pads[(size_t) i] = &pad;
        pad.onDown = [this, i] (bool secondary) { padPressed (i, secondary); };
    }
    const auto light = spot (1002, 727);
    lamp (light.x, light.y, loudLight, [this] { return percussion && choiceOf ("mode") == playPads; }, 9).setOblong();
}

void LmDrumEditor::addSound()
{
    constexpr float row = 253.0f, tuneRow = 385.0f;
    round ("waveAttack", 1102, row);
    round ("waveSustain", 1272, row);
    sendKey = &smallKey (1187, row, "SEND", fixed ("SEND: the VOICE SELECT keys send drums through the wave designer and the filter. Press again to choose drums with them"));
    sendKey->onDown = [this] (bool) { useVoiceKeysFor (VoiceKeys::send); };
    const auto signal = spot (1187, 200), recording = spot (1817, 200);
    lamp (signal.x, signal.y, loudLight, [this] { return processor.isSending(); }, 9).setOblong();

    round ("cutoff", 1367, row);
    round ("resonance", 1622, row);
    auto& high = smallKey (1452, row, "HPF", [this] { return "HPF:  " + parameter ("filterType")->getCurrentValueAsText() + "  |  dark, the filter takes off the top; lit, the bottom"; });
    high.onDown = [this] (bool) { setChoice ("filterType", 1 - choiceOf ("filterType")); };
    watch ("filterType", [&high] (float v) { high.setLit (v > 0.5f); });
    auto& on = smallKey (1537, row, "ON", [this] { return juce::String ("FILTER:  ") + (choiceOf ("filterOn") != 0 ? "On" : "Off") + "  |  for the drums sent to it with SEND"; });
    on.onDown = [this] (bool) { setChoice ("filterOn", 1 - choiceOf ("filterOn")); };
    watch ("filterOn", [&on] (float v) { on.setLit (v > 0.5f); });

    auto input = std::make_unique<EndlessKnob> (status, fixed ("INPUT: the level for sampling your own sounds. Not here yet"), nullptr);
    input->setLine (-1.13f); // where the picture has it
    addCustom (std::move (input), juce::Rectangle<int> (35, 35).withCentre (spot (1751, row)));
    lamp (recording.x, recording.y, recordLight, [] { return false; }, 9).setOblong();
    round ("volume", 1882, row);

    static constexpr struct { const char* id; float px; } tunes[] = { { "snareTune", 1102 }, { "hiTomTune", 1233 }, { "midTomTune", 1362 }, { "loTomTune", 1492 },
                                                                      { "hiCongaTune", 1622 }, { "loCongaTune", 1752 }, { "hatDecay", 1882 } };
    for (const auto& t : tunes)
        round (t.id, t.px, tuneRow);
}

void LmDrumEditor::addMixer()
{
    constexpr int panTravel = 50, levelTravel = 115;
    const auto pair = [this] (const juce::String& id, int slider)
    {
        const auto pan = spot (print::sliderX (slider), print::panRow), level = spot (print::sliderX (slider), print::levelRow);
        slimFader (id + "Pan", pan.x, pan.y, panTravel).setUpsideDown(); // left at the top, as printed
        slimFader (id + "Level", level.x, level.y, levelTravel);
    };
    for (int c = 0; c < numChannels; ++c)
    {
        const juce::String id (channelNames[c].id);
        pair (id, c);
        auto& k = key (print::sliderX (c), print::voiceRow, Look::framedMini, {}, [this, c, id]() -> juce::String
        {
            const auto name = juce::String (channelNames[c].name).toUpperCase();
            const auto state = [&] (const char* what, const char* click) { return name + " " + juce::String (what).toUpperCase() + ":  " + (choiceOf (id + what) != 0 ? "On" : "Off") + "  |  " + click; };
            if (armed == Armed::erase) return "ERASE: take " + name + " out of this pattern";
            if (voiceKeysDo == VoiceKeys::mute) return state ("Mute", "click to silence it");
            if (voiceKeysDo == VoiceKeys::solo) return state ("Solo", "click to hear only the drums picked");
            if (voiceKeysDo == VoiceKeys::send) return state ("Send", "click to send it through the wave designer and filter");
            return name + (c == hiHatOut ? ": click to work on the closed one, again for the open one" : ": click to work on it")
                 + (choiceOf (id + "Mute") != 0 ? "  |  muted (red)" : "");
        });
        k.onDown = [this, c] (bool) { voiceKeyPressed (c); };
        voiceKeys[(size_t) c] = &k;
    }
    pair ("click", numChannels); // the metronome: switched on in the MENU
}

// ---- What the keys do

void LmDrumEditor::arm (Armed what)
{
    armed = what;
    refresh();
}

void LmDrumEditor::useVoiceKeysFor (VoiceKeys use)
{
    voiceKeysDo = voiceKeysDo == use ? VoiceKeys::choose : use;
    arm (Armed::nothing);
}

void LmDrumEditor::choosePatternNumber (int which)
{
    setChoice ("pattern", (which + DrumSequencer::numPatterns) % DrumSequencer::numPatterns);
    refresh();
}

void LmDrumEditor::turnPage (int by)
{
    // Setting the length can go past the pattern's end; looking at it cannot.
    const int length = processor.sequencer().lengthOf (processor.selectedPattern());
    const int pages = (armed == Armed::length ? DrumSequencer::maxSteps : length + padsPerPage - 1) / padsPerPage;
    following = false;
    page = (page + by + pages) % pages;
    cursor = page * padsPerPage;
    refresh();
}

void LmDrumEditor::moveCursor (int by)
{
    const int length = processor.sequencer().lengthOf (processor.selectedPattern());
    following = false;
    cursor = (cursor + by + length) % length;
    page = cursor / padsPerPage;
    refresh();
}

void LmDrumEditor::changeStep (int by)
{
    // The page may have turned with the playing step and left the arrows' step behind: show it before changing anything.
    following = false;
    if (page != cursor / padsPerPage)
    {
        page = cursor / padsPerPage;
        return refresh();
    }
    const int pattern = processor.selectedPattern();
    const auto now = stepOf (processor.sequencer().pattern (pattern), voice(), cursor);
    setStep (processor.sequencer(), pattern, voice(), cursor, (Loudness) juce::jlimit (0, 2, (int) now + by));
    processor.patternChanged();
    refresh();
}

void LmDrumEditor::changeScale (int by)
{
    const int now = processor.selectedPattern(), count = (int) std::size (scales);
    auto p = processor.sequencer().pattern (now);
    p.stepsPerQuarter = scales[((scaleIndex (p.stepsPerQuarter) + by) % count + count) % count].stepsPerQuarter;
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
    if (armed == Armed::erase)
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
    arm (Armed::nothing);
}

void LmDrumEditor::padPressed (int pad, bool secondary)
{
    const int now = processor.selectedPattern(), step = page * padsPerPage + pad;
    auto& patterns = processor.sequencer();
    if (armed == Armed::length)
    {
        auto p = patterns.pattern (now);
        p.length = step + 1;
        processor.setPattern (now, p);
    }
    else if (armed == Armed::copy)
    {
        if (clipboard())
            processor.setPattern (now / 16 * 16 + pad, *clipboard());
        choosePatternNumber (now / 16 * 16 + pad);
    }
    else if (choiceOf ("mode") == playPads)
    {
        if (pad == percussionPad)
            percussion = ! percussion;
        else
        {
            const auto s = padSound (pad, percussion);
            processor.hitPad (s.voice, secondary ? soft : s.strength);
            setChoice ("voice", s.voice);
            lastPad = pad;
        }
    }
    else if (choiceOf ("mode") == choosePattern)
        choosePatternNumber (now / 16 * 16 + pad);
    else if (step < patterns.lengthOf (now))
    {
        const auto wanted = secondary ? Loudness::soft : Loudness::loud;
        setStep (patterns, now, voice(), step, stepOf (patterns.pattern (now), voice(), step) == wanted ? Loudness::off : wanted);
        processor.patternChanged();
        cursor = step;
    }
    arm (Armed::nothing);
}

juce::String LmDrumEditor::padHint (int pad) const
{
    const auto step = juce::String (page * padsPerPage + pad + 1);
    const auto pattern = processor.patternTitle (processor.selectedPattern() / 16 * 16 + pad);
    if (armed == Armed::length) return "LENGTH: end the pattern on step " + step;
    if (armed == Armed::copy) return "COPY: put it in " + pattern;
    if (choiceOf ("mode") == choosePattern) return "PATTERN " + pattern + ": click to play it";
    if (choiceOf ("mode") == writeSteps)
        return "STEP " + step + ": click for a loud " + juce::String (voiceNames[voice()]).toLowerCase() + ", right-click for a soft one, again to take it off";
    if (pad == percussionPad)
        return juce::String ("PERCUSSION:  ") + (percussion ? "On" : "Off") + "  |  lit, the upper pads play what is printed over them; dark, what is printed under them";
    const auto s = padSound (pad, percussion);
    return juce::String (voiceNames[s.voice]).toUpperCase() + (s.strength == loud ? "" : s.strength == soft ? ", soft" : ", softest") + ": click to play it, right-click for softly";
}

// Steps, the pattern chosen, or the pad played: orange for loud, darker for soft, white for what is playing now.
void LmDrumEditor::showPad (int pad)
{
    auto& k = *pads[(size_t) pad];
    const int now = processor.selectedPattern(), playing = processor.playingStep(), step = page * padsPerPage + pad;
    const auto light = [&k] (bool on, juce::Colour c = loudLight) { k.setLitColour (c); k.setLit (on); };
    if (armed == Armed::length)
        return light (step == processor.sequencer().lengthOf (now) - 1);
    if (armed == Armed::copy || choiceOf ("mode") == choosePattern)
    {
        const bool isPlaying = playing >= 0 && processor.playingPattern() == now / 16 * 16 + pad;
        return light (isPlaying || now % 16 == pad, isPlaying && now % 16 != pad ? playLight : loudLight);
    }
    if (choiceOf ("mode") == playPads)
        return light (pad == percussionPad ? percussion : pad == lastPad);
    const auto p = processor.sequencer().pattern (now);
    if (step >= p.length)
        return light (false);
    if (playing == step && processor.playingPattern() == now)
        return light (true, playLight);
    const auto what = stepOf (p, voice(), step);
    light (what != Loudness::off, what == Loudness::soft ? softLight : loudLight);
}

// ---- The screen

void LmDrumEditor::openPage (Page p)
{
    shownPage = p;
    chosenSetting = 0;
    refresh();
}

LmDrumEditor::Setting LmDrumEditor::dial (const juce::String& name, const juce::String& id)
{
    auto* p = parameter (id);
    return { name, [p] { return p->getCurrentValueAsText(); }, [p] { return p->getValue(); }, [p] (int by)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + 0.02f * (float) by));
        p->endChangeGesture();
    } };
}

LmDrumEditor::Setting LmDrumEditor::onOff (const juce::String& name, const juce::String& id)
{
    return { name, [this, id] { return juce::String (choiceOf (id) != 0 ? "ON" : "OFF"); }, {}, [this, id] (int by) { setChoice (id, by > 0 ? 1 : 0); } };
}

std::vector<LmDrumEditor::Setting> LmDrumEditor::settingsNow()
{
    if (shownPage == Page::sound)
    {
        const juce::String id (channelNames[channelOf (voice())].id);
        std::vector<Setting> all { dial ("LEV", id + "Level"), dial ("PAN", id + "Pan"), dial ("TUNE", tuneIdOf (voice())) };
        if (voice() == closedHat)
            all.push_back (dial ("DEC", "hatDecay"));
        all.push_back (onOff ("SEND", id + "Send"));
        all.push_back (onOff ("MUTE", id + "Mute"));
        all.push_back (onOff ("SOLO", id + "Solo"));
        return all;
    }
    return { dial ("TEMPO", "tempo"), dial ("SWING", "swing"),
             { "STEP", [this] { return juce::String (scales[scaleIndex (processor.sequencer().pattern (processor.selectedPattern()).stepsPerQuarter)].name); }, {},
               [this] (int by) { changeScale (by); } },
             onOff ("CLICK", "click"),
             { "FOLLOW", [this] { return juce::String (following ? "ON" : "OFF"); }, {}, [this] (int by) { following = by > 0; } },
             dial ("CLOCK", "drumClock") };
}

void LmDrumEditor::changeSetting (int by)
{
    const auto all = settingsNow();
    if (const auto i = (size_t) juce::jlimit (0, (int) all.size() - 1, chosenSetting); true)
        all[i].change (by);
    refresh();
    showSettingInStatus();
}

void LmDrumEditor::showSettingInStatus()
{
    static const std::pair<const char*, const char*> notes[] = {
        { "TUNE", "the bass, hi-hat, cymbals and percussion share one clock, so it changes all of them" }, { "SWING", "holds back every second step; 50 % is straight" },
        { "STEP", "how long this pattern's steps are; T is triplets" }, { "CLICK", "a metronome on each beat; its slider is the last one" },
        { "FOLLOW", "the pads and the screen turn their page with the playing step" }, { "CLOCK", "the speed of every drum that has no TUNE knob: a trimmer inside the original" } };
    const auto all = settingsNow();
    const auto& s = all[(size_t) juce::jlimit (0, (int) all.size() - 1, chosenSetting)];
    juce::String text = s.name + ":  " + s.value();
    for (const auto& [name, note] : notes)
        if (s.name == name && (s.name != "TUNE" || juce::String (tuneIdOf (voice())) == "drumClock"))
            text << "  |  " << note;
    status.show (text);
}

void LmDrumEditor::refreshScreen()
{
    const int now = processor.selectedPattern();
    const auto pattern = processor.sequencer().pattern (now);
    LmDrumScreen::Shown s;
    s.left = processor.patternTitle (now);
    s.right = choiceOf ("hostSync") != 0 ? juce::String ("DAW") : parameter ("tempo")->getCurrentValueAsText();
    if (shownPage != Page::steps)
    {
        const auto all = settingsNow();
        for (const auto& one : all)
            s.settings.push_back ({ one.name, one.value(), one.turned ? one.turned() : -1.0f });
        s.chosen = chosenSetting = juce::jlimit (0, (int) all.size() - 1, chosenSetting);
        s.left = (shownPage == Page::menu ? juce::String ("MENU") : juce::String (voiceNames[voice()]).toUpperCase());
        s.right = all[(size_t) chosenSetting].value();
    }
    else
    {
        s.pattern = pattern;
        s.page = page;
        s.voice = voice();
        s.cursor = cursor;
        s.playing = processor.playingPattern() == now ? processor.playingStep() : -1;
        s.notes = { juce::String (voiceNames[voice()]).toUpperCase(), scales[scaleIndex (pattern.stepsPerQuarter)].name,
                    juce::String (page * padsPerPage + 1) + "-" + juce::String (juce::jmin ((page + 1) * padsPerPage, pattern.length)), "OF " + juce::String (pattern.length) };
    }
    screen->show (s);
}

void LmDrumEditor::refresh()
{
    const int now = processor.selectedPattern(), playing = processor.playingStep(), length = processor.sequencer().lengthOf (now);
    if (armed != Armed::length)
    {
        if (following && playing >= 0 && processor.playingPattern() == now)
            page = playing / padsPerPage;
        page = juce::jmin (page, (length - 1) / padsPerPage);
    }
    cursor = juce::jmin (cursor, length - 1);

    copyKey->setLit (armed == Armed::copy);
    eraseKey->setLit (armed == Armed::erase);
    lengthKey->setLit (armed == Armed::length);
    playKey->setLit (processor.runIsOn());
    stopKey->setLit (! processor.runIsOn());
    fillKey->setLit (processor.isFilling());
    muteKey->setLit (voiceKeysDo == VoiceKeys::mute);
    soloKey->setLit (voiceKeysDo == VoiceKeys::solo);
    sendKey->setLit (voiceKeysDo == VoiceKeys::send);
    menuKey->setLit (shownPage == Page::menu);
    soundKey->setLit (shownPage == Page::sound);
    for (int c = 0; c < numChannels; ++c)
    {
        auto& k = *voiceKeys[(size_t) c];
        const juce::String id (channelNames[c].id);
        const auto on = [&] (const char* what) { return choiceOf (id + what) != 0; };
        const bool choosing = voiceKeysDo == VoiceKeys::choose, muted = on ("Mute");
        k.setLitColour (voiceKeysDo == VoiceKeys::mute || (choosing && muted) ? colour::muteLit : voiceKeysDo == VoiceKeys::solo ? colour::soloLit
                        : voiceKeysDo == VoiceKeys::send ? loudLight : whiteLight);
        k.setLit (voiceKeysDo == VoiceKeys::mute ? muted : voiceKeysDo == VoiceKeys::solo ? on ("Solo") : voiceKeysDo == VoiceKeys::send ? on ("Send")
                  : channelOf (voice()) == c || muted);
    }
    for (int i = 0; i < padsPerPage; ++i)
        showPad (i);
    refreshScreen();
}
} // namespace omega::lmdrum
