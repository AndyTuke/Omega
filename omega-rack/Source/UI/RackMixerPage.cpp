#include "UI/RackMixerPage.h"

#include <UI/OmegaLookAndFeel.h>
#include <UI/PanelArt.h>
#include <UI/Theme.h>

#include <cmath>

namespace omega::rack
{
using namespace omega::ui;

namespace
{
constexpr int firstStrip = 88, stripPitch = 104, column = 26;
constexpr int faderX = -4, meterX = 32;       // from a strip's centre
constexpr int masterFaderX = 1260, masterMeterX = 1390, masterX = 1327;
constexpr int ceilingX = 1372, lampX = 1412;
constexpr int insertBand = 120;                // the height the insert effects take, under the names
constexpr int sendLabels = 62 + insertBand, sendKnobs = 90 + insertBand, panLabels = 120 + insertBand, panKnobs = 148 + insertBand;
constexpr int insertColumn = 32, insertKnob = 26, insertButtonY = 70, insertKnobs[] = { 112, 154 }; // the second row: knob 4 and ON
constexpr int faderTop = 196 + insertBand, faderFoot = 634, switchRow = 680; // the last two before the extra height
constexpr int stripsEnd = 692, effectsLine = 704, headingRow = 722, choiceRow = 764, effectLabelRow = 796, effectKnobRow = 830;
constexpr int stripKnob = 40, effectKnob = 48;
constexpr int modulationPlaces[] = { 98, 170, 242, 314 };
constexpr int timeKnobX = 478;

// The delay's rows of buttons on the places of the division list (RackProcessor); -1: there is none.
constexpr int divisionOf[3][7] = { { -1, 0, 2, 5, 8, 11, 13 }, { -1, -1, 4, 7, 10, 12, -1 }, { -1, -1, 1, 3, 6, 9, -1 } };
const char* const timeNames[] = { "FREE", "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" };

int stripX (int i) { return firstStrip + stripPitch * i + (i >= numSlots ? 16 : 0); } // the returns stand a little apart
} // namespace

RackMixerPage::RackMixerPage (RackProcessor& r, StatusBar& s)
    : rack (r), status (s), ownOutRow (r.hasOwnOutputs() ? 38 : 0), hasTempo (r.canHaveTempo()), ceilingLamp (colour::meterHigh)
{
    auto& mixer = rack.mixerForMeters();
    for (int n = 0; n < numSlots; ++n)
    {
        auto& strip = channels[(size_t) n];
        strip.x = stripX (n);
        const auto prefix = "mix." + juce::String (n + 1) + ".";
        placeKnob (prefix + "sendMod", strip.x - column, sendKnobs, stripKnob, &strip);
        placeKnob (prefix + "sendDelay", strip.x + column, sendKnobs, stripKnob, &strip);
        placeKnob (prefix + "sendReverb", strip.x - column, panKnobs, stripKnob, &strip);
        placeKnob (prefix + "pan", strip.x + column, panKnobs, stripKnob, &strip);
        addInsert (n, strip.x, &strip);
        addFader (strip, prefix + "level", strip.x + faderX);
        addMeter (&strip, "Channel " + juce::String (n + 1), mixer.channelPeaks[(size_t) n], strip.x + meterX, false);
        const auto button = [this, &strip] (LedButton& b, int x, int up)
        {
            strip.controls.push_back (&b);
            placeLater ([this, &b, x, up] { RackControls::place (b, x, switchRow - up + extra); });
        };
        button (controls.toggle (prefix + "mute", "MUTE", colour::muteLit), strip.x - column, ownOutRow);
        button (controls.toggle (prefix + "solo", "SOLO", colour::soloLit), strip.x + column, ownOutRow);
        if (rack.hasOwnOutputs())
            button (controls.ownOut (n), strip.x, 0);
    }

    const char* const returnNames[] = { "Mod", "Delay", "Reverb" };
    for (int i = 0; i < RackReturns::numReturns; ++i)
    {
        auto& strip = returnStrips[(size_t) i];
        const juce::String name (returnNames[i]);
        strip.x = stripX (numSlots + i);
        strip.name = name.toUpperCase() + " RETURN";
        const auto prefix = "return." + name.toLowerCase() + ".";
        if (i == RackReturns::modulation)
            placeKnob (prefix + "sendDelay", strip.x + column, sendKnobs, stripKnob, &strip);
        if (i != RackReturns::reverb)
            placeKnob (prefix + "sendReverb", strip.x - column, panKnobs, stripKnob, &strip);
        placeKnob (prefix + "pan", strip.x + column, panKnobs, stripKnob, &strip);
        addFader (strip, prefix + "level", strip.x + faderX);
        addMeter (&strip, name + " Return", mixer.returns.peaks[(size_t) i], strip.x + meterX, false);
        auto& mute = controls.toggle (prefix + "mute", "MUTE", colour::muteLit);
        placeLater ([this, &mute, x = strip.x] { RackControls::place (mute, x, switchRow - ownOutRow + extra); });
    }

    addInsert (numSlots, masterFaderX + 4, nullptr);
    addInsert (numSlots + 1, masterMeterX, nullptr);
    Strip master;
    addFader (master, "master.level", masterFaderX);
    addMeter (nullptr, "Master", mixer.masterPeak, masterMeterX, true);
    auto& ceiling = controls.button ("CEILING", colour::accent);
    ceiling.setHint ([this] {
        const bool on = controls.value ("master.ceiling") > 0.5f;
        return "Master Ceiling:  " + juce::String (! on ? "Off  |  click to stop loud peaks going over"
                                                   : lampLit ? "On, holding peaks down  |  turn the master down if the lamp stays lit"
                                                             : "On  |  click to switch");
    }, &status);
    ceiling.onDown = [this] (bool) { controls.set ("master.ceiling", controls.value ("master.ceiling") > 0.5f ? 0.0f : 1.0f); };
    controls.watch ("master.ceiling", [&ceiling] (float v) { ceiling.setLit (v > 0.5f); });
    addAndMakeVisible (ceilingLamp);
    placeLater ([this, &ceiling] {
        const int y = switchRow - ownOutRow + extra;
        RackControls::place (ceiling, ceilingX, y);
        ceilingLamp.setBounds (IndicatorLight::boundsFor ({ lampX, y }, 10));
    });

    addEffects();
    setSize (size::panelWidth, leastHeight);
    refresh();
}

// ---------------------------------------------------------------- Parts of a strip

void RackMixerPage::placeKnob (const juce::String& id, int x, int y, int diameter, Strip* strip)
{
    auto& k = controls.knob (id);
    if (strip != nullptr)
        strip->controls.push_back (&k);
    k.setBounds (PanelKnob::boundsFor ({ x, y }, diameter));
}

void RackMixerPage::addFader (Strip& strip, const juce::String& id, int x)
{
    auto& f = controls.knob (id, PanelKnob::Kind::faderUp);
    f.setBody (OmegaLookAndFeel::Body::chrome);
    strip.controls.push_back (&f);
    placeLater ([this, &f, x] {
        const int room = OmegaLookAndFeel::faderCapRoom (size::chromeFaderCapAlong), foot = faderFoot - ownOutRow + extra;
        f.setBounds (x - size::chromeFaderWidth / 2, faderTop - room, size::chromeFaderWidth, foot - faderTop + 2 * room);
    });
}

void RackMixerPage::addMeter (Strip* strip, const juce::String& name, omega::PeakHold& peaks, int x, bool wide)
{
    auto* law = controls.parameter ("master.level"); // every fader's: 0 on the fader is 0 on the meter
    meters.push_back (std::make_unique<LevelMeter> (status, name,
        [&peaks] { const float left = peaks.takeLeft(); return LevelMeter::Peaks { left, peaks.takeRight() }; },
        [law] (float dB) { return law->convertTo0to1 (juce::jlimit (RackMixer::kSilentDb, 6.0f, dB)); }, wide));
    auto& m = *meters.back();
    addAndMakeVisible (m);
    if (strip != nullptr)
        strip->controls.push_back (&m);
    placeLater ([this, &m, x, wide] { m.setBounds (LevelMeter::boundsFor (x, faderTop, faderFoot - ownOutRow + extra, wide)); });
}

// ---------------------------------------------------------------- The insert effects

void RackMixerPage::addInsert (int number, int x, Strip* strip)
{
    inserts.push_back (std::make_unique<InsertBlock>());
    auto& b = *inserts.back();
    b.number = number;
    b.x = x;
    b.strip = strip;
    const auto prefix = RackProcessor::insertPrefix (number);

    b.choose = std::make_unique<BarButton> (juce::String(), status);
    b.choose->setBounds (x - 46, insertButtonY - 11, 92, 22);
    b.choose->onClick = [this, &b] { chooseInsert (b); };
    b.choose->setHint ([this, &b] { return RackProcessor::insertName (b.number) + ":  " + omega::insertType (b.type).name + "  |  click for the list of effects"; });
    addAndMakeVisible (*b.choose);

    for (int k = 0; k < (int) b.knobs.size(); ++k)
    {
        const auto id = prefix + "Knob" + juce::String (k + 1);
        auto& knob = controls.knob (id);
        b.knobs[(size_t) k] = &knob;
        knob.setBounds (PanelKnob::boundsFor ({ x + (k % 3 - 1) * insertColumn, insertKnobs[k / 3] }, insertKnob));
        // What it is called, and its value, are the effect's.
        knob.setDescription ([this, &b, k, id] {
            const auto& type = omega::insertType (b.type);
            const auto& is = type.knobs[k];
            const float v = is.valueAt (controls.value (id));
            const auto place = b.strip != nullptr ? "Channel " + juce::String (b.number + 1) : "Master " + juce::String (b.number - numSlots + 1);
            const float range = is.to - is.from;
            const auto text = is.choices != nullptr ? juce::String (is.choices[juce::roundToInt (v)])
                                                    : juce::String (v, std::abs (v) >= 100.0f || range >= 1000.0f && std::abs (v) >= 20.0f ? 0 : 1) + " " + is.unit;
            return place + " " + type.name + " " + is.name + ":  " + text;
        });
        if (strip != nullptr)
            strip->controls.push_back (&knob);
    }
    b.on = &controls.toggle (prefix + "On", "ON", colour::accent);
    RackControls::place (*b.on, x + insertColumn, insertKnobs[1], 30);
    if (strip != nullptr)
    {
        strip->controls.push_back (b.choose.get());
        strip->controls.push_back (b.on);
    }
    controls.watch (prefix + "Type", [this, &b] (float v) { showInsert (b, juce::roundToInt (v)); });
}

void RackMixerPage::showInsert (InsertBlock& b, int type)
{
    // A host can ask for a type a channel does not take; it does nothing there, so it shows as none.
    b.type = type > 0 && type < omega::numInsertTypes && (b.strip == nullptr || ! omega::insertType (type).mainOnly) ? type : 0;
    const auto& is = omega::insertType (b.type);
    b.choose->setText (is.shown);
    for (size_t k = 0; k < b.knobs.size(); ++k)
    {
        const bool used = is.knobs[k].label != nullptr;
        b.knobs[k]->setVisible (used);
        if (used)
            b.knobs[k]->setStandard (is.knobs[k].placeOf (is.knobs[k].standard));
    }
    b.on->setVisible (b.type > 0);
    repaint();
}

// Every effect, in a column for each kind.
void RackMixerPage::chooseInsert (InsertBlock& b)
{
    juce::PopupMenu menu;
    menu.addItem (1, "None", true, b.type == 0);
    const char* const headings[omega::InsertType::numKinds] = { "Level", "Colour", "Movement", "Pitch" };
    for (int kind = 0; kind < omega::InsertType::numKinds; ++kind)
    {
        if (kind > 0)
            menu.addColumnBreak();
        menu.addSectionHeader (headings[kind]);
        for (int t = 1; t < omega::numInsertTypes; ++t)
            if (const auto& type = omega::insertType (t); type.kind == kind && (b.strip == nullptr || ! type.mainOnly))
                menu.addItem (t + 1, type.name, true, t == b.type);
    }
    juce::Component::SafePointer<RackMixerPage> safe (this); // the window can close while the list is open
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (b.choose.get()), [safe, &b] (int result)
    {
        if (safe != nullptr && result > 0)
            safe->pickInsert (b, result - 1);
    });
}

