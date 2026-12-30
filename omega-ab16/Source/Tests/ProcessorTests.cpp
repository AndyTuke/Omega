// Unit tests for the AB-16 driven as a host drives it: the notes it sends, above all. Run by CTest.

#include "Plugin/Ab16FactoryPresets.h"
#include "Plugin/Ab16Processor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

namespace
{
int failures = 0;

using namespace omega::ab16;
constexpr double rate = 48000.0;
constexpr int block = 480; // a hundredth of a second

struct Host : juce::AudioPlayHead
{
    double ppq = 0.0;
    bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (120.0);
        p.setIsPlaying (playing);
        return p;
    }
};

struct Sent { int at, channel, note; bool on; };

struct Rig
{
    Ab16Processor p;
    Host host;
    std::vector<Sent> sent;
    int now = 0;
    float loudest = 0.0f;

    explicit Rig (bool withHost = true)
    {
        if (withHost)
            p.setPlayHead (&host);
        p.prepareToPlay (rate, block);
    }
    ~Rig() { p.setPlayHead (nullptr); }
    void set (const juce::String& id, float value)
    {
        auto* parameter = p.getState().getParameter (id);
        CHECK (parameter != nullptr);
        if (parameter != nullptr)
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    }
    void run (int blocks, bool bypassed = false)
    {
        for (; blocks > 0; --blocks)
        {
            juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (5, 99, (juce::uint8) 1), 0); // what comes in does not go through
            bypassed ? p.processBlockBypassed (b, midi) : p.processBlock (b, midi);
            for (const auto m : midi)
                sent.push_back ({ now + m.samplePosition, m.getMessage().getChannel(), m.getMessage().getNoteNumber(), m.getMessage().isNoteOn() });
            loudest = std::max (loudest, b.getMagnitude (0, block));
            now += block;
            if (host.playing)
                host.ppq += 0.02;
        }
    }
    int hanging() const
    {
        int n = 0;
        for (const auto& s : sent)
            n += s.on ? 1 : -1;
        return n;
    }
};

// Eight steps a second at 120, each note at its own sample and half a step long; row B on the next channel.
void sendsItsNotesInTime()
{
    Rig r;
    r.run (200);
    for (int row = 0; row < numRows; ++row)
    {
        std::vector<Sent> on, off;
        for (const auto& s : r.sent)
            if (s.channel == row + 1)
                (s.on ? on : off).push_back (s);
        CHECK (on.size() == 16 && off.size() == 16 && r.loudest == 0.0f);
        for (size_t i = 0; i < on.size() && i < off.size(); ++i)
        {
            CHECK (std::abs (on[i].at - (int) i * 6000) <= 4 && std::abs (off[i].at - on[i].at - 3000) <= 4);
            CHECK (on[i].note == 36 + (int) std::lround (knobSpecs[(size_t) row * numColumns + i % numColumns].defaultValue * 24.0f) && off[i].note == on[i].note);
        }
    }
    r.host.playing = false;
    r.run (3);
    CHECK (r.hanging() == 0);
}

void sendsOnItsChannelOrNotAtAll()
{
    Rig r;
    r.set (ids::channel, 16.0f); // row B is on the one after it: 1 again
    r.run (50);
    int channel[17] {};
    for (const auto& s : r.sent)
        channel[s.channel] += s.on;
    CHECK (channel[16] == 4 && channel[1] == 4);
    r.set (ids::sendNotes, 0.0f);
    r.run (2);
    r.sent.clear();
    r.run (50);
    CHECK (r.sent.empty() && r.p.isRunning());
}

void nothingHangsWhenBypassed()
{
    Rig r;
    r.set ("duty", 0.9f);
    r.run (4);
    CHECK (r.hanging() == 2);
    r.run (10, true);
    CHECK (r.hanging() == 0);
}

void waitsForItsButtonWithoutASong()
{
    Rig r (false);
    r.p.setCanSyncToHost (false);
    r.run (50);
    CHECK (r.sent.empty());
    r.set (ids::start, 1.0f);
    r.run (2);
    r.set (ids::start, 0.0f);
    r.run (50);
    CHECK (r.p.isRunning() && r.sent.size() >= 6);
}

