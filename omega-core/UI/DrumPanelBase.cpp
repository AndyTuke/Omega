#include "UI/DrumPanelBase.h"

#include <map>

namespace omega::ui
{
namespace
{
constexpr int bigHeight = 58, smallHeight = 27, knobSize = 31; // a knob's foot fills 0.93 x 0.61 of its size either side
constexpr bool isSmall (LedButton::Look look)
{
    return look == LedButton::Look::framedSmall || look == LedButton::Look::framedMini || look == LedButton::Look::framedWide || look == LedButton::Look::lettering;
}
} // namespace

DrumPanelBase::DrumPanelBase (DrumMachineProcessor& p, const PictureMap& map, const char* keysName)
    : PanelEditor (p), processor (p), picture (map), channelKeysName (keysName)
{
    dice = (std::uint32_t) juce::Random::getSystemRandom().nextInt() | 1u;
}

void DrumPanelBase::start()
{
    onTimer = [this] { refresh(); };
    refresh();
    finish();
}

// ---- Making controls

LedButton& DrumPanelBase::key (Place at, Look look, const juce::String& name, std::function<juce::String()> hint)
{
    const auto c = spot (at);
    auto& k = led (name, c.x, c.y, look, whiteLight, isSmall (look) ? smallHeight : bigHeight);
    k.setRestColour (colour::frameGrey);
    k.setHint (std::move (hint), &status);
    return k;
}

LedButton& DrumPanelBase::smallKey (Place at, const juce::String& name, std::function<juce::String()> hint)
{
    return key (at, Look::framedSmall, name, std::move (hint));
}

LedButton& DrumPanelBase::onOffKey (Place at, Look look, const juce::String& name, const char* id, std::function<juce::String()> hint)
{
    auto& k = key (at, look, name, std::move (hint));
    k.onDown = [this, id] (bool) { setChoice (id, 1 - choiceOf (id)); };
    watch (id, [&k] (float v) { k.setLit (v > 0.5f); });
    return k;
}

PanelKnob& DrumPanelBase::round (const juce::String& id, Place at)
{
    constexpr float degree = juce::MathConstants<float>::pi / 180.0f;
    const auto c = spot (at);
    auto& k = knob (id, {}, c.x, c.y, knobSize);
    if (drumMark)
        k.setDrum (*drumMark, true);
    else if (caps)
        k.setCap (caps->cap, caps->line);
    else
        k.setBody (OmegaLookAndFeel::Body::ringed);
    k.setTravel (210.0f * degree, 510.0f * degree); // from the first printed mark to the last
    return k;
}

void DrumPanelBase::deadKnob (Place at, float lineAngle, const char* hint)
{
    auto k = std::make_unique<EndlessKnob> (status, fixed (hint), nullptr);
    k->setLine (lineAngle);
    if (drumMark)
        k->setDrum (*drumMark);
    else if (caps)
        k->setCap (caps->cap, caps->line);
    addCustom (std::move (k), juce::Rectangle<int> (35, 35).withCentre (spot (at)));
}

std::function<void (juce::Graphics&, juce::Point<float>)> DrumPanelBase::twoTriangles (float way)
{
    return [way] (juce::Graphics& g, juce::Point<float> c)
    {
        juce::Path p;
        for (const float dx : { -3.6f, 3.6f })
            p.addTriangle (c.translated (dx - way * 3.2f, -4.0f), c.translated (dx + way * 3.6f, 0.0f), c.translated (dx - way * 3.2f, 4.0f));
        g.fillPath (p);
    };
}

void DrumPanelBase::addTransport (Place record, Place stopAt, Place playAt, Look look)
{
    auto& rec = onOffKey (record, look, {}, "record", [this]
    {
        return juce::String ("RECORD:  ") + (choiceOf ("record") != 0 ? "On" : "Off") + "  |  drums played by hand or by MIDI go into the pattern while it plays";
    });
    rec.setLitColour (recordLight);
    rec.drawSign = [] (juce::Graphics& g, juce::Point<float> c)
    {
        g.setColour (juce::Colour (0xffff6a68));
        g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (c));
    };

