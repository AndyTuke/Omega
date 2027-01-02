#include "UI/BoomChickEditor.h"
#include "Plugin/BoomChickProcessor.h"
#include "UI/BoomChickPrint.h"

#include <Sequencer/BeatMaker.h>

#include <omega_boomchick_art.h>

namespace omega::boomchick
{
using namespace omega::ui;

namespace
{
constexpr float turn = juce::MathConstants<float>::pi / 180.0f * 150.0f; // a knob's travel, either way from the top
constexpr int knobSize = 58, valueKnob = 78, keyHeight = 54, keyFace = 56;
const juce::Colour capRed (0xffe8203f), capWhite (0xfff4f4f4), keyRest (0xfffafcff), keyMuted (0xff686c70), keyLit (0xffffffff), keyStruck (0xffffffff), lampWhite (0xffeef6ff), lampOff (0xfff2f59e);

juce::String percent (int sixteenths) { return juce::String (juce::roundToInt (100.0f * (float) sixteenths / 16.0f)) + "%"; }

juce::String chanceText (int code)
{
    const auto c = TrackChance::of (code);
    if (c.outOf > 0)
        return "on time " + juce::String (c.which + 1) + " of every " + juce::String (c.outOf) + " round";
    return c.skipPercent == 0 ? juce::String ("always plays") : "plays " + juce::String (100 - c.skipPercent) + "% of the time";
}
} // namespace

BoomChickEditor::BoomChickEditor (BoomChickProcessor& p) : PanelEditor (p), synth (p)
{
    hideTitle();
    setFace ({ omega_boomchick_art::faceboomchick_jpg, omega_boomchick_art::faceboomchick_jpgSize }, true);
    paintExtras ([title = juce::String (p.getProductInfo().panelTitle)] (juce::Graphics& g) { printPanel (g, title); });
    seed = juce::Random::getSystemRandom().nextInt() | 1;
    addKnobs();
    addLamps();
    addKeys();
    addSockets();
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

int BoomChickEditor::track() const { return choiceOf ("track"); }
int BoomChickEditor::pageNow() const { return choiceOf ("page"); }

// ---- Making the controls

void BoomChickEditor::addKnobs()
{
    using namespace place;
    const auto add = [this] (int which, float x, float y, juce::Colour cap)
    {
        const auto at = picture.spot (x, y);
        auto& k = knob (knobSpecs[which].id, "", at.x, at.y, knobSize);
        k.setPointer (cap);
        k.setTravel (juce::MathConstants<float>::twoPi - turn, juce::MathConstants<float>::twoPi + turn);
        return &k;
    };
    for (int row = 0; row < 4; ++row)
    {
        add (kickPitch + row, columns[0], rows[row], capRed);
        add (snareTone + row, columns[1], rows[row], capRed);
        add (hatsPitch + row, columns[6], rows[row], capRed);
        for (int d = 0; d < 2; ++d)
            add (drum1Pitch + d * numDrumKnobs + row, columns[3 + 2 * d], rows[row], capRed);
    }
    for (int d = 0; d < 2; ++d)
    {
        add (drum1FmPitch + d * numDrumKnobs, columns[2 + 2 * d], rows[0], capWhite);
        add (drum1FmDepth + d * numDrumKnobs, columns[2 + 2 * d], rows[2], capWhite);
        add (drum1Decay + d * numDrumKnobs, columns[2 + 2 * d], rows[3], capRed);
    }
    add (volume, right, rows[0], capWhite);
    tempoKnob = add (tempo, right, rows[1], capWhite);
    tempoKnob->setNote ([this] { return editArmed ? juce::String ("FINE") : juce::String ("with EDIT, FINE"); });

    auto made = std::make_unique<EndlessKnob> (status, [this] { return valueHint(); }, [this] (int by) { turnValue (by); });
    made->setPointer (capWhite);
    value = made.get();
    addCustom (std::move (made), PanelKnob::boundsFor (picture.spot (right, valueY), juce::roundToInt ((float) valueKnob * 1.22f)));
}

void BoomChickEditor::addLamps()
{
    using namespace place;
    // Noise, square, saw and triangle, from the top; a wave with noise on it lights two.
    for (int d = 0; d < 2; ++d)
        for (int i = 0; i < 4; ++i)
        {
            const auto at = picture.spot (lampX[d], lampY[i]);
            lamp (at.x, at.y, lampWhite, [this, d, i]
            {
                const int wave = choiceOf (d == 0 ? "drum1Wave" : "drum2Wave");
                return i == 0 ? wave >= fmNoise : (wave > fmNoise ? wave - fmTriangleNoise : wave) == fmSquare + 1 - i && wave != fmNoise;
            }, 14).setUnlit (lampOff);
        }
    for (int i = 0; i < 4; ++i)
    {
        const auto at = picture.spot (pageX[i], pageY);
        lamp (at.x, at.y, lampWhite, [this, i] { return pageNow() == i; }, 14).setUnlit (lampOff);
    }
}

void BoomChickEditor::addKeys()
{
    using namespace place;
    for (int i = 0; i < 16; ++i)
        for (const bool upper : { true, false })
        {
            const auto at = picture.spot (keyX + keyStep * (float) i, keyRows[upper ? 0 : 1]);
            auto& k = led ("", at.x, at.y, LedButton::Look::keySoft, keyLit, keyHeight, keyFace);
            k.setBare();
            k.setRestColour (keyRest);
            k.setHint ([this, i, upper] { return upper ? upperHint (i) : stepHint (i); }, &status);
            if (upper)
                k.drawSign = [this, i] (juce::Graphics& g, juce::Point<float> c) { drawKeySign (g, c, i, rests[(size_t) i] != keyMuted); };
            else
                k.drawSign = [i] (juce::Graphics& g, juce::Point<float> c) { drawStepNumber (g, c, i); };
            k.onDown = [this, i, upper] (bool secondary) { upper ? pressUpper (i, secondary) : pressStep (i, secondary); refresh(); };
            (upper ? upperKeys : stepKeys)[(size_t) i] = &k;
        }
    // Playing live, ROLL and CHANCE act for as long as the key is down.
    upperKeys[roll]->onUp = [this] { for (const char* id : { "roll", "chance" }) if (choiceOf (id) != 0) setChoice (id, 0); };
}

void BoomChickEditor::addSockets()
{
    using namespace place;
    static const PatchBay sockets = BoomChickEngine::makePatchBay();
    const auto at = [] (const char* id, bool output, int column, int row) { return JackPlace { id, output, (double) picture.x (jacks[column]), (double) picture.y (jackRows[row]), true }; };
    patchBay (sockets, { at ("trigKick", false, 0, 0), at ("trigSnare", false, 0, 1), at ("trigDrum1", false, 0, 2), at ("trigDrum2", false, 0, 3), at ("trigHats", false, 0, 4),
                         at ("kick", true, 1, 0), at ("snare", true, 1, 1), at ("drum1", true, 1, 2), at ("drum2", true, 1, 3), at ("hats", true, 1, 4),
                         at ("clock", false, 2, 2), at ("reset", false, 2, 3), at ("mix", true, 3, 0), at ("phones", true, 3, 1), at ("clockOut", true, 3, 2), at ("resetOut", true, 3, 3) }, false);
    setJackNamesHidden();
    for (int row = 0; row < 2; ++row) // MIDI IN and OUT are the host's
    {
        const auto place = picture.spot (jacks[2], jackRows[row]);
        printHostJack ("", place.x, place.y);
    }
}

// ---- What the keys do

void BoomChickEditor::show (Screen s)
{
    screen = screen == s ? Screen::steps : s;
    held = copyDrum = copyStep = -1;
    refresh();
}

void BoomChickEditor::pressUpper (int key, bool secondary)
{
    if (key == edit)
    {
        editArmed = ! editArmed;
        return;
    }
    const bool second = std::exchange (editArmed, false) || secondary, isLive = choiceOf ("live") != 0;
    auto& s = synth.sequences();
    switch (key)
    {
        case stepMode:
            if (second) // all of them silent, or all heard
            {
                bool any = false;
                for (int t = 0; t < numTracks; ++t)
                    any = any || choiceOf (muteId (t)) == 0;
                for (int t = 0; t < numTracks; ++t)
                    setChoice (muteId (t), any ? 1 : 0);
                return;
            }
            setChoice ("live", 0);
            screen = Screen::steps;
            held = copyDrum = copyStep = -1;
            return;
        case live:
            if (second)
                return show (Screen::copy);
            return setChoice ("live", 1);
        case roll:
            if (isLive)
                return setChoice (second ? "chance" : "roll", 1);
            return show (second ? Screen::chances : Screen::rolls);
        case seq:
            if (screen == Screen::clear && ! second)
            {
                for (int t = 0; t < numTracks; ++t)
                    s.clearSteps (Tracks::working, t);
                return synth.edited();
            }
            return show (second ? Screen::save : Screen::load);
        case clear:
            if (screen == Screen::songParts && ! second)
            {
                synth.memory().clearSong (std::max (0, choiceOf ("song") - 1));
                return synth.edited();
            }
            return show (second ? Screen::song : Screen::clear);
        case page:
        {
            if (second)
                return show (Screen::length);
            const bool allFour = screen == Screen::load || screen == Screen::save || screen == Screen::length || screen == Screen::songParts;
            const int pages = allFour ? 4 : (s.setting (Tracks::working, track(), trackLength) + stepsPerPage - 1) / stepsPerPage;
            setChoice ("page", (pageNow() + 1) % pages);
            held = -1;
            return;
        }
        case stop:
            if (! second)
                return synth.stopPressed();
            if (screen != Screen::songParts)
                return extend();
            if (const int song = std::max (0, choiceOf ("song") - 1); true)
                synth.memory().setLoops (song, ! synth.memory().loops (song));
            return synth.edited();
        case play:
            if (second)
                return show (Screen::division);
            return synth.playPressed();
        case record:
            if (second)
                return show (Screen::channel);
            return toggle ("record");
        default: return pressDrum (key - firstDrum, second);
    }
}

void BoomChickEditor::pressDrum (int drum, bool secondary)
{
    auto& s = synth.sequences();
    if (secondary)
        return toggle (muteId (drum));
    if (screen == Screen::clear)
    {
        s.clearSteps (Tracks::working, drum);
        return synth.edited();
    }
    if (screen == Screen::copy)
    {
        copyStep = -1;
        if (copyDrum < 0)
            copyDrum = drum;
        else
        {
            s.copyTrack (Tracks::working, copyDrum, Tracks::working, drum);
            synth.edited();
            show (Screen::steps);
        }
        return;
    }
    if (choiceOf ("live") != 0)
        synth.hitDrum (drum);
    if (screen == Screen::rolls && choiceOf ("live") != 0)
        synth.memory().rolledTracks.fetch_xor (1u << drum);
    setChoice ("track", drum);
    held = -1;
    if (screen != Screen::length && firstStep() >= s.setting (Tracks::working, drum, trackLength))
        setChoice ("page", 0);
}

void BoomChickEditor::pressStep (int key, bool secondary)
{
    auto& s = synth.sequences();
    auto& m = synth.memory();
    if (std::exchange (editArmed, false))
        return pressStepAfterEdit (key);
    const int step = firstStep() + key, t = track();
    if (range())
    {
        const auto r = *range();
        const int to = juce::jlimit (r.least, r.most, key + 1);
        return setValue (valueNow() == to && r.least == 0 && screen != Screen::euclidean ? 0 : to);
    }
    switch (screen)
    {
        case Screen::load:
            setChoice ("song", 0);
            setChoice ("sequence", step);
            synth.load (step); // also the one chosen already, as it was saved
            return show (Screen::steps);
        case Screen::save:
            s.copy (Tracks::working, step);
            synth.edited();
            return show (Screen::steps);
        case Screen::song:
            if (secondary)
            {
                setChoice ("song", key + 1);
                screen = Screen::songParts;
                return;
            }
            return setChoice ("song", choiceOf ("song") == key + 1 ? 0 : key + 1);
        case Screen::songParts:
            if (const int song = std::max (0, choiceOf ("song") - 1), n = m.songParts (song); n < songLength)
                m.setPart (song, n, step);
            return synth.edited();
        case Screen::length:
            s.setSetting (Tracks::working, t, trackLength, step + 1);
            return synth.edited();
        case Screen::clear:
            s.setStep (Tracks::working, t, step, {});
            return synth.edited();
        case Screen::copy:
            copyDrum = -1;
            if (copyStep < 0)
                copyStep = step;
            else
            {
                s.setStep (Tracks::working, t, step, s.step (Tracks::working, t, copyStep));
                synth.edited();
                show (Screen::steps);
            }
            return;
        default: break;
    }
    if (step >= s.setting (Tracks::working, t, trackLength))
        return;
    auto now = s.step (Tracks::working, t, step);
    if (secondary || ((screen == Screen::rolls || screen == Screen::chances) && now.on))
    {
        held = held == step ? -1 : step;
        return;
    }
    now = now.on ? TrackStep {} : TrackStep { true };
    s.setStep (Tracks::working, t, step, now);
    if (screen == Screen::rolls || screen == Screen::chances)
        held = step;
    synth.edited();
}

void BoomChickEditor::pressStepAfterEdit (int key)
{
    switch (key)
    {
        case 0:  return show (Screen::human);
        case 1:  return show (Screen::swing);
        case 2:  return show (Screen::quantize);
        case 4:  return show (Screen::wave1);
        case 5:  return show (Screen::wave2);
        case 6:  return show (Screen::openHat);
        case 9:  return show (Screen::makeBeat);
        case 10: return show (Screen::euclidean);
        case 12: return tap();
        case 13: return setChoice ("hostSync", 0);
        case 14: return setChoice ("hostSync", 1);
        default: return;
    }
}

// Twice as long, the new half playing what is there.
void BoomChickEditor::extend()
{
    auto& s = synth.sequences();
    const int t = track(), length = s.setting (Tracks::working, t, trackLength), to = std::min (2 * length, Tracks::maxSteps);
    for (int i = length; i < to; ++i)
        s.setStep (Tracks::working, t, i, s.step (Tracks::working, t, i - length));
    s.setSetting (Tracks::working, t, trackLength, to);
    synth.edited();
}

void BoomChickEditor::tap()
{
    editArmed = true; // so that tapping goes on
    if (synth.followedTempo() > 0.0) // the DAW's: its own must not move unseen
        return;
    const auto now = juce::Time::getMillisecondCounter();
    if (! taps.empty() && now - taps.back() > 1500)
        taps.clear();
    taps.push_back (now);
    if (taps.size() > 5)
        taps.erase (taps.begin());
    if (taps.size() >= 2)
    {
        const float beat = (float) (taps.back() - taps.front()) / (float) (taps.size() - 1);
        auto* p = parameter (knobSpecs[tempo].id);
        p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (knobSpecs[tempo].min, knobSpecs[tempo].max, 60000.0f / std::max (beat, 1.0f))));
    }
}