void RackMixerPage::pickInsert (InsertBlock& b, int type)
{
    if (type == b.type)
        return;
    // The type first: the sound of the old one fades with its own settings.
    const auto prefix = RackProcessor::insertPrefix (b.number);
    controls.set (prefix + "Type", (float) type);
    if (type == 0)
        return;
    for (int k = 0; k < omega::InsertEffect::numKnobs; ++k)
        if (const auto& knob = omega::insertType (type).knobs[k]; knob.label != nullptr)
            controls.set (prefix + "Knob" + juce::String (k + 1), knob.placeOf (knob.standard));
    controls.set (prefix + "On", 1.0f);
}

// ---------------------------------------------------------------- The effects

// A row of buttons of which one is lit. Clicking that one does nothing; the wheel steps along the row.
void RackMixerPage::addSet (std::vector<LedButton*>& set, const juce::StringArray& labels, std::vector<int> places, int buttonWidth,
                            std::function<int()> current, std::function<void (int)> pick, std::function<juce::String (int)> hint)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto& b = controls.button (labels[i], colour::accent);
        set.push_back (&b);
        b.setHint ([hint, i] { return hint (i); }, &status);
        b.onDown = [current, pick, i] (bool) { if (current() != i) pick (i); };
        b.onWheel = [current, pick, last = labels.size() - 1] (int direction)
        {
            const int now = current(), next = juce::jlimit (0, last, now + direction);
            if (next != now)
                pick (next);
        };
        placeLater ([this, &b, x = places[(size_t) i], buttonWidth] { RackControls::place (b, x, choiceRow + extra, buttonWidth); });
    }
}