    auto& stop = key (stopAt, look, {}, fixed ("STOP: in a DAW the pattern rests though the DAW goes on"));
    stop.drawSign = [] (juce::Graphics& g, juce::Point<float> c) { g.fillRect (juce::Rectangle<float> (14.0f, 14.0f).withCentre (c)); };
    stop.onDown = [this] (bool)
    {
        processor.stopSequencer();
        setChoice ("record", 0);
        processor.setFirstBar (songPart = 0);
    };
    auto& play = key (playAt, look, {}, fixed ("PAUSE / PLAY: in a DAW the pattern plays while the DAW does, and this stops it or brings it back in time. Without one, it starts and stops it"));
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

void DrumPanelBase::addCopyAndErase (Place copy, Place erase, std::function<juce::String()> copyHint, std::function<juce::String()> eraseHint)
{
    copyKey = &smallKey (copy, "COPY", std::move (copyHint));
    copyKey->onDown = [this] (bool pasteHere)
    {
        const bool was = armed == Armed::copy;
        arm (Armed::nothing);
        if (keysAreForSongs())
        {
            copiedSong = song();
            return arm (was ? Armed::nothing : Armed::copy);
        }
        const int now = processor.selectedPattern();
        if (pasteHere)
            pasteInto (now);
        else if (! was)
        {
            clipboard() = processor.sequencer().pattern (now);
            arm (Armed::copy);
        }
        refresh();
    };
    eraseKey = &smallKey (erase, "ERASE", std::move (eraseHint));
    eraseKey->onDown = [this] (bool)
    {
        if (keysAreForParts())
            return removePart();
        if (armed != Armed::erase)
            return arm (Armed::erase);
        if (keysAreForSongs())
        {
            processor.songs().setLength (song(), 0);
            processor.patternChanged();
            goToPart (0);
        }
        else
            eraseAll();
        arm (Armed::nothing);
    };
}

void DrumPanelBase::addFillAndTrigger (Place fill, Place triggerPlace, Look fillLook, Look triggerLook, const juce::String& fillName, const juce::String& triggerName)
{
    const auto fillAt = spot (fill), triggerAt = spot (triggerPlace);
    fillKey = &press ("btnFill", fillName, fillAt.x, fillAt.y, fillLook, whiteLight, isSmall (fillLook) ? smallHeight : bigHeight);
    fillKey->setRestColour (colour::frameGrey);
    fillKey->setHint ([this] { return fillHint(); }, &status);
    auto& trigger = hold ("trigger", triggerName, triggerAt.x, triggerAt.y, triggerLook, loudLight, isSmall (triggerLook) ? smallHeight : bigHeight);
    trigger.setRestColour (colour::frameGrey);
    trigger.setHint ("TRIGGER: hold for the step and note repeats; with both off it plays the chosen drum", &status);
}

void DrumPanelBase::addMixKeys (Place mute, Place solo, Look look, std::optional<Place> send, const juce::String& sendName)
{
    const auto borrow = [this] (Place at, Look l, const juce::String& name, const char* what, ChannelKeys use)
    {
        auto& k = key (at, l, name, [this, what] { return juce::String (what).replace ("*", channelKeysName) + ". Press again when done"; });
        k.onDown = [this, use] (bool) { useChannelKeysFor (use); };
        return &k;
    };
    muteKey = borrow (mute, look, "MUTE", "MUTE: the * silence drums", ChannelKeys::mute);
    muteKey->setLitColour (colour::muteLit);
    soloKey = borrow (solo, look, "SOLO", "SOLO: the * let only the drums you pick be heard", ChannelKeys::solo);
    soloKey->setLitColour (colour::soloLit);
    if (send)
        sendKey = borrow (*send, Look::framedSmall, sendName, "SEND: the * send drums through the wave designer and the filter", ChannelKeys::send);
}

void DrumPanelBase::addFilter (Place cutoff, Place resonance, Place highPass, Place filterOn, Place attack, Place sustain, Place signalLamp)
{
    round ("waveAttack", attack);
    round ("waveSustain", sustain);
    const auto signal = spot (signalLamp);
    lamp (signal.x, signal.y, loudLight, [this] { return processor.isSending(); }, 9).setOblong();
    round ("cutoff", cutoff);
    round ("resonance", resonance);
    onOffKey (highPass, Look::framedSmall, "HPF", "filterType", [this] { return "HPF:  " + parameter ("filterType")->getCurrentValueAsText() + "  |  dark, the filter takes off the top; lit, the bottom"; });
    onOffKey (filterOn, Look::framedSmall, "ON", "filterOn", [this] { return juce::String ("FILTER:  ") + (choiceOf ("filterOn") != 0 ? "On" : "Off") + "  |  for the drums sent to it with SEND"; });
}

LedButton& DrumPanelBase::addChannelKey (Place at, Look look, const juce::String& name)
{
    const int c = (int) channelKeys.size();
    auto& k = key (at, look, name, [this, c] { return channelKeyText (c); });
    k.onDown = [this, c] (bool secondary) { channelKeyPressed (c, secondary); };
    channelKeys.push_back (&k);
    return k;
}

juce::String DrumPanelBase::channelKeyText (int c) const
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
}