// ---- The screens that set one number

std::optional<BoomChickEditor::Range> BoomChickEditor::range() const
{
    switch (screen)
    {
        case Screen::human: case Screen::swing: case Screen::quantize: return Range { 0, 16 };
        case Screen::wave1: case Screen::wave2:                        return Range { 1, numFmWaves };
        case Screen::openHat: case Screen::makeBeat:                   return Range { 1, 16 };
        case Screen::euclidean:                                        return Range { 0, 16 };
        case Screen::division: case Screen::channel:                   return Range { 1, 16 };
        default:                                                       return {};
    }
}

int BoomChickEditor::valueNow() const
{
    const auto ofTrack = [this] (TrackSetting which) { return synth.sequences().setting (Tracks::working, track(), which); };
    switch (screen)
    {
        case Screen::human:     return ofTrack (trackHuman);
        case Screen::swing:     return ofTrack (trackSwing);
        case Screen::quantize:  return ofTrack (trackQuantize);
        case Screen::division:  return ofTrack (trackDivision);
        case Screen::length:    return ofTrack (trackLength);
        case Screen::wave1:     return choiceOf ("drum1Wave") + 1;
        case Screen::wave2:     return choiceOf ("drum2Wave") + 1;
        case Screen::openHat:   return 1 + juce::roundToInt (15.0f * parameter (knobSpecs[openLength].id)->getValue());
        case Screen::channel:   return synth.memory().channels[track()].load();
        case Screen::makeBeat:  return beatShown;
        case Screen::euclidean: return hitsShown;
        default:                return 0;
    }
}

