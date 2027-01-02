#include "UI/DrumPanel.h"

namespace omega::ui
{
DrumPanel::DrumPanel (DrumMachineProcessor& p, const Layout& places)
    : DrumPanelBase (p, places.picture, places.channelKeysName), layout (places), padsPerPage ((int) places.pads.size())
{
    jassert (layout.grid.steps == padsPerPage && (int) layout.channelKeys.size() == p.machine().numChannels);
}

void DrumPanel::build()
{
    addFunctions();
    addProgramming();
    addTransport (layout.record, layout.stop, layout.play, Look::framedSquare);
    addScreen();
    addPads();
    addMixer();
}

void DrumPanel::addFunctions()
{
    const auto& row = layout.functions;
    const auto& editRow = layout.modes;
    smallKey (row[0], {}, fixed ("MIDI: a MIDI clock is followed whenever one arrives, so this has nothing to switch"));
    onOffKey (row[1], Look::framedSmall, {}, "hostSync", [this]
    {
        return juce::String ("USB:  ") + (choiceOf ("hostSync") != 0 ? "On" : "Off") + "  |  lit, it plays with the DAW, at its tempo; dark, at its own TEMPO";
    });
    smallKey (row[2], {}, fixed ("SYNC: for the sync socket at the back of the original, which is not here"));

    smallKey (row[3], {}, fixed ("RAND: new steps for the chosen drum in this pattern. Right-click: for every drum")).onDown = [this] (bool all) { randomise (all); };

    const auto repeat = [this] (const char* id, Place at, const char* name, const char* what)
    {
        auto& k = smallKey (at, {}, [this, id, name, what] { return repeatHint (id, name, what); });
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

    addFillAndTrigger (row[6], row[7], Look::framedSmall, Look::framedSmall, {}, {});

    // ---- EDIT and MODE
    smallKey (editRow[0], "SAVE", fixed ("SAVE: keep the sound, all 32 patterns and the songs as a preset. A project keeps them by itself")).onDown = [this] (bool) { savePreset(); };
    addCopyAndErase (editRow[1], editRow[2], [this]
    {
        return armed == Armed::copy ? juce::String ("COPY: now press the pad of the pattern to put it in, or BANK first for the other sixteen")
                                    : juce::String ("COPY: remember this pattern, then press a pad to put it there. Right-click: put the last one copied here");
    }, [this]
    {
        if (shownPage == Page::song)
            return "ERASE: take this part out of the song. " + describeSong();
        return "ERASE: press twice to empty this pattern. Or press it and then one of the "
             + (padsNameDrums() ? juce::String ("pads to erase its drum") : juce::String (layout.channelKeysName) + " to erase that drum");
    });
    smallKey (editRow[3], "DUMP", fixed ("DUMP: for sending samples and patterns out of the original by MIDI. It does nothing here"));

    songKey = &smallKey (editRow[4], "SONG", [this] { return "SONG: patterns in a row. The screen shows its parts, and a pad puts its pattern in after this one. " + describeSong(); });
    songKey->onDown = [this] (bool) { armed = Armed::nothing; openPage (shownPage == Page::song ? Page::steps : Page::song); };
    static constexpr struct { const char *name, *hint; } modes[] = {
        { "PATT", "PATT: a pad chooses a pattern, from the next time round" },
        { "STEP", "STEP: a pad puts the chosen drum on a step. Click for a loud hit, right-click for a soft one" },
        { "PADS", "PADS: a pad plays the drum printed by it, and writes it in the pattern while recording" } };
    for (int m = 0; m < 3; ++m)
    {
        auto& k = smallKey (editRow[(size_t) (5 + m)], modes[m].name, fixed (modes[m].hint));
        k.onDown = [this, m] (bool)
        {
            armed = Armed::nothing;
            setChoice ("mode", m);
            shownPage == Page::song ? openPage (Page::steps) : refresh();
        };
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
        return "QUAN:  " + juce::String (scales[scaleIndex()].name)
             + "  |  how long this pattern's steps are; T is triplets. Click or scroll for the next";
    });
    quantise.onDown = [this] (bool back) { changeScale (back ? -1 : 1); };
    quantise.onWheel = [this] (int by) { changeScale (by); };

    auto& back = smallKey (layout.back, {}, fixed ("<<: the page of steps before this one"));
    back.onDown = [this] (bool) { turnPage (-1); };
    back.drawSign = twoTriangles (-1.0f);
    auto& forward = smallKey (layout.forward, {}, fixed (">>: the next page of steps"));
    forward.onDown = [this] (bool) { turnPage (1); };
    forward.drawSign = twoTriangles (1.0f);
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

void DrumPanel::addMixer()
{
    addMixKeys (layout.mute, layout.solo, Look::framedSmall, layout.send, "SEND");
    addFilter (layout.cutoff, layout.resonance, layout.highPass, layout.filterOn, layout.attack, layout.sustain, layout.signalLamp);
    const auto recording = spot (layout.recordLamp);
    deadKnob (layout.input, -1.13f, "INPUT: the level for sampling your own sounds. Not here yet"); // its line where the pictures have it
    lamp (recording.x, recording.y, recordLight, [] { return false; }, 9).setOblong();
    round ("volume", layout.volume);
    for (const auto& place : layout.channelKeys)
        addChannelKey (place, Look::framedMini, {});
}

// ---- What the keys do

void DrumPanel::turnPage (int by)
{
    // Setting the length can go past the pattern's end; looking at it cannot.
    const int length = processor.sequencer().lengthOf (processor.selectedPattern());
    const int pages = ((armed == Armed::length ? DrumSequencer::maxSteps : length) + padsPerPage - 1) / padsPerPage;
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

void DrumPanel::padPressed (int pad, bool secondary)
{
    const int now = processor.selectedPattern(), step = page * padsPerPage + pad, pattern = now / patternsPerBank * patternsPerBank + pad;
    auto& patterns = processor.sequencer();
    if (isChoosingPatterns() && pad >= patternsPerBank)
        return; // more pads than a bank has patterns
    if (armed == Armed::length)
        setLength (juce::jmin (step + 1, DrumSequencer::maxSteps)); // the last page may have more pads than steps
    else if (armed == Armed::copy)
    {
        pasteInto (pattern);
        choosePatternNumber (pattern);
    }
    else if (armed == Armed::sound || (armed == Armed::erase && padsNameDrums()))
    {
        if (const auto s = padSound (pad); s && armed == Armed::sound)
            setChoice ("voice", s->voice);
        else if (s)
            eraseVoices (1u << s->voice);
    }
    else if (shownPage == Page::song)
        addPart (pattern);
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
    if (armed == Armed::length) return "LENGTH: end the pattern on step " + juce::String (juce::jmin (page * padsPerPage + pad + 1, DrumSequencer::maxSteps));
    if (isChoosingPatterns())
        return pattern.isEmpty() ? juce::String ("A bank has 16 patterns; BANK goes to the other one")
             : armed == Armed::copy ? "COPY: put it in " + pattern
             : shownPage == Page::song ? "PATTERN " + pattern + ": click to put it in the song, after this part. " + describeSong() : "PATTERN " + pattern + ": click to play it";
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
    if (isChoosingPatterns())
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
    return { name, [p] { return p->getCurrentValueAsText(); }, [p] { return p->getValue(); }, [this, id] (int by) { addToDial (id, 0.02f * (float) by); }, note };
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
    if (shownPage == Page::song)
        return songSettings();
    const auto tempoNow = [this]
    {
        const double followed = processor.followedTempo();
        return followed > 0.0 ? juce::String (followed, 1) + " DAW" : parameter ("tempo")->getCurrentValueAsText();
    };
    auto tempo = dial ("TEMPO", "tempo");
    tempo.value = tempoNow;
    std::vector<Setting> all { tempo, dial ("SWING", "swing", "holds back every second step; 50 % is straight"),
        { "STEP", [this] { return juce::String (scales[scaleIndex()].name); }, {},
          [this] (int by) { changeScale (by); }, "how long this pattern's steps are; T is triplets" },
        onOff ("CLICK", "click", "a metronome on each beat"),
        { "FOLLOW", [this] { return juce::String (following ? "ON" : "OFF"); }, {}, [this] (int by) { following = by > 0; },
          "the pads and the screen turn their page with the playing step" } };
    addMenuSettings (all);
    return all;
}

// A song, one part at a time.
std::vector<DrumPanel::Setting> DrumPanel::songSettings()
{
    return {
        { "SONG", [this] { return juce::String (song() + 1); }, {}, [this] (int by) { chooseSong (song() + by); }, "one of 16" },
        onOff ("PLAY", "playSong", "on, the song plays; off, the chosen pattern goes round"),
        { "PART", [this]
          {
              const int parts = processor.songs().numParts (song());
              return parts == 0 ? juce::String ("NONE") : juce::String (songPart + 1) + "/" + juce::String (parts);
          }, {}, [this] (int by) { goToPart (songPart + by); }, "press a pad to put a pattern in after it, ERASE to take it out" },
        { "PATT", [this] { const auto p = partNow(); return p.times == 0 ? juce::String ("NONE") : processor.patternName (p.pattern); }, {}, [this] (int by)
          {
              const auto p = partNow();
              if (p.times == 0)
                  return;
              const int pattern = juce::negativeAwareModulo (p.pattern + by, DrumSequencer::numPatterns);
              processor.songs().setPartPattern (song(), songPart, pattern);
              songPart = processor.songs().partOfBar (song(), p.first); // it may have joined the part before
              processor.patternChanged();
              choosePatternNumber (pattern);
          }, "the pattern of this part" },
        { "TIMES", [this] { return juce::String (partNow().times); }, {}, [this] (int by) { setPartTimes (juce::jmax (1, partNow().times + by)); }, "how often it plays before the next part" } };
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
    const double followed = processor.followedTempo();
    s.right = followed > 0.0 ? juce::String (followed, 1) + " DAW" : parameter ("tempo")->getCurrentValueAsText();
    if (shownPage != Page::steps)
    {
        const auto all = settingsNow();
        for (const auto& one : all)
            s.settings.push_back ({ one.name, one.value(), one.turned ? one.turned() : -1.0f });
        s.chosen = chosenSetting = juce::jlimit (0, (int) all.size() - 1, chosenSetting);
        s.left = (shownPage == Page::menu ? juce::String ("MENU") : shownPage == Page::song ? "SONG " + juce::String (song() + 1) : processor.voiceName (voice()).toUpperCase());
        s.right = all[(size_t) chosenSetting].value();
    }
    else
    {
        s.pattern = pattern;
        s.page = page;
        s.voice = voice();
        s.cursor = cursor;
        s.playing = processor.playingPattern() == now ? processor.playingStep() : -1;
        s.notes = { processor.voiceName (voice()).toUpperCase(), scales[scaleIndex()].name,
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

    showSharedKeys();
    showChannelKeys();
    lengthKey->setLit (armed == Armed::length);
    menuKey->setLit (shownPage == Page::menu);
    soundKey->setLit (shownPage == Page::sound);
    songKey->setLit (shownPage == Page::song);
    if (shownPage != Page::song)
        followSong();
    for (int i = 0; i < padsPerPage; ++i)
        showPad (i);
    refreshScreen();
}
} // namespace omega::ui
