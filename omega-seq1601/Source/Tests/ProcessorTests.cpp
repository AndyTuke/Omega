// Unit tests for the 1601 driven as a host drives it: the notes it sends, above all. Run by CTest.

#include "Plugin/Seq1601FactoryPresets.h"
#include "Plugin/Seq1601Processor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::seq1601;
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
    Seq1601Processor p;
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

// Eight steps a second at 120, each note at its own sample and half a step long.
void sendsItsNotesInTime()
{
    Rig r;
    r.run (200);
    std::vector<Sent> on, off;
    for (const auto& s : r.sent)
        (s.on ? on : off).push_back (s);
    CHECK (on.size() == 16 && off.size() == 16 && r.loudest == 0.0f);
    const auto semitone = [] (int step) { return 36 + (int) std::lround (sliderSpecs[step].defaultValue * 24.0f); };
    for (size_t i = 0; i < on.size() && i < off.size(); ++i)
    {
        CHECK (std::abs (on[i].at - (int) i * 6000) <= 2 && std::abs (off[i].at - on[i].at - 3000) <= 4);
        CHECK (on[i].channel == 1 && on[i].note == semitone ((int) i) && off[i].note == on[i].note);
    }

    r.host.playing = false;
    r.run (3);
    CHECK (r.hanging() == 0);
}

void twoRowsAreTwoChannels()
{
    Rig r;
    r.set (ids::rows, 1.0f);
    r.run (100);
    int channel[3] {};
    for (const auto& s : r.sent)
        channel[s.channel] += s.on;
    CHECK (channel[1] == 8 && channel[2] == 8);
}

void nothingHangsWhenBypassed()
{
    Rig r;
    r.set ("pulseWidth", 0.95f);
    r.run (4);
    CHECK (r.hanging() == 1);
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
        CHECK (notes >= 8);
        if (notes < 8)
            std::printf ("  %s: %d notes\n", factoryPresets()[(size_t) i].name, notes);
    }
}

void nothingOverlaps()
{
    Rig r;
    std::unique_ptr<juce::AudioProcessorEditor> window (r.p.createEditor());
    auto* editor = dynamic_cast<omega::ui::PanelEditor*> (window.get());
    CHECK (editor != nullptr && editor->overlaps().isEmpty());
    if (editor != nullptr)
        for (const auto& o : editor->overlaps())
            std::printf ("overlap: %s\n", o.toRawUTF8());
}
} // namespace

int main()
{
    const juce::ScopedJuceInitialiser_GUI juceIsUp;
    sendsItsNotesInTime();
    twoRowsAreTwoChannels();
    nothingHangsWhenBypassed();
    waitsForItsButtonWithoutASong();
    everyPresetPlays();
    nothingOverlaps();
    std::printf (failures == 0 ? "All 1601 processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