void BoomChickEditor::setValue (int v)
{
    const auto ofTrack = [&] (TrackSetting which) { synth.sequences().setSetting (Tracks::working, track(), which, v); synth.edited(); };
    switch (screen)
    {
        case Screen::human:     return ofTrack (trackHuman);
        case Screen::swing:     return ofTrack (trackSwing);
        case Screen::quantize:  return ofTrack (trackQuantize);
        case Screen::division:  return ofTrack (trackDivision);
        case Screen::length:    return ofTrack (trackLength);
        case Screen::wave1:     return setChoice ("drum1Wave", v - 1);
        case Screen::wave2:     return setChoice ("drum2Wave", v - 1);
        case Screen::openHat:   parameter (knobSpecs[openLength].id)->setValueNotifyingHost ((float) (v - 1) / 15.0f); return;
        case Screen::channel:   synth.memory().channels[track()] = v; return synth.edited();
        case Screen::makeBeat:  return makeBeat (v);
        case Screen::euclidean: return makeEuclid (v);
        default:                return;
    }
}

void BoomChickEditor::turnValue (int by)
{
    valueAngle += 0.26f * (float) by;
    value->setLine (valueAngle);
    if (held >= 0 || screen == Screen::rolls || screen == Screen::chances)
        turnHeld (by);
    else if (screen == Screen::length)
        setValue (juce::jlimit (1, (int) Tracks::maxSteps, valueNow() + by));
    else if (const auto r = range())
    {
        if (const int to = juce::jlimit (r->least, r->most, valueNow() + by); to != valueNow())
            setValue (to);
    }
    refresh();
    status.show (valueHint());
}