void RackMixerPage::addEffects()
{
    const auto effectKnobAt = [this] (const juce::String& id, int x) -> PanelKnob&
    {
        auto& k = controls.knob (id);
        placeLater ([this, &k, x] { k.setBounds (PanelKnob::boundsFor ({ x, effectKnobRow + extra }, effectKnob)); });
        return k;
    };
    const auto typeHint = [this] (const char* id, const char* name, juce::StringArray types)
    {
        return [this, id, name, types] (int i)
        {
            const int now = juce::roundToInt (controls.value (id));
            return juce::String (name) + ":  " + types[juce::jlimit (0, types.size() - 1, now)] + (now == i ? juce::String() : "  |  click for " + types[i]);
        };
    };

    // MOD: its knobs take turns, whichever its type uses.
    for (const auto& [id, label] : { std::pair { "rate", "RATE" }, { "depth", "DEPTH" }, { "voices", "VOICES" }, { "stages", "STAGES" },
                                     { "time", "TIME" }, { "feedback", "FEEDBACK" }, { "spread", "SPREAD" } })
        modulationKnobs.push_back ({ id, label, &controls.knob ("return.mod." + juce::String (id)), -1 });
    placeLater ([this] {
        for (auto& k : modulationKnobs)
            if (k.place >= 0)
                k.knob->setBounds (PanelKnob::boundsFor ({ modulationPlaces[k.place], effectKnobRow + extra }, effectKnob));
    });
    addSet (modulationTypes, { "CHORUS", "FLANGER", "PHASER", "ECHO" }, { 116, 176, 236, 296 }, 50,
            [this] { return juce::roundToInt (controls.value ("return.mod.type")); }, [this] (int i) { pickModulationType (i); },
            typeHint ("return.mod.type", "Mod Type", { "Chorus", "Flanger", "Phaser", "Echo" }));
    controls.watch ("return.mod.type", [this] (float v) { showModulationType (juce::roundToInt (v)); });

    // DELAY
    addSet (delayTimes, juce::StringArray (timeNames, numTimes), { 410, 454, 498, 542, 586, 630, 674 }, 42,
            [this] { return delayTime(); }, [this] (int i) { pickDelayTime (i); },
            [this] (int i) { return "Delay Time:  " + delayText() + (i == delayTime() ? juce::String()
                                       : ! hasTempo ? juce::String ("  |  notes need a tempo, which only a DAW gives")
                                       : i == 0 ? juce::String ("  |  click to set it in milliseconds") : "  |  click for " + juce::String (timeNames[i]) + " notes"); });
    const auto feelButton = [this] (Feel feel, const char* label, const char* name, int x)
    {
        auto& b = controls.button (label, colour::accent);
        b.setHint ([this, feel, name] {
            const auto start = "Delay " + juce::String (name) + ":  ";
            if (! hasTempo)
                return start + "needs a tempo, which only a DAW gives";
            if (divisionOf[feel][delayTime()] < 0)
                return start + "only for 1/16 to 1/2";
            return start + (delayFeel() == feel ? "On" : "Off") + "  |  click to switch";
        }, &status);
        b.onDown = [this, feel] (bool) { pickDelayFeel (feel); };
        placeLater ([this, &b, x] { RackControls::place (b, x, choiceRow + extra); });
        return &b;
    };
    dottedButton = feelButton (dotted, "DOTTED", "Dotted", 730);
    tripletButton = feelButton (triplet, "TRIPLET", "Triplet", 784);
    auto& pingPong = controls.toggle ("return.delay.pingPong", "PING-PONG", colour::accent);
    placeLater ([this, &pingPong] { RackControls::place (pingPong, 856, choiceRow + extra, 64); });
    delayTimeKnob = &effectKnobAt ("return.delay.time", timeKnobX);
    delayTimeKnob->setNote ([this] { return delayTime() == 0 ? juce::String() : "used when there is no tempo; the delay is at " + delayText(); });
    effectKnobAt ("return.delay.feedback", 562);
    effectKnobAt ("return.delay.spread", 646);
    effectKnobAt ("return.delay.tone", 730);
    effectKnobAt ("return.delay.dirt", 814);
    controls.watch ("return.delay.sync", [this] (float) { showDelay(); });
    controls.watch ("return.delay.division", [this] (float) { showDelay(); });

    // REVERB
    addSet (reverbTypes, { "ROOM", "HALL", "PLATE", "SPRING" }, { 1100, 1160, 1220, 1280 }, 50,
            [this] { return juce::roundToInt (controls.value ("return.reverb.type")); }, [this] (int i) { pickReverbType (i); },
            typeHint ("return.reverb.type", "Reverb Type", { "Room", "Hall", "Plate", "Spring" }));
    int x = 974;
    for (const auto& [id, value] : reverbStart (0))
    {
        reverbKnobs.push_back (&effectKnobAt (id, x));
        x += 72;
    }
    controls.watch ("return.reverb.type", [this] (float v) {
        const int type = juce::roundToInt (v);
        for (size_t i = 0; i < reverbTypes.size(); ++i)
            reverbTypes[i]->setLit ((int) i == type);
        // A double-click goes to where this type starts.
        const auto start = reverbStart (type);
        for (size_t i = 0; i < reverbKnobs.size(); ++i)
            reverbKnobs[i]->setStandard (start[i].second);
    });
}