// STEP JUMP while the song stands still: the step sounds as long as its key is down.
void aHeldStepSounds()
{
    Rig r;
    r.host.playing = false;
    r.run (5);
    r.set (ids::jump, 4.0f);
    r.run (30);
    CHECK (r.hanging() == 2 && r.p.litSteps() == ((1u << 3) | (1u << 11)));
    r.set (ids::jump, 0.0f);
    r.run (3);
    CHECK (r.hanging() == 0);
}

// MIDI clock sets the pace, START and STOP work it, and the two switches shut each kind of message out.
void obeysMidi()
{
    Rig r (false);
    r.p.setCanSyncToHost (false);
    const auto play = [&r] (std::vector<juce::MidiMessage> first, int blocks, bool clocks)
    {
        int notes = 0;
        for (int i = 0; i < blocks; ++i)
        {
            juce::AudioBuffer<float> b (r.p.getTotalNumOutputChannels(), block);
            juce::MidiBuffer midi;
            for (const auto& m : std::exchange (first, {}))
                midi.addEvent (m, 0);
            if (clocks && i % 2 == 0) // 24 to a beat, 50 a second: a step every 0.12 s
                midi.addEvent (juce::MidiMessage::midiClock(), 1);
            r.p.processBlock (b, midi);
            for (const auto m : midi)
                notes += m.getMessage().isNoteOn() && m.getMessage().getChannel() == 1;
        }
        return notes;
    };
    const auto cv = [&r] (int which) { return r.p.patchBay().readOutput (which); };

    play ({ juce::MidiMessage::noteOn (1, 48, (juce::uint8) 90), juce::MidiMessage::noteOn (2, 60, (juce::uint8) 90) }, 2, false);
    CHECK (std::fabs (cv (outCvA) - 1.0f) < 0.001f && std::fabs (cv (outCvB) - 2.0f) < 0.001f && cv (outGateA) > 5.0f && cv (outGateB) > 5.0f);
    play ({ juce::MidiMessage::allNotesOff (1) }, 2, false);
    CHECK (cv (outGateA) < 5.0f);
    r.set (ids::sendNotes, 0.0f);
    play ({ juce::MidiMessage::noteOn (1, 72, (juce::uint8) 90) }, 2, false);
    CHECK (cv (outGateA) < 5.0f);
    r.set (ids::sendNotes, 1.0f);

    r.set (ids::start, 1.0f);
    play ({}, 2, false);
    r.set (ids::start, 0.0f);
    const int notes = play ({ juce::MidiMessage::midiStart() }, 240, true); // 2.4 s: 20 steps
    CHECK (std::abs (notes - 20) <= 1);
    play ({ juce::MidiMessage::midiStop() }, 4, true);
    CHECK (play ({}, 100, true) == 0 && play ({}, 150, false) == 0); // whether its clock runs on or not
    play ({ juce::MidiMessage::midiStart() }, 4, true);
    play ({ juce::MidiMessage::midiStop() }, 4, true);
    CHECK (std::abs (play ({ juce::MidiMessage::midiContinue() }, 120, true) - 10) <= 1);
    r.set (ids::midiTransport, 0.0f);
    play ({}, 2, true);
    play ({ juce::MidiMessage::midiStop() }, 4, true);
    CHECK (play ({}, 120, true) >= 9);
}

void isSavedAndLoaded()
{
    Rig r;
    r.set (ids::stepSwitches[ids::slide][10], 1.0f);
    r.set (ids::stepSwitches[ids::gate][2], 0.0f);
    r.set (ids::scales[3], 1234.0f);
    r.set (ids::transpose[1], -7.0f);
    r.set (ids::mode, (float) cvSlide);
    r.run (2);
    juce::MemoryBlock saved;
    r.p.getStateInformation (saved);
    Rig other;
    other.p.setStateInformation (saved.getData(), (int) saved.getSize());
    for (const auto* id : { ids::stepSwitches[ids::slide][10], ids::stepSwitches[ids::gate][2], ids::scales[3], ids::transpose[1], ids::mode })
        CHECK (std::fabs (other.p.getState().getRawParameterValue (id)->load() - r.p.getState().getRawParameterValue (id)->load()) < 0.01f);
}

void everyPresetPlays()
{
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        Rig r;
        r.p.getPresets().loadFactory (i);
        r.run (250);
        int notes = 0;
        for (const auto& s : r.sent)
            notes += s.on;
        CHECK (notes >= 12 && r.p.isRunning());
    }
}