// VALUE on a held step: when it sounds, how often it rolls or how likely it is. With none held, what ROLL and CHANCE do live.
void BoomChickEditor::turnHeld (int by)
{
    auto& s = synth.sequences();
    auto& m = synth.memory();
    if (held < 0)
    {
        if (screen == Screen::rolls)
            m.rolls = juce::jlimit (1, 8, m.rolls.load() + by);
        else
            m.chance = juce::jlimit (0, TrackChance::count - 1, m.chance.load() + by);
        return synth.edited();
    }
    auto now = s.step (Tracks::working, track(), held);
    now.on = true;
    if (screen == Screen::rolls)
        now.rolls = juce::jlimit (1, 8, now.rolls + by);
    else if (screen == Screen::chances)
        now.chance = juce::jlimit (0, TrackChance::count - 1, now.chance + by);
    else
        now.shift = juce::jlimit (-0.5f, 0.5f, now.shift + 0.02f * (float) by);
    s.setStep (Tracks::working, track(), held, now);
    synth.edited();
}

// ---- Beats made up by the machine: kept while REC is lit or it is stopped, played once round otherwise

void BoomChickEditor::makeBeat (int which)
{
    beatShown = which;
    auto& s = synth.sequences();
    s.copy (Tracks::working, Tracks::spare);
    const auto feel = (BeatFeel) ((which - 1) / 4);
    const float fullness = (float) ((which - 1) % 4) / 3.0f;
    constexpr BeatRole roles[numTracks] = { BeatRole::kick, BeatRole::snare, BeatRole::low, BeatRole::high, BeatRole::closedHat, BeatRole::openHat };
    ++seed;
    std::uint64_t open = 0;
    for (int t = numTracks - 1; t >= 0; --t)
    {
        const int length = s.setting (Tracks::working, t, trackLength);
        auto hits = omega::makeBeat (roles[t], feel, fullness, length, seed);
        if (t == openTrack)
            open = hits;
        if (t == closedTrack && length == s.setting (Tracks::working, openTrack, trackLength))
            hits &= ~open; // it would cut the open one off
        for (int i = 0; i < Tracks::maxSteps; ++i)
            s.setStep (Tracks::spare, t, i, { i < length && (hits >> i & 1u) != 0 });
    }
    synth.fill (BoomChickMemory::allTracks, choiceOf ("record") != 0 || ! synth.runIsOn());
    synth.edited();
}