void RackMixerPage::showModulationType (int type)
{
    static const juce::StringArray used[] = { { "rate", "depth", "voices", "spread" }, { "rate", "depth", "feedback" },
                                              { "rate", "depth", "stages", "feedback" }, { "time", "feedback", "spread" } };
    type = juce::jlimit (0, (int) std::size (used) - 1, type);
    for (size_t i = 0; i < modulationTypes.size(); ++i)
        modulationTypes[i]->setLit ((int) i == type);
    for (auto& k : modulationKnobs)
    {
        k.place = used[type].indexOf (k.id);
        k.knob->setVisible (k.place >= 0);
    }
    const auto s = omega::ModulationEffect::startingSettings (type);
    const std::pair<const char*, double> standards[] = { { "rate", s.rate }, { "depth", s.depth * 100.0 }, { "feedback", s.feedback * 100.0 }, { "spread", s.spread * 100.0 },
                                                         { "voices", s.voices }, { "stages", s.stages }, { "time", s.timeMs } };
    for (auto& k : modulationKnobs)
        for (const auto& [id, value] : standards)
            if (k.id == id)
                k.knob->setStandard (value);
    resized();
    repaint();
}

void RackMixerPage::pickModulationType (int type)
{
    const auto s = omega::ModulationEffect::startingSettings (type);
    controls.set ("return.mod.type", (float) type);
    controls.set ("return.mod.rate", s.rate);
    controls.set ("return.mod.depth", s.depth * 100.0f);
    controls.set ("return.mod.feedback", s.feedback * 100.0f);
    controls.set ("return.mod.spread", s.spread * 100.0f);
    controls.set ("return.mod.voices", (float) s.voices);
    controls.set ("return.mod.stages", (float) s.stages);
    controls.set ("return.mod.time", s.timeMs);
}