// The keys, pressed as a finger would. They are found by their place: rows of eight, from the left.
void theKeysDoWhatIsPrintedOnThePanel()
{
    Rig r;
    std::unique_ptr<juce::AudioProcessorEditor> window (r.p.createEditor());
    auto* editor = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (editor != nullptr && editor->overlaps().isEmpty());
    if (editor == nullptr)
        return;
    for (const auto& o : editor->overlaps())
        std::printf ("overlap: %s\n", o.toRawUTF8());

    std::vector<omega::ui::LedButton*> keys;
    omega::ui::LedButton* power = nullptr;
    const std::function<void (juce::Component&)> find = [&] (juce::Component& c)
    {
        for (auto* child : c.getChildren())
        {
            if (auto* k = dynamic_cast<omega::ui::LedButton*> (child); k != nullptr && k->onDown != nullptr)
                (k->faceBounds().getHeight() > 60 ? power : keys.emplace_back()) = k;
            find (*child);
        }
    };
    find (*editor);
    CHECK (keys.size() == 19 && power != nullptr);
    if (keys.size() != 19 || power == nullptr)
        return;
    std::sort (keys.begin(), keys.end(), [] (auto* a, auto* b) { return std::abs (a->getY() - b->getY()) > 40 ? a->getY() < b->getY() : a->getX() < b->getX(); });
    // The upper row: MODE and A1 to A8; the lower: PLAY, FUNCTION and B1 to B8.
    auto *mode = keys[0], *function = keys[10];
    const auto stepKey = [&keys] (int step) { return step < numColumns ? keys[(size_t) (1 + step)] : keys[(size_t) (11 + step - numColumns)]; };
    const auto press = [] (omega::ui::LedButton* k, bool secondary = false) { k->onDown (secondary); if (k->onUp) k->onUp(); };
    const auto value = [&r] (const char* id) { return (int) std::lround (r.p.getState().getRawParameterValue (id)->load()); };

    for (const auto which : { ids::gate, ids::active, ids::slide }) // MODE goes from one to the next
    {
        const int was = value (ids::stepSwitches[which][11]);
        press (stepKey (11));
        CHECK (value (ids::stepSwitches[which][11]) == 1 - was);
        press (mode, true); // CLEAR
        CHECK (value (ids::stepSwitches[which][11]) == was);
        press (mode);
    }
    stepKey (5)->onDown (false); // STEP JUMP
    CHECK (value (ids::jump) == 6);
    stepKey (5)->onUp();
    CHECK (value (ids::jump) == 0);
    press (mode);

    press (function);
    press (stepKey (3));
    press (stepKey (9));
    press (stepKey (6));
    CHECK (value (ids::ranges[0]) == volts5 && value (ids::ranges[1]) == volt1 && value (ids::behaviours[0]) == major);
    press (stepKey (3));
    press (stepKey (6));
    CHECK (value (ids::ranges[0]) == hertzPerVolt && value (ids::behaviours[0]) == custom1 + 2);
    press (stepKey (8)); // TRANSPOSE B: the keys are a piano's
    press (stepKey (13)); // G
    CHECK (value (ids::transpose[1]) == 7 && value (ids::transpose[0]) == 0);
    press (stepKey (8));
    CHECK (value (ids::transpose[1]) == -5);
    press (function);
    press (stepKey (4), true); // the same without FUNCTION
    CHECK (value (ids::behaviours[0]) == linear);

    press (power); // settings
    press (stepKey (1));
    press (stepKey (8));
    CHECK (value (ids::gatePolarity) == 0 && value (ids::speeds) == 0);
    press (power); // MIDI channel
    press (stepKey (11));
    CHECK (value (ids::channel) == 12);
    press (power); // scales
    press (mode);
    const int scale = value (ids::scales[1]);
    press (stepKey (2)); // C#
    CHECK (value (ids::scales[1]) == (scale ^ 2));
    press (power); // and back to the steps
    press (stepKey (0));
    CHECK (value (ids::stepSwitches[ids::gate][0]) == 0);
}
} // namespace

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    sendsItsNotesInTime();
    sendsOnItsChannelOrNotAtAll();
    nothingHangsWhenBypassed();
    waitsForItsButtonWithoutASong();
    aHeldStepSounds();
    obeysMidi();
    isSavedAndLoaded();
    everyPresetPlays();
    theKeysDoWhatIsPrintedOnThePanel();
    std::printf (failures == 0 ? "All AB-16 processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