// ---- What the keys do

void DrumPanelBase::arm (Armed what)
{
    armed = what;
    refresh();
}

void DrumPanelBase::useChannelKeysFor (ChannelKeys use)
{
    channelKeysDo = channelKeysDo == use ? ChannelKeys::ownUse : use;
    arm (Armed::nothing);
}

void DrumPanelBase::channelKeyPressed (int c, bool secondary)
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
    if (armed < Armed::poly) // marking steps goes on, for the drum just chosen
        armed = Armed::nothing;
    refresh();
}

void DrumPanelBase::showChannelKeys()
{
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
}

void DrumPanelBase::showSharedKeys()
{
    copyKey->setLit (armed == Armed::copy);
    eraseKey->setLit (armed == Armed::erase);
    playKey->setLit (processor.runIsOn());
    stopKey->setLit (! processor.runIsOn());
    fillKey->setLit (processor.isFilling());
    muteKey->setLit (channelKeysDo == ChannelKeys::mute);
    soloKey->setLit (channelKeysDo == ChannelKeys::solo);
    if (sendKey != nullptr)
        sendKey->setLit (channelKeysDo == ChannelKeys::send);
}

// COPY works between any two of the same machine open in one program; another's rows would land on the wrong drums.
std::optional<DrumPattern>& DrumPanelBase::clipboard()
{
    static std::map<juce::String, std::optional<DrumPattern>> copied;
    return copied[processor.getProductInfo().typeId];
}

void DrumPanelBase::pasteInto (int pattern)
{
    if (clipboard())
        processor.setPattern (pattern, *clipboard());
}

void DrumPanelBase::eraseVoices (std::uint32_t which)
{
    const int now = processor.selectedPattern();
    auto p = processor.sequencer().pattern (now);
    for (size_t v = 0; v < (size_t) processor.machine().numVoices; ++v)
        if ((which >> v & 1u) != 0)
        {
            p.hits[v] = p.soft[v] = p.maybe[v] = p.flam[v] = p.twice[v] = p.often[v] = 0;
            p.lengths[v] = 0;
        }
    processor.setPattern (now, p);
}

void DrumPanelBase::eraseAll() { eraseVoices (~0u); }

void DrumPanelBase::choosePatternNumber (int which)
{
    setChoice ("pattern", (which + DrumSequencer::numPatterns) % DrumSequencer::numPatterns);
    refresh();
}

// ---- Songs