void BoomChickEditor::makeEuclid (int hits)
{
    hitsShown = hits;
    auto& s = synth.sequences();
    const int t = track(), length = s.setting (Tracks::working, t, trackLength);
    const auto spread = euclid (hits, length);
    s.copy (Tracks::working, Tracks::spare);
    for (int i = 0; i < Tracks::maxSteps; ++i)
        s.setStep (Tracks::spare, t, i, { i < length && (spread >> i & 1u) != 0 });
    synth.fill (1u << t, choiceOf ("record") != 0 || ! synth.runIsOn());
    synth.edited();
}

// ---- What the panel says

juce::String BoomChickEditor::upperHint (int key) const
{
    const bool isLive = choiceOf ("live") != 0;
    const auto drum = juce::String (trackNames[juce::jlimit (0, numTracks - 1, key - firstDrum)]).toUpperCase();
    const auto chosen = juce::String (trackNames[track()]);
    juce::StringArray rolling;
    for (int t = 0; t < numTracks; ++t)
        if ((synth.memory().rolledTracks.load() >> t & 1u) != 0)
            rolling.add (trackNames[t]);
    const auto rolled = rolling.isEmpty() ? juce::String ("no drums") : rolling.joinIntoString (", ");
    switch (key)
    {
        case edit:     return juce::String ("EDIT:  the next key does what is printed under it in red. A right-click on an upper key does the same in one go");
        case stepMode: return "STEP:  back to the steps: the keys below switch the chosen drum's steps. With EDIT: every drum silent, or every drum heard";
        case live:     return "LIVE:  the drum keys play the drums, and REC writes them down as played. With EDIT, COPY: a drum's or a step's key, then the one it goes to";
        case roll:     return isLive ? juce::String ("ROLL:  while it is held, ") + rolled + " roll. To choose others: STEP, ROLL, LIVE, then their keys. With EDIT, CHANCE: while it is held, some hits are left out"
                                     : juce::String ("ROLL:  how many times a step sounds; choose a step, then turn VALUE. With EDIT, CHANCE: how often a step plays");
        case seq:      return screen == Screen::clear ? juce::String ("empties every drum's steps") : "SEQ:  now sequence " + juce::String (choiceOf ("sequence") + 1) + "  |  then a key for one of the 64, 16 to a page. With EDIT, SAVE: keeps this one there";
        case clear:    return screen == Screen::songParts ? juce::String ("empties the song") : juce::String ("CLEAR:  then a step's or a drum's key, or SEQ for everything. With EDIT, SONG");
        case page:     return "PAGE:  the next sixteen steps. With EDIT, LENGTH: a key for the last step of " + chosen;
        case stop:     return screen == Screen::songParts ? juce::String ("STOP. With EDIT:  the song goes round, or plays once") : juce::String ("STOP:  drops out, counting on unheard; again, stops. With EDIT, EXTEND: ") + chosen + " gets twice as long, playing the same again";
        case play:     return synth.isDroppedOut() ? juce::String ("PLAY:  comes back in on step 1; twice, at once") : juce::String ("PLAY:  starts from step 1. In a DAW it plays while the song does. With EDIT, DIVISION: ") + chosen + " runs so many times slower";
        case record:   return "REC:  writes down what you play live, and keeps the beats made by GEN SEQ and EUCLID. With EDIT: the MIDI channel " + chosen + " is sent on";
        default:       return drum + ":  " + (isLive ? "plays it" : "shows its steps") + ". With EDIT, or a right-click: " + (choiceOf (muteId (key - firstDrum)) != 0 ? "lets it be heard again" : "silences its sequence");
    }
}

