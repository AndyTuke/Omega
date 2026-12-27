// Unit tests for the RS-9 driven as a host drives it: the notes it sends, above all. Run by CTest.

#include "Plugin/Rs9FactoryPresets.h"
#include "Plugin/Rs9Processor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::rs9;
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

struct Sent { int at, channel, note, velocity; bool on; };

struct Rig
{
    Rs9Processor p;
    Host host;
    std::vector<Sent> sent;
    int now = 0;
    float loudest = 0.0f;

    explicit Rig (double from = 0.0)
    {
        host.ppq = from;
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
    void run (int blocks, int noteIn = -1)
    {
        for (; blocks > 0; --blocks)
        {
            juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
            juce::MidiBuffer midi;
            if (noteIn >= 0)
                midi.addEvent (juce::MidiMessage::noteOn (5, noteIn, (juce::uint8) 100), 0);
            p.processBlock (b, midi);
            for (const auto m : midi)
                sent.push_back ({ now + m.samplePosition, m.getMessage().getChannel(), m.getMessage().getNoteNumber(), m.getMessage().getVelocity(), m.getMessage().isNoteOn() });
            loudest = std::max (loudest, b.getMagnitude (0, block));
            now += block;
            if (host.playing)
                host.ppq += 0.02;
        }
    }
    int count (int note, int velocity = 0) const
    {
        int n = 0;
        for (const auto& s : sent)
            n += s.on && s.note == note && (velocity == 0 || s.velocity == velocity);
        return n;
    }
    int hanging() const
    {
        int n = 0;
        for (const auto& s : sent)
            n += s.on ? 1 : -1;
        return n;
    }
};

// Two seconds are a bar: "Four To Go" has the bass drum on each beat, the first with an accent.
void sendsItsNotesInTime()
{
    Rig r;
    r.run (199);
    CHECK (r.loudest == 0.0f);
    CHECK (r.count (36) == 4 && r.count (36, 127) == 2 && r.count (36, 100) == 2 && r.count (39) == 2);
    int beat = 0;
    for (const auto& s : r.sent)
    {
        CHECK (s.channel == 10);
        if (s.on && s.note == 36)
            CHECK (std::abs (s.at - 24000 * beat++) <= 4);
    }
    r.host.playing = false;
    r.run (100);
    CHECK (r.hanging() == 0);
}

void joinsTheSongWhereItIs()
{
    Rig r (1.75); // the next step is a beat's first
    r.run (30);
    CHECK (r.count (39) == 0 && r.count (42) >= 1 && r.count (36) == 1);
}

void nothingHangsWhenBypassed()
{
    Rig r;
    r.set ("triggerTime", 6.0f);
    r.run (4);
    CHECK (r.hanging() > 0);
    juce::AudioBuffer<float> b (r.p.getTotalNumOutputChannels(), block);
    for (int i = 0; i < 10; ++i)
    {
        juce::MidiBuffer midi;
        r.p.processBlockBypassed (b, midi);
        for (const auto m : midi)
            r.sent.push_back ({ 0, 1, m.getMessage().getNoteNumber(), 0, m.getMessage().isNoteOn() });
    }
    CHECK (r.hanging() == 0);
}

void notesInAreNotSentOut()
{
    Rig r;
    r.host.playing = false;
    r.run (1, 38);
    r.run (10);
    CHECK (r.sent.empty());
    r.p.hitPad (1, omega::DrumMachineProcessor::loud);
    r.run (10);
    CHECK (r.count (38) == 1 && r.hanging() == 0);
}

void patternsAndTheirVoltagesAreSaved()
{
    Rig a;
    auto p = a.p.sequencer().pattern (3);
    p.hits[4] = 0x8421;
    p.levels[7] = omega::DrumPattern::levelOf (0.3f);
    a.p.setPattern (3, p);
    a.set ("note5", 61.0f);
    juce::MemoryBlock saved;
    a.p.getStateInformation (saved);
    Rig b;
    b.p.setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (b.p.sequencer().pattern (3) == p);
    CHECK (b.p.sequencer().pattern (0) == a.p.sequencer().pattern (0));
    CHECK (std::lround (b.p.getState().getRawParameterValue ("note5")->load()) == 61);
}

void everyPresetPlays()
{
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        Rig r;
        r.p.getPresets().loadFactory (i);
        r.run (400);
        int notes = 0;
        for (const auto& s : r.sent)
            notes += s.on;
        CHECK (notes >= 12);
        if (notes < 12)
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
    joinsTheSongWhereItIs();
    nothingHangsWhenBypassed();
    notesInAreNotSentOut();
    patternsAndTheirVoltagesAreSaved();
    everyPresetPlays();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All RS-9 processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