// Where a reverb type's knobs start, in the order they stand on the page.
std::array<std::pair<const char*, float>, 7> RackMixerPage::reverbStart (int type)
{
    const auto s = omega::Reverb::startingSettings (type);
    return { { { "return.reverb.size", s.size * 100.0f }, { "return.reverb.decay", s.decay }, { "return.reverb.preDelay", s.preDelayMs },
               { "return.reverb.diffusion", s.diffusion * 100.0f }, { "return.reverb.damp", s.damp * 100.0f },
               { "return.reverb.mod", s.mod * 100.0f }, { "return.reverb.dirt", s.dirt * 100.0f } } };
}

void RackMixerPage::pickReverbType (int type)
{
    controls.set ("return.reverb.type", (float) type);
    for (const auto& [id, value] : reverbStart (type))
        controls.set (id, value);
}

int RackMixerPage::delayTime() const
{
    if (! hasTempo || controls.value ("return.delay.sync") < 0.5f)
        return 0;
    const int division = juce::roundToInt (controls.value ("return.delay.division"));
    for (const auto& feel : divisionOf)
        for (int i = 1; i < numTimes; ++i)
            if (feel[i] == division)
                return i;
    return 0;
}

RackMixerPage::Feel RackMixerPage::delayFeel() const
{
    const int division = juce::roundToInt (controls.value ("return.delay.division"));
    for (const auto feel : { dotted, triplet })
        for (const int d : divisionOf[feel])
            if (d == division)
                return feel;
    return straight;
}