juce::String BoomChickEditor::stepHint (int key) const
{
    const auto drum = juce::String (trackNames[track()]);
    const int step = firstStep() + key;
    if (editArmed)
        switch (key)
        {
            case 0:  return "HUMAN:  how loosely " + drum + " keeps time";
            case 1:  return "SWING:  how late every second step of " + drum + " comes";
            case 2:  return "QUANTIZE:  pulls the shifted steps of " + drum + " back to the beat";
            case 4:  return "D1 WAVE:  what bends Drum 1: triangle, saw, square, noise, and the first three with noise";
            case 5:  return "D2 WAVE:  what bends Drum 2: triangle, saw, square, noise, and the first three with noise";
            case 6:  return "OH LENGTH:  how long the open hat stays open";
            case 9:  return "GEN SEQ:  makes up a beat: keys 1 to 4 straight, 5 to 8 off the beat, 9 to 12 odd, 13 to 16 in threes, fives and sevens, each fuller than the last";
            case 10: return "EUCLID:  spreads so many hits evenly over the steps of " + drum;
            case 12: return "TAP:  the tempo, by tapping";
            case 13: return "INT CLOCK:  its own TEMPO knob";
            case 14: return "MIDI CLOCK:  the DAW's tempo and place in the song, or a MIDI clock";
            case 15: return "EXT CLOCK:  put a cable in CLOCK, and it moves a step at each pulse";
            default: return "nothing is printed under this key";
        }
    if (const auto r = range())
        return valueHint();
    switch (screen)
    {
        case Screen::load:      return "SEQUENCE " + juce::String (step + 1) + (synth.sequences().isUsed (step) ? "" : " (empty)") + ":  plays it, from when this one comes round. PAGE for sixteen more";
        case Screen::save:      return "keeps this sequence as number " + juce::String (step + 1) + (synth.sequences().isUsed (step) ? ", over the one there" : "");
        case Screen::song:      return "SONG " + juce::String (key + 1) + ":  " + juce::String (synth.memory().songParts (key)) + " sequences long  |  plays it, or the sequence again. Right-click to put it together";
        case Screen::songParts: return "SONG " + juce::String (choiceOf ("song")) + ":  adds sequence " + juce::String (step + 1) + " to its end. CLEAR empties it, STEP is done";
        case Screen::length:    return valueHint();
        case Screen::clear:     return "empties step " + juce::String (step + 1) + " of " + drum;
        case Screen::copy:      return copyStep < 0 ? "copies step " + juce::String (step + 1) + " of " + drum : "step " + juce::String (copyStep + 1) + " goes here";
        case Screen::rolls:     return valueHint();
        case Screen::chances:   return valueHint();
        default: break;
    }
    return "STEP " + juce::String (step + 1) + " of " + drum + ":  on or off. Right-click to hold it: VALUE then makes it early or late";
}