juce::String DrumPanelBase::describeSong() const
{
    const int parts = processor.songs().numParts (song());
    const auto p = partNow();
    return "Song " + juce::String (song() + 1)
           + (p.times == 0 ? juce::String (" is empty") : ", part " + juce::String (songPart + 1) + " of " + juce::String (parts) + ": " + processor.patternName (p.pattern) + ", " + juce::String (p.times) + (p.times == 1 ? " time" : " times"));
}

void DrumPanelBase::chooseSong (int which)
{
    setChoice ("song", juce::negativeAwareModulo (which, DrumSongs::maxSongs));
    goToPart (0);
}

void DrumPanelBase::goToPart (int which)
{
    songPart = juce::jlimit (0, juce::jmax (0, processor.songs().numParts (song()) - 1), which);
    const auto p = partNow();
    if (processor.playingBar() < 0 && ! isRecording())
        processor.setFirstBar (p.first);
    p.times > 0 ? choosePatternNumber (p.pattern) : refresh();
}

void DrumPanelBase::addPart (int pattern)
{
    songPart = processor.songs().addPart (song(), songPart, pattern);
    processor.patternChanged();
    choosePatternNumber (pattern);
}

void DrumPanelBase::setPartTimes (int times)
{
    processor.songs().setTimes (song(), songPart, times);
    processor.patternChanged();
    refresh();
}

void DrumPanelBase::removePart()
{
    processor.songs().removePart (song(), songPart);
    processor.patternChanged();
    arm (Armed::nothing);
    goToPart (songPart);
}

void DrumPanelBase::followSong()
{
    if (const int bar = processor.playingBar(); isPlayingSongs() && bar >= 0)
        songPart = processor.songs().partOfBar (song(), bar);
}

void DrumPanelBase::setLength (int steps)
{
    const int now = processor.selectedPattern();
    auto p = processor.sequencer().pattern (now);
    p.length = steps;
    processor.setPattern (now, p);
}

void DrumPanelBase::randomise (bool everyDrum)
{
    arm (Armed::nothing);
    for (int v = 0; v < processor.machine().numVoices; ++v)
        if (everyDrum || v == voice())
            processor.randomise (processor.selectedPattern(), v, dice);
    processor.patternChanged();
    refresh();
}

int DrumPanelBase::scaleIndex() const
{
    const int now = processor.sequencer().pattern (processor.selectedPattern()).stepsPerQuarter;
    for (int i = 0; i < (int) std::size (scales); ++i)
        if (scales[i].stepsPerQuarter == now)
            return i;
    return 2;
}

void DrumPanelBase::setScale (int index)
{
    const int now = processor.selectedPattern();
    auto p = processor.sequencer().pattern (now);
    p.stepsPerQuarter = scales[index].stepsPerQuarter;
    processor.setPattern (now, p);
    refresh();
}

void DrumPanelBase::changeScale (int by) { setScale (juce::negativeAwareModulo (scaleIndex() + by, (int) std::size (scales))); }

juce::String DrumPanelBase::repeatHint (const char* id, const char* name, const char* what) const
{
    return juce::String (name) + ":  " + parameter (id)->getCurrentValueAsText() + "  |  " + what;
}

// The DAW's tempo cannot be changed from here, and the machine's own, out of sight meanwhile, must not move unseen.
bool DrumPanelBase::tempoIsTheDaws()
{
    const double followed = processor.followedTempo();
    if (followed > 0.0)
        status.show ("TEMPO:  " + juce::String (followed, 1) + " BPM  |  the DAW's; it has its own again when it does not follow the DAW");
    return followed > 0.0;
}

void DrumPanelBase::addToDial (const juce::String& id, float normalised)
{
    if (id == "tempo" && tempoIsTheDaws())
        return;
    auto* p = parameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p->getValue() + normalised));
    p->endChangeGesture();
}

void DrumPanelBase::tapTempo()
{
    if (tempoIsTheDaws())
        return;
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
    const auto& range = p->getNormalisableRange();
    p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (range.start, range.end, (float) bpm)));
    p->endChangeGesture();
    status.show ("TEMPO:  " + p->getCurrentValueAsText());
}
} // namespace omega::ui