void RackMixerPage::pickDelayTime (int i)
{
    if (! hasTempo)
        return;
    if (i > 0)
    {
        const int kept = divisionOf[delayFeel()][i];
        controls.set ("return.delay.division", (float) (kept >= 0 ? kept : divisionOf[straight][i]));
    }
    controls.set ("return.delay.sync", i > 0 ? 1.0f : 0.0f);
}

void RackMixerPage::pickDelayFeel (Feel feel)
{
    const int time = delayTime();
    if (divisionOf[feel][time] >= 0)
        controls.set ("return.delay.division", (float) divisionOf[delayFeel() == feel ? straight : feel][time]);
}

void RackMixerPage::showDelay()
{
    const int time = delayTime();
    for (size_t i = 0; i < delayTimes.size(); ++i)
    {
        delayTimes[i]->setLit ((int) i == time);
        delayTimes[i]->setAlpha (hasTempo || i == 0 ? 1.0f : strength::emptyStrip);
    }
    for (const auto& [feel, button] : { std::pair { dotted, dottedButton }, { triplet, tripletButton } })
    {
        const bool works = divisionOf[feel][time] >= 0;
        button->setLit (works && delayFeel() == feel);
        button->setAlpha (works ? 1.0f : strength::emptyStrip);
    }
    delayTimeKnob->setAlpha (time == 0 ? 1.0f : strength::emptyStrip);
    repaint(); // the shadows, and TIME's name
}

juce::String RackMixerPage::delayText() const
{
    const int time = delayTime();
    if (time == 0)
        return "free, " + controls.parameter ("return.delay.time")->getCurrentValueAsText();
    const auto feel = delayFeel();
    return juce::String (timeNames[time]) + (feel == dotted ? " dotted" : feel == triplet ? " triplet" : "");
}

// ---------------------------------------------------------------- Layout and meters

void RackMixerPage::setRoom (int height)
{
    extra = juce::jlimit (0, mostExtra, height - leastHeight);
    setSize (size::panelWidth, leastHeight + extra);
}

void RackMixerPage::resized()
{
    for (auto& place : placers)
        place();
}

void RackMixerPage::refresh()
{
    const auto cables = rack.getCables();
    for (int n = 0; n < numSlots; ++n)
    {
        auto& strip = channels[(size_t) n];
        const auto jack = "out" + juce::String (n + 1); // "out1.2" is a second cable in OUT 1
        const bool patched = std::any_of (cables.begin(), cables.end(), [&jack] (const RackCable& c)
                                          { return c.toSlot == rackJacks && (c.toJack == jack || c.toJack.startsWith (jack + ".")); });
        const auto* p = rack.instrument (n);
        strip.name = p != nullptr ? panelName (p->getProductInfo()) : juce::String (patched ? "PATCHED" : "-");
        strip.empty = p == nullptr && ! patched;
        for (auto* c : strip.controls)
            c->setAlpha (strip.empty ? strength::emptyStrip : 1.0f);
    }
    repaint();
}