juce::String BoomChickEditor::valueHint() const
{
    const auto drum = juce::String (trackNames[track()]);
    const int v = valueNow();
    if (held >= 0 || screen == Screen::rolls || screen == Screen::chances)
    {
        const auto s = synth.sequences().step (Tracks::working, track(), std::max (0, held));
        const auto which = "STEP " + juce::String (held + 1) + " of " + drum + ":  ";
        if (screen == Screen::rolls)
            return held >= 0 ? which + (s.rolls == 1 ? juce::String ("once") : juce::String (s.rolls) + " times") : "LIVE ROLL:  " + juce::String (synth.memory().rolls.load()) + " a step  |  or choose a step first";
        if (screen == Screen::chances)
            return held >= 0 ? which + chanceText (s.chance) : "LIVE CHANCE:  " + chanceText (synth.memory().chance.load()) + "  |  or choose a step first";
        const int percentOff = juce::roundToInt (100.0f * s.shift);
        return which + (percentOff == 0 ? juce::String ("on its place") : juce::String (std::abs (percentOff)) + "% of a step " + (percentOff < 0 ? "early" : "late"));
    }
    switch (screen)
    {
        case Screen::human:     return "HUMAN, " + drum + ":  " + percent (v);
        case Screen::swing:     return "SWING, " + drum + ":  " + percent (v);
        case Screen::quantize:  return "QUANTIZE, " + drum + ":  " + percent (v);
        case Screen::division:  return "DIVISION, " + drum + ":  a step every " + (v == 1 ? juce::String ("clock") : juce::String (v) + " clocks");
        case Screen::length:    return "LENGTH, " + drum + ":  " + juce::String (v) + " steps. PAGE for more than sixteen";
        case Screen::wave1:
        case Screen::wave2:     return parameter (screen == Screen::wave1 ? "drum1Wave" : "drum2Wave")->getName (64).toUpperCase() + ":  " + parameter (screen == Screen::wave1 ? "drum1Wave" : "drum2Wave")->getCurrentValueAsText();
        case Screen::openHat:   return "OPEN HAT LENGTH:  " + parameter (knobSpecs[openLength].id)->getCurrentValueAsText();
        case Screen::channel:   return "MIDI CHANNEL, " + drum + ":  sent on channel " + juce::String (v) + ". Notes are heard on any channel";
        case Screen::makeBeat:  return "GEN SEQ:  a new beat at each press, straight to odd. REC keeps it; otherwise it is a fill, once round";
        case Screen::euclidean: return "EUCLID, " + drum + ":  " + juce::String (v) + " hits, spread evenly. REC keeps them; otherwise it is a fill, once round";
        default:                return "VALUE:  for what the keys are set to. Right-click a step to hold it, and this makes it early or late";
    }
}

