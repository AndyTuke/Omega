// Unit tests for the MC-202 driven as a host drives it. Run by CTest.

#include "Plugin/Mc202FactoryPresets.h"
#include "Plugin/Mc202Processor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
int failures = 0;

using namespace omega::mc202;
constexpr double rate = 48000.0;
constexpr int block = 256;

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

void set (Mc202Processor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

juce::MidiBuffer sent; // by the last run
float run (Mc202Processor& p, int blocks = 1)
{
    float loudest = 0.0f;
    sent.clear();
    for (int i = 0; i < blocks; ++i)
    {
        juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi;
        p.processBlock (b, midi);
        sent.addEvents (midi, 0, -1, 0);
        loudest = std::max (loudest, b.getMagnitude (0, block));
    }
    return loudest;
}
void key (Mc202Processor& p, Key k, bool shifted = false)
{
    p.keyMoved (k, true, shifted);
    run (p, 2);
    p.keyMoved (k, false, false);
    run (p);
}
std::string shows (Mc202Processor& p) { const auto d = p.display(); return { d.text.begin(), d.text.end() }; }

std::unique_ptr<Mc202Processor> make()
{
    auto p = std::make_unique<Mc202Processor>();
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}

void followsTheSongAndSendsTheOtherChannel()
{
    auto p = make();
    Host host;
    p->setPlayHead (&host);
    p->startSequencer();
    int ons = 0, offs = 0;
    bool right = true;
    float loudest = 0.0f;
    for (int i = 0; i < 380; ++i) // a bar, and the beginning of the next
    {
        loudest = std::max (loudest, run (*p));
        host.ppq += block / rate * 2.0;
        for (const auto m : sent)
        {
            ons += m.getMessage().isNoteOn();
            offs += m.getMessage().isNoteOff();
            right = right && m.getMessage().getChannel() == Mc202Processor::notesOutChannel && (m.getMessage().getNoteNumber() == 33 || m.getMessage().getNoteNumber() == 31);
        }
    }
    if (ons != 3 || offs != 2)
        std::printf ("  %d began, %d ended, loudest %.3f\n", ons, offs, (double) loudest);
    CHECK (loudest > 0.05f && ons == 3 && offs == 2 && right);
    CHECK (p->startLampIsLit() && shows (*p) == "1-  2");
    host.playing = false;
    run (*p);
    CHECK (! sent.isEmpty()); // the note that was sounding ends
    run (*p, 400);
    CHECK (run (*p, 20) < 1.0e-4f && ! p->startLampIsLit());
    p->setPlayHead (nullptr);
}

// An outside MIDI clock, 24 pulses to a beat: one message first if given, then pulses a thousand samples apart (120 BPM).
// What the other channel sent is kept, with its time in pulses.
struct Heard { float at; int note; bool on; };
std::vector<Heard> clocked (Mc202Processor& p, int pulses, const juce::MidiMessage* first = nullptr)
{
    std::vector<Heard> heard;
    for (int n = 0; n < pulses; ++n)
    {
        juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), 1000);
        juce::MidiBuffer midi;
        if (n == 0 && first != nullptr)
            midi.addEvent (*first, 0);
        midi.addEvent (juce::MidiMessage::midiClock(), 0);
        p.processBlock (b, midi);
        for (const auto m : midi)
            if (m.getMessage().isNoteOnOrOff())
                heard.push_back ({ (float) n + (float) m.samplePosition / 1000.0f, m.getMessage().getNoteNumber(), m.getMessage().isNoteOn() });
    }
    return heard;
}

void followsAMidiClock()
{
    auto p = std::make_unique<Mc202Processor>();
    p->prepareToPlay (rate, 1000);
    p->startSequencer(); // switched on, it goes by the clock
    const auto start = juce::MidiMessage::midiStart(), on = juce::MidiMessage::midiContinue(), stop = juce::MidiMessage::midiStop();
    const auto begins = [] (const std::vector<Heard>& heard, std::initializer_list<std::pair<float, int>> wanted)
    {
        std::vector<Heard> ons;
        for (const auto& h : heard)
            if (h.on)
                ons.push_back (h);
        bool right = ons.size() == wanted.size();
        size_t i = 0;
        for (const auto& [at, note] : wanted)
        {
            right = right && ons[i].note == note && std::abs (ons[i].at - at) < 0.1f;
            ++i;
        }
        if (! right)
            for (const auto& h : ons)
                std::printf ("  %d at %.2f\n", h.note, (double) h.at);
        return right;
    };
    const auto halt = [&]
    {
        juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), 1000);
        juce::MidiBuffer midi;
        midi.addEvent (stop, 0);
        p->processBlock (b, midi);
        int offs = 0;
        for (const auto m : midi)
            offs += m.getMessage().isNoteOff();
        run (*p, 400);
        return offs == 1 && run (*p, 20) < 1.0e-4f;
    };

    CHECK (begins (clocked (*p, 60, &start), { { 0.0f, 33 }, { 48.0f, 31 } })); // a bar is two halves
    CHECK (halt());
    CHECK (begins (clocked (*p, 60, &on), { { 0.0f, 31 }, { 36.0f, 33 } })); // the rest of the note it stood on, then the next bar
    CHECK (halt());
    CHECK (begins (clocked (*p, 60, &start), { { 0.0f, 33 }, { 48.0f, 31 } }));
}

// Notes entered are in the project, and a sound chosen leaves them alone.
void everythingIsSaved()
{
    auto a = make();
    set (*a, hostSyncId, 0.0f);
    key (*a, keyEdit);
    key (*a, (Key) 7); // over the first note: middle C
    CHECK (shows (*a) == "1-3C-");
    key (*a, keyTempo, true);
    set (*a, "cutoff", 1234.0f);
    run (*a, 2);
    a->applyFactoryPreset (2);
    run (*a, 40);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = std::make_unique<Mc202Processor>();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    b->prepareToPlay (rate, block);
    CHECK (run (*b, 100) < 1.0e-3f); // it does not start by itself
    CHECK (b->display().mode == Mode::play && ! b->display().cycle);
    key (*b, keyEdit);
    key (*b, keyStepFwd);
    CHECK (shows (*b) == "1-3C-");
}

void everyPresetPlays()
{
    for (const auto& preset : factoryPresets())
    {
        auto p = make();
        for (const auto& [id, value] : preset.values)
            set (*p, id, value);
        set (*p, hostSyncId, 0.0f);
        const float before = run (*p, 40);
        key (*p, keyStart);
        const float during = run (*p, 400);
        CHECK (before < 2.0e-3f && during > 0.05f && during < 1.0f);
        if (before >= 2.0e-3f || during <= 0.05f || during >= 1.0f)
            std::printf ("  %s: %.4f before, %.3f playing\n", preset.name, (double) before, (double) during);
    }
}

void nothingOverlaps()
{
    auto p = make();
    std::unique_ptr<juce::AudioProcessorEditor> window (p->createEditor());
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
    followsTheSongAndSendsTheOtherChannel();
    followsAMidiClock();
    everythingIsSaved();
    everyPresetPlays();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All MC-202 processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
