// Unit tests for the SP-12 driven as a host drives it. Run by CTest.

#include "Plugin/Sp12FactoryPresets.h"
#include "Plugin/Sp12Processor.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>
#include <string>

namespace
{
int failures = 0;

using namespace omega::sp12;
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

void set (Sp12Processor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

// What comes in, a tone at so much, when the input is on.
float run (Sp12Processor& p, int blocks = 1, const juce::MidiBuffer& first = {}, float input = 0.0f)
{
    float loudest = 0.0f;
    static int place = 0;
    for (int i = 0; i < blocks; ++i)
    {
        juce::AudioBuffer<float> b (std::max (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), block);
        b.clear();
        for (int n = 0; n < block && input > 0.0f; ++n, ++place)
            for (int c = 0; c < p.getTotalNumInputChannels(); ++c)
                b.setSample (c, n, input * std::sin (0.05f * (float) place));
        juce::MidiBuffer midi (i == 0 ? first : juce::MidiBuffer());
        p.processBlock (b, midi);
        loudest = std::max (loudest, b.getMagnitude (0, block));
    }
    p.workNow();
    return loudest;
}
void key (Sp12Processor& p, int k, bool together = false)
{
    p.keyMoved ((Key) k, true, together);
    run (p, 2);
    p.keyMoved ((Key) k, false, false);
    run (p);
}
void keys (Sp12Processor& p, std::initializer_list<int> all) { for (const int k : all) key (p, k); }
std::string shows (Sp12Processor& p) { const auto d = p.view().lcd.text; return { d.begin(), d.end() }; }
bool says (Sp12Processor& p, const std::string& words)
{
    const auto now = shows (p);
    if (now.find (words) != std::string::npos)
        return true;
    std::printf ("  shows [%s], not \"%s\"\n", now.c_str(), words.c_str());
    return false;
}

std::unique_ptr<Sp12Processor> make()
{
    auto p = std::make_unique<Sp12Processor>();
    p->prepareToPlay (rate, block);
    run (*p);
    return p;
}
float note (Sp12Processor& p, int number, float velocity = 1.0f, int channel = 10)
{
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (channel, number, velocity), 7);
    const float loudest = run (p, 20, midi);
    run (p, 600);
    return loudest;
}

void followsTheSong()
{
    auto p = make();
    key (*p, keyMode); // segments
    Host host;
    p->setPlayHead (&host);
    p->startSequencer();
    float loudest = 0.0f;
    bool inTime = true;
    for (int i = 0; i < 500; ++i) // more than a bar, 384 ticks to it
    {
        loudest = std::max (loudest, run (*p));
        host.ppq += block / rate * 2.0;
        const int tick = p->playingTick() & 0xfffff, wanted = (int) (host.ppq * 96.0) % 384;
        inTime = inTime && p->playingTick() >= 0 && std::min ((tick - wanted + 384) % 384, (wanted - tick + 384) % 384) <= 2;
    }
    CHECK (loudest > 0.05f && inTime);
    host.playing = false;
    run (*p, 1500);
    CHECK (run (*p, 20) < 1.0e-4f && ! p->view().lit (Sp12Engine::runLamp) && p->playingTick() == -1);
    p->setPlayHead (nullptr);
}

// Notes play the sounds, velocity counts, and a channel of its own shuts the others out.
void notesPlay()
{
    auto p = make();
    for (int n = 36; n < 60; ++n)
        CHECK (note (*p, n) > 0.01f);
    const float soft = note (*p, 36, 0.4f), hard = note (*p, 36);
    CHECK (soft > 0.002f && hard > 1.5f * soft);
    keys (*p, { keySetUp, 2, 2, 0, 5, keyEnter, 2, keyEnter, keyNo, keySetUp }); // channel 5, Poly
    CHECK (note (*p, 36, 1.0f, 10) < 1.0e-4f && note (*p, 36, 1.0f, 5) > 0.01f);
}

// A sound taken in, in a DAW that uses the side input, and one from a file; both are in the project, with everything else.
void soundsOfOnesOwn()
{
    auto p = std::make_unique<Sp12Processor>();
    CHECK (p->getBusCount (true) == 1);
    p->prepareToPlay (rate, block);
    run (*p, 2);
    keys (*p, { keySample, 7 });
    CHECK (says (*p, "No audio input")); // nothing is plugged in
    keys (*p, { keyEnter, keySample });
    auto layout = p->getBusesLayout();
    layout.inputBuses.getReference (0) = juce::AudioChannelSet::stereo();
    CHECK (p->setBusesLayout (layout) && p->getTotalNumInputChannels() == 2);
    p->prepareToPlay (rate, block);
    CHECK (run (*p, 20, {}, 0.5f) < 1.0e-4f); // what comes in is not heard
    keys (*p, { keySample, 5 });
    set (*p, "slider1", 0.0f); // a tenth of a second
    run (*p, 2);
    keys (*p, { keyEnter, 9 });
    run (*p, 60, {}, 0.5f);
    run (*p, 3);
    CHECK (says (*p, "Sample is good"));
    CHECK (note (*p, 60) > 0.02f); // User 1
    key (*p, keySample);

    const auto file = juce::File::createTempFile (".wav");
    {
        juce::AudioBuffer<float> tone (1, 22050);
        for (int i = 0; i < tone.getNumSamples(); ++i)
            tone.setSample (0, i, 0.8f * std::sin (0.06f * (float) i));
        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        juce::WavAudioFormat wav;
        const auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (44100.0).withNumChannels (1).withBitsPerSample (16));
        CHECK (writer != nullptr && writer->writeFromAudioSampleBuffer (tone, 0, tone.getNumSamples()));
    }
    CHECK (p->loadSound (user2, file).wasOk());
    CHECK (p->loadSound (cowbell, file).wasOk());
    const auto again = file;
    run (*p, 3);
    CHECK (note (*p, 61) > 0.1f);
    keys (*p, { keySetUp, 2, 3, 1, 3 });
    keys (*p, { keyEnter, keySetUp });