std::uint32_t BoomChickEditor::stepLights() const
{
    const auto& s = synth.sequences();
    const int t = track(), first = firstStep(), length = s.setting (Tracks::working, t, trackLength);
    std::uint32_t lights = 0;
    const auto light = [&lights] (int i, bool on) { lights |= on ? 1u << i : 0u; };
    if (range())
    {
        const bool isBar = screen == Screen::human || screen == Screen::swing || screen == Screen::quantize || screen == Screen::openHat || screen == Screen::euclidean;
        for (int i = 0; i < 16; ++i)
            light (i, isBar ? i < valueNow() : i + 1 == valueNow());
        return lights;
    }
    for (int i = 0; i < 16; ++i)
    {
        const int step = first + i;
        switch (screen)
        {
            case Screen::load:
            case Screen::save:   light (i, s.isUsed (step) || step == choiceOf ("sequence")); break;
            case Screen::song:   light (i, synth.memory().songParts (i) > 0 || choiceOf ("song") == i + 1); break;
            case Screen::songParts:
                for (int n = 0; n < synth.memory().songParts (std::max (0, choiceOf ("song") - 1)); ++n)
                    light (i, synth.memory().part (std::max (0, choiceOf ("song") - 1), n) == step);
                break;
            case Screen::length: light (i, step < length); break;
            default:             light (i, step < length && s.step (Tracks::working, t, step).on); break;
        }
    }
    // The step now playing shows against the others.
    if (const int now = synth.playingStep (t); now >= first && now < first + 16 && screen != Screen::load && screen != Screen::save && screen != Screen::song && screen != Screen::songParts && screen != Screen::length)
        lights ^= 1u << (now - first);
    return lights;
}

juce::Colour BoomChickEditor::restOf (int key) const
{
    const int drum = key - firstDrum;
    return drum >= 0 && drum < numTracks && choiceOf (muteId (drum)) != 0 ? keyMuted : keyRest;
}

void BoomChickEditor::refresh()
{
    if (stepKeys.back() == nullptr) // still being made
        return;
    const auto now = juce::Time::getMillisecondCounter();
    const auto struck = synth.takeStruck();
    const bool isLive = choiceOf ("live") != 0, blink = now / 250 % 2 == 0;
    for (int t = 0; t < numTracks; ++t)
    {
        if ((struck >> t & 1u) != 0)
            struckAt[(size_t) t] = now;
        const bool sounds = now - struckAt[(size_t) t] < 90;
        upperKeys[(size_t) (firstDrum + t)]->setLit (screen == Screen::copy && copyDrum == t ? blink : (t == track()) != sounds);
    }
    for (int i = 0; i < 16; ++i)
        if (const auto c = restOf (i); c != rests[(size_t) i])
        {
            rests[(size_t) i] = c;
            upperKeys[(size_t) i]->setRestColour (c);
        }
    upperKeys[edit]->setLit (editArmed);
    tempoKnob->setFine (editArmed);
    upperKeys[stepMode]->setLit (screen != Screen::steps ? blink : ! isLive);
    upperKeys[live]->setLit (isLive);
    upperKeys[roll]->setLit (screen == Screen::rolls || screen == Screen::chances || choiceOf ("roll") != 0 || choiceOf ("chance") != 0);
    upperKeys[seq]->setLit (screen == Screen::load || screen == Screen::save);
    upperKeys[clear]->setLit (screen == Screen::clear || screen == Screen::song || screen == Screen::songParts || (choiceOf ("song") != 0 && blink));
    upperKeys[page]->setLit (screen == Screen::length);
    const bool plays = synth.runIsOn(), out = synth.isDroppedOut();
    upperKeys[stop]->setLit (! plays || (out && blink));
    upperKeys[play]->setLit (plays && ! (out && blink));
    upperKeys[record]->setLit (choiceOf ("record") != 0);

    const auto lights = stepLights();
    const int first = firstStep();
    for (int i = 0; i < 16; ++i)
        stepKeys[(size_t) i]->setLit (first + i == held || (screen == Screen::copy && first + i == copyStep) ? blink : (lights >> i & 1u) != 0);
}
} // namespace omega::boomchick