void RackMixerPage::setRunning (bool on)
{
    if (! on)
    {
        stopTimer();
        return;
    }
    for (auto& m : meters)
        m->restart();
    rack.mixerForMeters().takeCeilingHeld();
    lampLit = false;
    ceilingLamp.setLit (false);
    lastTick = juce::Time::getMillisecondCounter();
    startTimerHz (30);
}

void RackMixerPage::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();
    const double seconds = juce::jmin (0.25, (double) (now - lastTick) * 0.001);
    lastTick = now;
    for (auto& m : meters)
        m->advance (seconds);

    if (rack.mixerForMeters().takeCeilingHeld())
    {
        lampUntil = now + (juce::uint32) timing::ceilingLampMs;
        lampLit = true;
    }
    else if ((juce::int32) (now - lampUntil) >= 0)
        lampLit = false;
    lampLit = lampLit && controls.value ("master.ceiling") > 0.5f;
    ceilingLamp.setLit (lampLit);
}

int RackMixerPage::yOf (float dB) const
{
    const int foot = faderFoot - ownOutRow + extra;
    return foot - juce::roundToInt (controls.parameter ("master.level")->convertTo0to1 (dB) * (float) (foot - faderTop));
}

juce::StringArray RackMixerPage::overlaps() const
{
    juce::StringArray found;
    std::vector<juce::Rectangle<int>> faces;
    for (const auto* c : getChildren())
        if (c->isVisible())
        {
            const auto* b = dynamic_cast<const LedButton*> (c);
            const auto face = b != nullptr ? b->faceBounds() : c == &ceilingLamp ? ceilingLamp.faceBounds() : c->getBounds();
            for (const auto& other : faces)
                if (face.intersects (other))
                    found.add (face.toString() + " overlaps " + other.toString());
            if (! getLocalBounds().contains (face))
                found.add (face.toString() + " is outside the page");
            faces.push_back (face);
        }
    return found;
}

// ---------------------------------------------------------------- What is printed on the panel

// The marks beside a fader or a meter, and their numbers.
void RackMixerPage::paintScale (juce::Graphics& g, int tickLeft, int numbersRight, float alpha) const
{
    g.setFont (panelFont (size::mixerCaptionFont));
    for (const int dB : { 6, 0, 5, 10, 20, 30, 40, 60 }) // under 0, but for the first
    {
        const int y = yOf (dB == 6 ? 6.0f : (float) -dB);
        g.setColour ((dB == 0 ? colour::text : colour::textDim).withMultipliedAlpha (alpha));
        g.drawLine ((float) tickLeft, (float) y, (float) tickLeft + 7.0f, (float) y, dB == 0 ? size::scaleMark : size::scaleFine);
        const auto text = dB == 6 ? juce::String ("+6") : dB == 60 ? juce::String (juce::CharPointer_UTF8 ("\xe2\x88\x9e")) : juce::String (dB);
        g.drawText (text, numbersRight - 24, y - 7, 24, 14, juce::Justification::centredRight, false);
    }
}