    juce::MemoryBlock saved;
    p->getStateInformation (saved);
    auto q = std::make_unique<Sp12Processor>();
    q->setStateInformation (saved.getData(), (int) saved.getSize());
    q->prepareToPlay (rate, block);
    run (*q, 3);
    CHECK (q->soundName (cowbell) == p->soundName (cowbell) && q->soundName (user1) == "Sample");
    CHECK (note (*q, 60) > 0.02f && note (*q, 61) > 0.1f);

    // Cut short, it stays so through a preset and Init; a new sound in its place is whole.
    keys (*q, { keySetUp, 1, 9, 2, keyEnter });
    set (*q, "slider4", 0.0f);
    set (*q, "slider3", 0.1f);
    run (*q, 3);
    const auto screen = shows (*q);
    CHECK (screen.find ("E=0") != std::string::npos);
    const auto cutShows = [&] { keys (*q, { keySetUp, keySetUp, 1, 9, 2, keyEnter }); return shows (*q) == screen; };
    CHECK (cutShows());
    q->applyFactoryPreset (1);
    run (*q, 40);
    CHECK (cutShows());
    q->restoreDefaultSound();
    run (*q, 40);
    CHECK (cutShows());
    CHECK (q->loadSound (user2, again).wasOk());
    run (*q, 3);
    CHECK (! cutShows());
    again.deleteFile();
    key (*q, keySetUp);

    // A preset leaves them, and deleting brings the cowbell back.
    q->applyFactoryPreset (1);
    run (*q, 40);
    CHECK (q->soundName (user1) == "Sample");
    keys (*q, { keySetUp, 2, 0, keyPlay + 7, keyYes, keySetUp });
    CHECK (q->soundName (cowbell) == soundNames[cowbell]);
    CHECK (note (*q, 37) > 0.01f);
}

// What is recorded and how the sounds stand are in the project; the sliders stand where they stood and change nothing.
void everythingIsSaved()
{
    auto a = make();
    set (*a, hostSyncId, 0.0f);
    keys (*a, { keyMode, 4, 0 }); // segment 40, which is empty
    CHECK (says (*a, "Seg 40") && says (*a, "Empty"));
    key (*a, keyRun, true);
    key (*a, keyPlay + 7);
    run (*a, 20);
    key (*a, keyRun);
    set (*a, "slider8", 0.1f);
    run (*a, 2);
    key (*a, keyEnter);
    keys (*a, { keyTempo, 0, 9, 1, 5, keyEnter });
    run (*a, 3);
    CHECK (std::fabs (a->getState().getRawParameterValue ("tempo")->load() - 91.5f) < 0.06f);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = std::make_unique<Sp12Processor>();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    b->prepareToPlay (rate, block);
    CHECK (run (*b, 100) < 1.0e-3f); // it does not start by itself
    CHECK (says (*b, "Seg 40") && says (*b, "091.5"));
    CHECK (shows (*b) == shows (*a));
    set (*b, "metronome", 0.0f);
    run (*b, 20);
    key (*b, keyRun);
    const float played = run (*b, 400);
    CHECK (played > 1.0e-4f && played < 0.1f); // the cowbell, turned down
}

void everyPresetPlays()
{
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        auto p = make();
        p->applyFactoryPreset (i);
        set (*p, hostSyncId, 0.0f);
        run (*p, 40);
        key (*p, keyRun);
        const float during = run (*p, 400);
        CHECK (during > 0.05f && during < 1.0f);
        if (during <= 0.05f || during >= 1.0f)
            std::printf ("  %s: %.3f playing\n", factoryPresets()[(size_t) i].name, (double) during);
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
    followsTheSong();
    notesPlay();
    soundsOfOnesOwn();
    everythingIsSaved();
    everyPresetPlays();
    nothingOverlaps();
    if (failures == 0)
        std::printf ("All SP-12 processor tests passed\n");
    return failures == 0 ? 0 : 1;
}
