#include "UI/DrumPanel.h"

namespace omega::ui
{
using Look = LedButton::Look;

namespace
{
constexpr int patternsPerBank = 16;
constexpr int padHeight = 58, smallHeight = 27, miniHeight = 27, knobSize = 31; // a knob's foot fills 0.93 x 0.61 of its size either side

struct Scale { int stepsPerQuarter; const char* name; };
constexpr Scale scales[] = { { 2, "1/8" }, { 3, "1/8 T" }, { 4, "1/16" }, { 6, "1/16 T" }, { 8, "1/32" } };

int scaleIndex (int stepsPerQuarter)
{
    for (int i = 0; i < (int) std::size (scales); ++i)
        if (scales[i].stepsPerQuarter == stepsPerQuarter)
            return i;
    return 2;
}

// COPY works between any two of these open in one program.
std::optional<DrumPattern>& clipboard()
{
    static std::optional<DrumPattern> copied;
    return copied;
}

} // namespace

DrumPanel::DrumPanel (DrumMachineProcessor& p, const Layout& places)
    : PanelEditor (p), processor (p), layout (places), padsPerPage ((int) places.pads.size())
{
    jassert (layout.grid.steps == padsPerPage && (int) layout.channelKeys.size() == p.machine().numChannels);
    dice = (std::uint32_t) juce::Random::getSystemRandom().nextInt() | 1u;
}

void DrumPanel::build()
{
    addFunctions();
    addProgramming();
    addTransport();
    addScreen();
    addPads();
    addSends();
    addChannelKeys();
}

void DrumPanel::start()
{
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

LedButton& DrumPanel::key (Place at, Look look, const juce::String& name, std::function<juce::String()> hint)
{
    const auto c = spot (at);
    const int height = look == Look::framedSmall ? smallHeight : look == Look::framedMini ? miniHeight : padHeight;
    auto& k = led (name, c.x, c.y, look, whiteLight, height);
    k.setRestColour (colour::frameGrey);
    k.setHint (std::move (hint), &status);
    return k;
}

LedButton& DrumPanel::smallKey (Place at, const juce::String& name, std::function<juce::String()> hint)
{
    return key (at, Look::framedSmall, name, std::move (hint));
}

PanelKnob& DrumPanel::round (const juce::String& id, Place at)
{
    constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
    const auto c = spot (at);
    auto& k = knob (id, {}, c.x, c.y, knobSize);
    k.setBody (OmegaLookAndFeel::Body::ringed);
    k.setTravel (210.0f * degree, 510.0f * degree); // from the first printed mark to the last
    return k;
}

void DrumPanel::deadKnob (Place at, float lineAngle, const char* hint)
{
    auto k = std::make_unique<EndlessKnob> (status, fixed (hint), nullptr);
    k->setLine (lineAngle);
    addCustom (std::move (k), juce::Rectangle<int> (35, 35).withCentre (spot (at)));
}

void DrumPanel::addFunctions()
{
    const auto& row = layout.functions;
    const auto& editRow = layout.modes;
    smallKey (row[0], {}, fixed ("MIDI: a MIDI clock is followed whenever one arrives, so this has nothing to switch"));
    auto& usb = smallKey (row[1], {}, [this]
    {
        return juce::String ("USB:  ") + (choiceOf ("hostSync") != 0 ? "On" : "Off") + "  |  lit, it plays with the DAW, at its tempo; dark, at its own TEMPO";
    });
    usb.onDown = [this] (bool) { setChoice ("hostSync", 1 - choiceOf ("hostSync")); };
    watch ("hostSync", [&usb] (float v) { usb.setLit (v > 0.5f); });
    smallKey (row[2], {}, fixed ("SYNC: for the sync socket at the back of the original, which is not here"));

    smallKey (row[3], {}, fixed ("RAND: new steps for the chosen drum in this pattern. Right-click: for every drum")).onDown = [this] (bool all)
    {
        arm (Armed::nothing);
        for (int v = 0; v < processor.machine().numVoices; ++v)
            if (all || v == voice())
                processor.randomise (processor.selectedPattern(), v, dice);
        processor.patternChanged();
        refresh();
    };

    const auto repeat = [this] (const char* id, Place at, const char* name, const char* what)
    {
        auto& k = smallKey (at, {}, [this, id, name, what] { return juce::String (name) + ":  " + parameter (id)->getCurrentValueAsText() + "  |  " + what; });
        const auto step = [this, id] (int by) { setChoice (id, (choiceOf (id) + by + 5) % 5); };
        k.onDown = [step] (bool back) { step (back ? -1 : 1); };
        k.onWheel = step;
        watch (id, [this, id, &k] (float v)
        {
            k.setLit (v > 0.5f);
            k.setName (v > 0.5f ? parameter (id)->getCurrentValueAsText() : juce::String::charToString (0x2014)); // a dash, as printed on the key
        });
    };
    repeat ("stepRepeat", row[4], "STEP REPEAT", "while TRIGGER is held, this many steps go round and round. Click or scroll to change");
    repeat ("noteRepeat", row[5], "NOTE REPEAT", "while TRIGGER is held, the chosen drum plays this many times a step. Click or scroll to change");

    const auto fillAt = spot (row[6]), triggerAt = spot (row[7]);
    fillKey = &press ("btnFill", {}, fillAt.x, fillAt.y, Look::framedSmall, whiteLight, smallHeight);
    fillKey->setRestColour (colour::frameGrey);
    fillKey->setHint ("AUTO FILL: a drum fill from here to the end of the bar, while a pattern plays", &status);
    auto& trigger = hold ("trigger", {}, triggerAt.x, triggerAt.y, Look::framedSmall, loudLight, smallHeight);
    trigger.setRestColour (colour::frameGrey);
    trigger.setHint ("TRIGGER: hold for the step and note repeats; with both off it plays the chosen drum", &status);

    // ---- EDIT and MODE
    smallKey (editRow[0], "SAVE", fixed ("SAVE: keep the sound and all 32 patterns as a preset. A project keeps them by itself")).onDown = [this] (bool) { savePreset(); };
    copyKey = &smallKey (editRow[1], "COPY", [this]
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
    eraseKey = &smallKey (editRow[2], "ERASE", [this]
    {
        return "ERASE: press twice to empty this pattern. Or press it and then one of the "
             + (padsNameDrums() ? juce::String ("pads to erase its drum") : juce::String (layout.channelKeysName) + " to erase that drum");
    });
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
    smallKey (editRow[3], "DUMP", fixed ("DUMP: for sending samples and patterns out of the original by MIDI. It does nothing here"));

    smallKey (editRow[4], "SONG", fixed ("SONG: patterns in a row. Not here yet"));
    static constexpr struct { const char *name, *hint; } modes[] = {
        { "PATT", "PATT: a pad chooses a pattern, from the next time round" },
        { "STEP", "STEP: a pad puts the chosen drum on a step. Click for a loud hit, right-click for a soft one" },
        { "PADS", "PADS: a pad plays the drum printed by it, and writes it in the pattern while recording" } };
    for (int m = 0; m < 3; ++m)
    {
        auto& k = smallKey (editRow[(size_t) (5 + m)], modes[m].name, fixed (modes[m].hint));
        k.onDown = [this, m] (bool) { arm (Armed::nothing); setChoice ("mode", m); refresh(); };
        watch ("mode", [&k, m] (float v) { k.setLit (juce::roundToInt (v) == m); });
    }

    // ---- TEMPO
    round ("tempo", layout.tempo).setBody (OmegaLookAndFeel::Body::endless);
    smallKey (layout.tap, "TAP", fixed ("TAP: click three times or more in time to set the tempo")).onDown = [this] (bool) { tapTempo(); };
}

void DrumPanel::addProgramming()
{
    lengthKey = &smallKey (layout.length, "LENGTH", fixed ("LENGTH: press it, then the pad to end the pattern on. << and >> reach longer ones, up to 64 steps"));
    lengthKey->onDown = [this] (bool) { arm (armed == Armed::length ? Armed::nothing : Armed::length); };
    soundKey = &smallKey (layout.sound, "SAMP", [this]
    {
        return "SAMP: the chosen drum's settings on the screen. Press again for the steps" + juce::String (padsNameDrums() ? "; or press a pad to choose its drum" : "");
    });
    soundKey->onDown = [this] (bool)
    {
        const bool opening = shownPage != Page::sound;
        armed = opening && padsNameDrums() ? Armed::sound : Armed::nothing;
        openPage (opening ? Page::sound : Page::steps);
    };
    auto& bank = smallKey (layout.bank, "BANK", fixed ("BANK: patterns A-1 to A-16 (dark) or B-1 to B-16 (lit)"));
    bank.onDown = [this] (bool)
    {
        const auto was = armed; // COPY can put a pattern in the other bank
        choosePatternNumber (processor.selectedPattern() + 16);
        arm (was == Armed::copy ? was : Armed::nothing);
    };
    watch ("pattern", [&bank] (float v) { bank.setLit (v > 15.5f); });
    auto& quantise = smallKey (layout.quantise, "QUAN", [this]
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
    auto& back = smallKey (layout.back, {}, fixed ("<<: the page of steps before this one"));
    back.onDown = [this] (bool) { turnPage (-1); };
    back.drawSign = twice (-1.0f);
    auto& forward = smallKey (layout.forward, {}, fixed (">>: the next page of steps"));
    forward.onDown = [this] (bool) { turnPage (1); };
    forward.drawSign = twice (1.0f);
    muteKey = &smallKey (layout.mute, "MUTE", [this] { return "MUTE: the " + juce::String (layout.channelKeysName) + " silence drums. Press again when done"; });
    muteKey->onDown = [this] (bool) { useChannelKeysFor (ChannelKeys::mute); };
    muteKey->setLitColour (colour::muteLit);
    soloKey = &smallKey (layout.solo, "SOLO", [this] { return "SOLO: the " + juce::String (layout.channelKeysName) + " let only the drums you pick be heard. Press again when done"; });
    soloKey->onDown = [this] (bool) { useChannelKeysFor (ChannelKeys::solo); };
    soloKey->setLitColour (colour::soloLit);
}

void DrumPanel::addTransport()
{
    auto& rec = key (layout.record, Look::framedSquare, {}, [this]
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

    auto& stop = key (layout.stop, Look::framedSquare, {}, fixed ("STOP: in a DAW the pattern rests though the DAW goes on"));
    stop.drawSign = [] (juce::Graphics& g, juce::Point<float> c) { g.fillRect (juce::Rectangle<float> (14.0f, 14.0f).withCentre (c)); };
    stop.onDown = [this] (bool) { processor.stopSequencer(); setChoice ("record", 0); };
    auto& play = key (layout.play, Look::framedSquare, {}, fixed ("PAUSE / PLAY: in a DAW the pattern plays while the DAW does, and this stops it or brings it back in time. Without one, it starts and stops it"));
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
}

// The screen, and the keys round it.
void DrumPanel::addScreen()
{
    auto made = std::make_unique<DrumScreen> (status, processor.machine(), layout.grid);
    screen = made.get();
    screen->onVoice = [this] (int v) { chooseVoice (v); };
    screen->onStep = [this] (int v, int step, bool softly)
    {
        const int pattern = processor.selectedPattern();
        const auto wanted = softly ? Loudness::soft : Loudness::loud;
        setChoice ("voice", v);
        cursor = step;
        processor.setStep (pattern, v, step, stepOf (processor.sequencer().pattern (pattern), v, step) == wanted ? Loudness::off : wanted);
        processor.patternChanged();
        refresh();
    };
    screen->onSetting = [this] (int which) { chosenSetting = which; refresh(); showSettingInStatus(); };
    screen->onWheel = [this] (int by) { changeSetting (by); };
    addCustom (std::move (made), juce::Rectangle<int> (DrumScreen::width, DrumScreen::height).withCentre (spot (layout.screen)));

    const auto yesNo = [this] (Place at, const char* name, int by)
    {
        smallKey (at, name, [this, name]
        {
            return juce::String (name) + (shownPage == Page::steps ? ": make the hit at the arrows' step stronger (YES) or weaker, then none (NO)" : ": change the chosen setting");
        }).onDown = [this, by] (bool) { shownPage == Page::steps ? changeStep (by) : changeSetting (by); };
    };
    yesNo (layout.no, "NO -", -1);
    menuKey = &smallKey (layout.menu, "MENU", fixed ("MENU: tempo, swing, step length, click and more on the screen. Press again for the steps"));
    menuKey->onDown = [this] (bool) { openPage (shownPage == Page::menu ? Page::steps : Page::menu); };
    yesNo (layout.yes, "YES +", 1);

    // The arrows: a step and a drum, or a setting.
    const auto arrow = [this] (Place at, juce::Point<float> way, const char* what, std::function<void()> onSteps, int settingBy)
    {
        auto& k = smallKey (at, {}, [this, what] { return shownPage == Page::steps ? juce::String (what) : juce::String ("Another of the settings on the screen"); });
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
    const int count = processor.machine().numVoices;
    arrow (layout.up, { 0.0f, -1.0f }, "UP: the drum above on the screen", [this, count] { chooseVoice ((voice() + count - 1) % count); }, -5);
    arrow (layout.down, { 0.0f, 1.0f }, "DOWN: the drum below on the screen", [this, count] { chooseVoice ((voice() + 1) % count); }, 5);
    arrow (layout.left, { -1.0f, 0.0f }, "LEFT: the step before, which NO and YES change", [this] { moveCursor (-1); }, -1);
    arrow (layout.right, { 1.0f, 0.0f }, "RIGHT: the next step, which NO and YES change", [this] { moveCursor (1); }, 1);

    addCustom (std::make_unique<EndlessKnob> (status, [this]() -> juce::String
    {
        if (shownPage == Page::steps)
            return "WHEEL: choose a pattern. Now " + processor.patternTitle (processor.selectedPattern());
        const auto all = settingsNow();
        const auto& s = all[(size_t) juce::jlimit (0, (int) all.size() - 1, chosenSetting)];
        return "WHEEL: " + s.name + ":  " + s.value();
    }, [this] (int by) { shownPage == Page::steps ? choosePatternNumber (processor.selectedPattern() + by) : changeSetting (by); }),
               juce::Rectangle<int> (35, 35).withCentre (spot (layout.wheel)));
}

void DrumPanel::addPads()
{
    for (int i = 0; i < padsPerPage; ++i)
    {
        auto& pad = key (layout.pads[(size_t) i], Look::framedPad, juce::String (i + 1), [this, i] { return padHint (i); });
        pads.push_back (&pad);
        pad.onDown = [this, i] (bool secondary) { padPressed (i, secondary); };
    }
}

void DrumPanel::addSends()
{
    round ("waveAttack", layout.attack);
    round ("waveSustain", layout.sustain);
    sendKey = &smallKey (layout.send, "SEND", [this] { return "SEND: the " + juce::String (layout.channelKeysName) + " send drums through the wave designer and the filter. Press again when done"; });
    sendKey->onDown = [this] (bool) { useChannelKeysFor (ChannelKeys::send); };
    const auto signal = spot (layout.signalLamp), recording = spot (layout.recordLamp);
    lamp (signal.x, signal.y, loudLight, [this] { return processor.isSending(); }, 9).setOblong();

    round ("cutoff", layout.cutoff);
    round ("resonance", layout.resonance);
    auto& high = smallKey (layout.highPass, "HPF", [this] { return "HPF:  " + parameter ("filterType")->getCurrentValueAsText() + "  |  dark, the filter takes off the top; lit, the bottom"; });
    high.onDown = [this] (bool) { setChoice ("filterType", 1 - choiceOf ("filterType")); };
    watch ("filterType", [&high] (float v) { high.setLit (v > 0.5f); });
    auto& on = smallKey (layout.filterOn, "ON", [this] { return juce::String ("FILTER:  ") + (choiceOf ("filterOn") != 0 ? "On" : "Off") + "  |  for the drums sent to it with SEND"; });
    on.onDown = [this] (bool) { setChoice ("filterOn", 1 - choiceOf ("filterOn")); };
    watch ("filterOn", [&on] (float v) { on.setLit (v > 0.5f); });

    deadKnob (layout.input, -1.13f, "INPUT: the level for sampling your own sounds. Not here yet"); // its line where the pictures have it
    lamp (recording.x, recording.y, recordLight, [] { return false; }, 9).setOblong();
    round ("volume", layout.volume);
}

void DrumPanel::addChannelKeys()
{
    for (int c = 0; c < processor.machine().numChannels; ++c)
    {
        auto& k = key (layout.channelKeys[(size_t) c], Look::framedMini, {}, [this, c]() -> juce::String
        {
            const auto name = juce::String (processor.machine().channels[c].name).toUpperCase();
            const auto state = [&] (const char* what, const char* click)
            {
                return name + " " + juce::String (what).toUpperCase() + ":  " + (choiceOf (channelId (c) + what) != 0 ? "On" : "Off") + "  |  " + click;
            };
            if (armed == Armed::erase) return "ERASE: take " + name + " out of this pattern";
            if (channelKeysDo == ChannelKeys::mute) return state ("Mute", "click to silence it");
            if (channelKeysDo == ChannelKeys::solo) return state ("Solo", "click to hear only the drums picked");
            if (channelKeysDo == ChannelKeys::send) return state ("Send", "click to send it through the wave designer and filter");
            return channelKeyHint (c) + (choiceOf (channelId (c) + "Mute") != 0 ? "  |  muted (red)" : "");
        });
        k.onDown = [this, c] (bool secondary) { channelKeyPressed (c, secondary); };
        channelKeys.push_back (&k);
    }
}

// ---- What the keys do

void DrumPanel::arm (Armed what)
{
    armed = what;
    refresh();
}

void DrumPanel::useChannelKeysFor (ChannelKeys use)
{
    channelKeysDo = channelKeysDo == use ? ChannelKeys::ownUse : use;
    arm (Armed::nothing);
}

void DrumPanel::choosePatternNumber (int which)
{
    setChoice ("pattern", (which + DrumSequencer::numPatterns) % DrumSequencer::numPatterns);
    refresh();
}

void DrumPanel::turnPage (int by)
{
    // Setting the length can go past the pattern's end; looking at it cannot.
    const int length = processor.sequencer().lengthOf (processor.selectedPattern());
    const int pages = (armed == Armed::length ? DrumSequencer::maxSteps : length + padsPerPage - 1) / padsPerPage;
    following = false;
    page = (page + by + pages) % pages;
    cursor = page * padsPerPage;
    refresh();
}

void DrumPanel::moveCursor (int by)
{
    const int length = processor.sequencer().lengthOf (processor.selectedPattern());
    following = false;
    cursor = (cursor + by + length) % length;
    page = cursor / padsPerPage;
    refresh();
}

void DrumPanel::changeStep (int by)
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
    processor.setStep (pattern, voice(), cursor, (Loudness) juce::jlimit (0, 2, (int) now + by));
    processor.patternChanged();
    refresh();
}

void DrumPanel::changeScale (int by)
{
    const int now = processor.selectedPattern(), count = (int) std::size (scales);
    auto p = processor.sequencer().pattern (now);
    p.stepsPerQuarter = scales[((scaleIndex (p.stepsPerQuarter) + by) % count + count) % count].stepsPerQuarter;
    processor.setPattern (now, p);
    refresh();
}

void DrumPanel::tapTempo()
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

void DrumPanel::eraseVoices (std::uint32_t which)
{
    const int now = processor.selectedPattern();
    auto p = processor.sequencer().pattern (now);
    for (int v = 0; v < processor.machine().numVoices; ++v)
        if ((which >> v & 1u) != 0)
            p.hits[(size_t) v] = p.soft[(size_t) v] = 0;
    processor.setPattern (now, p);
}

void DrumPanel::channelKeyPressed (int c, bool secondary)
{
    const auto flip = [&] (const char* what) { setChoice (channelId (c) + what, 1 - choiceOf (channelId (c) + what)); };
    if (armed == Armed::erase)
    {
        std::uint32_t which = 0;
        for (int v = 0; v < processor.machine().numVoices; ++v)
            which |= processor.channelOf (v) == c ? 1u << v : 0u;
        eraseVoices (which);
    }
    else if (channelKeysDo == ChannelKeys::mute) flip ("Mute");
    else if (channelKeysDo == ChannelKeys::solo) flip ("Solo");
    else if (channelKeysDo == ChannelKeys::send) flip ("Send");
    else
        useChannelKey (c, secondary);
    arm (Armed::nothing);
}

void DrumPanel::padPressed (int pad, bool secondary)
{
    const int now = processor.selectedPattern(), step = page * padsPerPage + pad, pattern = now / patternsPerBank * patternsPerBank + pad;
    auto& patterns = processor.sequencer();
    if ((armed == Armed::copy || (armed == Armed::nothing && choiceOf ("mode") == choosePattern)) && pad >= patternsPerBank)
        return; // more pads than a bank has patterns
    if (armed == Armed::length)
    {
        auto p = patterns.pattern (now);
        p.length = step + 1;
        processor.setPattern (now, p);
    }
    else if (armed == Armed::copy)
    {
        if (clipboard())
            processor.setPattern (pattern, *clipboard());
        choosePatternNumber (pattern);
    }
    else if (armed == Armed::sound || (armed == Armed::erase && padsNameDrums()))
    {
        if (const auto s = padSound (pad); s && armed == Armed::sound)
            setChoice ("voice", s->voice);
        else if (s)
            eraseVoices (1u << s->voice);
    }
    else if (choiceOf ("mode") == playPads)
    {
        if (const auto s = padSound (pad))
        {
            processor.hitPad (s->voice, secondary ? DrumMachineProcessor::soft : s->strength);
            setChoice ("voice", s->voice);
            lastPad = pad;
        }
        else
            useOtherPad (pad);
    }
    else if (choiceOf ("mode") == choosePattern)
        choosePatternNumber (pattern);
    else if (step < patterns.lengthOf (now))
    {
        const auto wanted = secondary ? Loudness::soft : Loudness::loud;
        processor.setStep (now, voice(), step, stepOf (patterns.pattern (now), voice(), step) == wanted ? Loudness::off : wanted);
        processor.patternChanged();
        cursor = step;
    }
    arm (Armed::nothing);
}

juce::String DrumPanel::padHint (int pad) const
{
    const auto step = juce::String (page * padsPerPage + pad + 1);
    const auto pattern = pad < patternsPerBank ? processor.patternTitle (processor.selectedPattern() / patternsPerBank * patternsPerBank + pad) : juce::String();
    const auto sound = padSound (pad);
    if (armed == Armed::length) return "LENGTH: end the pattern on step " + step;
    if (armed == Armed::copy || (armed == Armed::nothing && choiceOf ("mode") == choosePattern))
        return pattern.isEmpty() ? juce::String ("A bank has 16 patterns; BANK goes to the other one")
             : armed == Armed::copy ? "COPY: put it in " + pattern : "PATTERN " + pattern + ": click to play it";
    if (armed == Armed::erase && padsNameDrums() && sound)
        return "ERASE: take " + processor.voiceName (sound->voice).toUpperCase() + " out of this pattern";
    if (armed == Armed::sound && sound)
        return "SAMP: work on " + processor.voiceName (sound->voice).toUpperCase();
    if (choiceOf ("mode") == writeSteps)
        return "STEP " + step + ": click for a loud " + processor.voiceName (voice()).toLowerCase() + ", right-click for a soft one, again to take it off";
    if (! sound)
        return otherPadHint (pad);
    return processor.voiceName (sound->voice).toUpperCase()
         + (sound->strength == DrumMachineProcessor::loud ? "" : sound->strength == DrumMachineProcessor::soft ? ", soft" : ", softest") + ": click to play it, right-click for softly";
}

// Steps, the pattern chosen, or the pad played: orange for loud, darker for soft, white for what is playing now.
void DrumPanel::showPad (int pad)
{
    auto& k = *pads[(size_t) pad];
    const int now = processor.selectedPattern(), playing = processor.playingStep(), step = page * padsPerPage + pad;
    const auto light = [&k] (bool on, juce::Colour c = loudLight) { k.setLitColour (c); k.setLit (on); };
    if (armed == Armed::length)
        return light (step == processor.sequencer().lengthOf (now) - 1);
    if (armed == Armed::sound)
        return light (padSound (pad) && padSound (pad)->voice == voice());
    if (armed == Armed::copy || choiceOf ("mode") == choosePattern)
    {
        const bool chosen = now % patternsPerBank == pad;
        const bool isPlaying = pad < patternsPerBank && playing >= 0 && processor.playingPattern() == now / patternsPerBank * patternsPerBank + pad;
        return light (isPlaying || chosen, isPlaying && ! chosen ? playLight : loudLight);
    }
    if (choiceOf ("mode") == playPads)
        return light (padSound (pad) ? pad == lastPad : isOtherPadLit (pad));
    const auto p = processor.sequencer().pattern (now);
    if (step >= p.length)
        return light (false);
    if (playing == step && processor.playingPattern() == now)
        return light (true, playLight);
    const auto what = stepOf (p, voice(), step);
    light (what != Loudness::off, what == Loudness::soft ? softLight : loudLight);
}

// ---- The screen

void DrumPanel::openPage (Page p)
{
    shownPage = p;
    chosenSetting = 0;
    refresh();
}

DrumPanel::Setting DrumPanel::dial (const juce::String& name, const juce::String& id, const juce::String& note)
{
    auto* p = parameter (id);
    return { name, [p] { return p->getCurrentValueAsText(); }, [p] { return p->getValue(); }, [p] (int by)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + 0.02f * (float) by));
        p->endChangeGesture();
    }, note };
}

DrumPanel::Setting DrumPanel::onOff (const juce::String& name, const juce::String& id, const juce::String& note)
{
    return { name, [this, id] { return juce::String (choiceOf (id) != 0 ? "ON" : "OFF"); }, {}, [this, id] (int by) { setChoice (id, by > 0 ? 1 : 0); }, note };
}

DrumPanel::Setting DrumPanel::switchOf (const juce::String& name, const char* what) { return onOff (name, channelId (processor.channelOf (voice())) + what); }

std::vector<DrumPanel::Setting> DrumPanel::settingsNow()
{
    if (shownPage == Page::sound)
        return soundSettings();
    std::vector<Setting> all { dial ("TEMPO", "tempo"), dial ("SWING", "swing", "holds back every second step; 50 % is straight"),
        { "STEP", [this] { return juce::String (scales[scaleIndex (processor.sequencer().pattern (processor.selectedPattern()).stepsPerQuarter)].name); }, {},
          [this] (int by) { changeScale (by); }, "how long this pattern's steps are; T is triplets" },
        onOff ("CLICK", "click", "a metronome on each beat"),
        { "FOLLOW", [this] { return juce::String (following ? "ON" : "OFF"); }, {}, [this] (int by) { following = by > 0; },
          "the pads and the screen turn their page with the playing step" } };
    addMenuSettings (all);
    return all;
}

void DrumPanel::changeSetting (int by)
{
    const auto all = settingsNow();
    if (const auto i = (size_t) juce::jlimit (0, (int) all.size() - 1, chosenSetting); true)
        all[i].change (by);
    refresh();
    showSettingInStatus();
}

void DrumPanel::showSettingInStatus()
{
    const auto all = settingsNow();
    const auto& s = all[(size_t) juce::jlimit (0, (int) all.size() - 1, chosenSetting)];
    status.show (s.name + ":  " + s.value() + (s.note.isEmpty() ? juce::String() : "  |  " + s.note));
}

void DrumPanel::refreshScreen()
{
    const int now = processor.selectedPattern();
    const auto pattern = processor.sequencer().pattern (now);
    DrumScreen::Shown s;
    s.left = processor.patternTitle (now);
    s.right = choiceOf ("hostSync") != 0 ? juce::String ("DAW") : parameter ("tempo")->getCurrentValueAsText();
    if (shownPage != Page::steps)
    {
        const auto all = settingsNow();
        for (const auto& one : all)
            s.settings.push_back ({ one.name, one.value(), one.turned ? one.turned() : -1.0f });
        s.chosen = chosenSetting = juce::jlimit (0, (int) all.size() - 1, chosenSetting);
        s.left = (shownPage == Page::menu ? juce::String ("MENU") : processor.voiceName (voice()).toUpperCase());
        s.right = all[(size_t) chosenSetting].value();
    }
    else
    {
        s.pattern = pattern;
        s.page = page;
        s.voice = voice();
        s.cursor = cursor;
        s.playing = processor.playingPattern() == now ? processor.playingStep() : -1;
        s.notes = { processor.voiceName (voice()).toUpperCase(), scales[scaleIndex (pattern.stepsPerQuarter)].name,
                    juce::String (page * padsPerPage + 1) + "-" + juce::String (juce::jmin ((page + 1) * padsPerPage, pattern.length)), "OF " + juce::String (pattern.length) };
    }
    screen->show (s);
}

void DrumPanel::refresh()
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
    muteKey->setLit (channelKeysDo == ChannelKeys::mute);
    soloKey->setLit (channelKeysDo == ChannelKeys::solo);
    sendKey->setLit (channelKeysDo == ChannelKeys::send);
    menuKey->setLit (shownPage == Page::menu);
    soundKey->setLit (shownPage == Page::sound);
    for (int c = 0; c < (int) channelKeys.size(); ++c)
    {
        auto& k = *channelKeys[(size_t) c];
        const auto show = [&k] (bool on, juce::Colour light) { k.setLitColour (light); k.setLit (on); };
        const auto on = [&] (const char* what) { return choiceOf (channelId (c) + what) != 0; };
        if (channelKeysDo == ChannelKeys::solo)      show (on ("Solo"), colour::soloLit);
        else if (channelKeysDo == ChannelKeys::send) show (on ("Send"), loudLight);
        else if (channelKeysDo == ChannelKeys::mute || on ("Mute")) show (on ("Mute"), colour::muteLit);
        else
        {
            const auto light = channelKeyLight (c);
            show (light.has_value(), light.value_or (whiteLight));
        }
    }
    for (int i = 0; i < padsPerPage; ++i)
        showPad (i);
    refreshScreen();
}
} // namespace omega::ui