void RackMixerPage::paint (juce::Graphics& g)
{
    OmegaLookAndFeel::drawPanelBackdrop (g, getWidth(), getHeight(), size::cheek);
    const int foot = faderFoot - ownOutRow + extra;
    const float stripsBottom = (float) (stripsEnd + extra);

    // The lines between the strips, and the longer ones between channels, returns and master.
    g.setColour (colour::knobRim);
    for (int i = 0; i < numSlots + RackReturns::numReturns - 1; ++i)
        if (i != numSlots - 1)
        {
            const float x = (float) (stripX (i) + stripPitch / 2);
            g.drawLine (x, 56.0f, x, stripsBottom, size::dividerWidth);
        }
    g.setColour (colour::text);
    for (const float x : { 876.0f, 1204.0f })
        g.drawLine (x, 30.0f, x, stripsBottom, size::dividerWidth);

    const auto label = [&g] (const char* text, int x, int y, float alpha = 1.0f)
    {
        g.setColour (colour::text.withMultipliedAlpha (alpha));
        printText (g, text, x, y, size::mixerLabelFont);
    };
    for (int n = 0; n < numSlots; ++n)
    {
        const auto& strip = channels[(size_t) n];
        const float alpha = strip.empty ? strength::emptyStrip : 1.0f;
        g.setColour (colour::text);
        g.setFont (panelFont (size::railNumberFont));
        g.drawText (juce::String (n + 1), strip.x - 46, 30, 14, 20, juce::Justification::centredLeft, false);
        g.setColour (colour::text.withMultipliedAlpha (alpha));
        g.setFont (panelFont (size::mixerLabelFont));
        g.drawFittedText (strip.name, strip.x - 32, 32, 78, 16, juce::Justification::centredLeft, 1, 0.8f);
        label ("MOD", strip.x - column, sendLabels, alpha);
        label ("DELAY", strip.x + column, sendLabels, alpha);
        label ("REVERB", strip.x - column, panLabels, alpha);
        label ("PAN", strip.x + column, panLabels, alpha);
        art::faderSlot (g, (float) (strip.x + faderX), (float) faderTop, (float) foot);
        paintScale (g, strip.x - 34, strip.x - 36, alpha);
    }
    for (int i = 0; i < RackReturns::numReturns; ++i)
    {
        const auto& strip = returnStrips[(size_t) i];
        label (strip.name.toRawUTF8(), strip.x, 40);
        if (i == RackReturns::modulation)
            label ("DELAY", strip.x + column, sendLabels);
        if (i != RackReturns::reverb)
            label ("REVERB", strip.x - column, panLabels);
        label ("PAN", strip.x + column, panLabels);
        art::faderSlot (g, (float) (strip.x + faderX), (float) faderTop, (float) foot);
        paintScale (g, strip.x - 34, strip.x - 36, 1.0f);
    }

    // The master.
    g.setColour (colour::text);
    printText (g, "MASTER", masterX, 40, size::titleFont);
    g.setFont (markFont());
    g.drawText ("omega", masterX - 100, 68 + insertBand, 200, 46, juce::Justification::centred, false);
    printText (g, "EIGHT-CHANNEL MIXER", masterX, 142 + insertBand, size::panelSubtitleFont);
    art::faderSlot (g, (float) masterFaderX, (float) faderTop, (float) foot);
    paintScale (g, 1230, 1228, 1.0f);
    paintScale (g, 1355, 1353, 1.0f);

    // The insert effects' knobs.
    for (const auto& b : inserts)
        for (int k = 0; k < (int) b->knobs.size(); ++k)
            if (const auto* name = omega::insertType (b->type).knobs[k].label)
            {
                g.setColour (colour::text.withMultipliedAlpha (b->strip != nullptr && b->strip->empty ? strength::emptyStrip : 1.0f));
                printText (g, name, b->x + (k % 3 - 1) * insertColumn, insertKnobs[k / 3] - 20, size::mixerCaptionFont);
            }

    // The effects.
    const float line = (float) (effectsLine + extra);
    g.setColour (colour::text);
    g.drawLine (36.0f, line, 1464.0f, line, size::dividerWidth);
    for (const float x : { 376.0f, 916.0f })
        g.drawLine (x, line + 12.0f, x, line + 158.0f, size::dividerWidth);
    printText (g, "MOD", 206, headingRow + extra, size::titleFont);
    printText (g, "DELAY", 646, headingRow + extra, size::titleFont);
    printText (g, "REVERB", 1190, headingRow + extra, size::titleFont);
    const int labels = effectLabelRow + extra;
    for (const auto& k : modulationKnobs)
        if (k.place >= 0)
            label (k.label.toRawUTF8(), modulationPlaces[k.place], labels);
    int x = timeKnobX;
    for (const auto* text : { "TIME", "FEEDBACK", "SPREAD", "TONE", "DIRT" })
    {
        label (text, x, labels, x == timeKnobX ? delayTimeKnob->getAlpha() : 1.0f);
        x += 84;
    }
    x = 974;
    for (const auto* text : { "SIZE", "DECAY", "PRE-DELAY", "DIFFUSION", "DAMP", "MOD", "DIRT" })
    {
        label (text, x, labels);
        x += 72;
    }
    art::paintShadows (g, *this);
}
} // namespace omega::rack
