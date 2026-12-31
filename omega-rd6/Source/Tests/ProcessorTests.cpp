// Unit tests for the RD-6 driven as a host drives it, and with the mouse on its panel. Run by CTest.

#include "Plugin/Rd6FactoryPresets.h"
#include "Plugin/Rd6Processor.h"
#include "UI/Rd6Print.h"

#include <UI/PanelEditor.h>

#include <Tests/LoudnessMeter.h>
#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::rd6;
using Printer = omega::ui::StepBoxPrinter;
constexpr double rate = 48000.0;
constexpr int block = 512;

struct Host : juce::AudioPlayHead
{
    double ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (120.0);
        p.setIsPlaying (true);
        return p;
    }
};

float get (Rd6Processor& p, const juce::String& id) { return p.getState().getRawParameterValue (id)->load(); }
int choice (Rd6Processor& p, const juce::String& id) { return (int) std::lround (get (p, id)); }

void set (Rd6Processor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

std::unique_ptr<Rd6Processor> make()
{
    auto p = std::make_unique<Rd6Processor>();
    set (*p, "run", 0.0f);
    p->prepareToPlay (rate, block);
    juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    p->processBlock (b, midi); // a START already on when it is loaded does not start it, so it must be seen off first
    return p;
}

void followsTheSong()
{
    auto p = make();
    Host host;
    p->setPlayHead (&host);
    set (*p, "run", 1.0f);
    const auto stepAt = [&] (double ppq)
    {
        host.ppq = ppq;
        juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi;
        p->processBlock (b, midi);
        return p->playingStep();
    };
    CHECK (stepAt (0.0) == 0);
    CHECK (stepAt (5.25) == 5); // step 21 of the song, of a rhythm of 16
    CHECK (stepAt (1.75) == 7);
    p->setPlayHead (nullptr);
}

void everythingIsSaved()
{
    auto a = make();
    omega::DrumPattern mine;
    mine.length = 48;
    mine.stepsPerQuarter = 6;
    mine.hits[bassDrum] = 0x8000f00f0001ull;
    mine.hits[closedHat] = 0x10ull;
    mine.accents = 0x1ull;
    a->setPattern (20, mine);
    a->setPattern (0, {});
    set (*a, "pattern", 21.0f);
    set (*a, "clap", 1.0f);
    set (*a, "distortionOn", 1.0f);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = make();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (b->pattern (20) == mine);
    CHECK (b->pattern (0) == omega::DrumPattern());
    CHECK (b->pattern (1) == startingPattern (1));
    CHECK (choice (*b, "pattern") == 21 && choice (*b, "clap") == 1 && choice (*b, "distortionOn") == 1);
}

void theInstrumentKnobAndSelectChoose()
{
    auto p = make();
    for (int place = 0; place < numPlaces; ++place)
        for (int select = 0; select < 2; ++select)
        {
            set (*p, "instrument", (float) place);
            set (*p, "clap", (float) select);
            CHECK (p->chosen() == (place == cymbalOrClap && select == 1 ? (int) clap : places[(size_t) place]));
        }
}

// The mouse on the panel, at a place measured on the owner's picture.
struct Panel
{
    explicit Panel (Rd6Processor& p) : window (p.createEditor()) {}
    void click (float px, float py)
    {
        auto* content = window->getChildComponent (0);
        const auto at = Printer::at (px, py).toInt();
        auto* target = content->getComponentAt (at);
        CHECK (target != nullptr && target != content);
        if (target == nullptr)
            return;
        const auto local = target->getLocalPoint (content, at).toFloat();
        const auto time = juce::Time::getCurrentTime();
        const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), local, juce::ModifierKeys::leftButtonModifier,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, target, target, time, local, time, 1, false);
        target->mouseDown (e);
        target->mouseUp (e);
    }
    void key (int which) { click (Printer::keyX (which), Printer::keyRow); }
    void instrument (int place) { click (print::places[(size_t) place].nameX, print::places[(size_t) place].y); }

    std::unique_ptr<juce::AudioProcessorEditor> window;
};

void nothingOverlaps()
{
    auto p = make();
    Panel panel (*p);
    auto* editor = dynamic_cast<omega::ui::PanelEditor*> (panel.window.get());
    CHECK (editor != nullptr && editor->overlaps().isEmpty());
    if (editor != nullptr)
        for (const auto& o : editor->overlaps())
            std::printf ("overlap: %s\n", o.toRawUTF8());
}

// Every preset is heard, never over full, and as loud as every other product's.
void presetsAreAsLoudAsTheFamily()
{
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        auto p = make();
        for (const auto& [id, value] : factoryPresets()[(size_t) i].values)
            set (*p, id, value);
        set (*p, "sync", 0.0f);
        set (*p, "run", 1.0f);
        juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi;
        omega::test::LoudnessMeter meter;
        float peak = 0.0f;
        for (int n = (int) (8.0 * rate) / block; n > 0; --n)
        {
            p->processBlock (b, midi);
            peak = std::max (peak, b.getMagnitude (0, block));
            for (int s = 0; s < block; ++s)
                meter.add (b.getSample (0, s), b.getSample (b.getNumChannels() > 1 ? 1 : 0, s));
        }
        std::printf ("  %-14s %.1f LUFS, peak %.2f, VOLUME %.2f\n", factoryPresets()[(size_t) i].name, meter.lufs(), (double) peak, (double) get (*p, "volume"));
        CHECK (std::fabs (meter.lufs() + 20.0) < 2.0 && peak < 1.0f);
    }
}

void keysChooseAndWritePatterns()
{
    auto p = make();
    Panel panel (*p);
    p->setPattern (3, {});
    CHECK (choice (*p, "mode") == 0);
    panel.key (3);
    CHECK (p->selectedPattern() == 3);
    set (*p, "mode", 1.0f);
    for (int place = 0; place < numPlaces; ++place)
    {
        panel.instrument (place);
        CHECK (choice (*p, "instrument") == place);
        panel.key (place);
        panel.key (9);
        CHECK (stepsOf (p->pattern (3), p->chosen()) == (0x200ull | (1ull << place)));
        panel.key (9);
        CHECK (stepsOf (p->pattern (3), p->chosen()) == 1ull << place);
    }
    set (*p, "clap", 1.0f);
    panel.instrument (cymbalOrClap);
    panel.key (15);
    CHECK (p->pattern (3).hits[clap] == 0x8000ull && p->pattern (3).hits[cymbal] == 1ull << cymbalOrClap);
    CHECK (p->pattern (0) == startingPattern (0));
}
// Written, checked, played and kept with the panel's own keys.
void songsAreWrittenAndPlayed()
{
    auto p = make();
    Panel panel (*p);
    const auto at = [&] (float x, float y) { panel.click (x, y); };
    const auto writeNext = [&] { at (2350, 1096); };
    const auto function = [&] { at (350, 1096); };
    at (1275, 525); // TRACK WRITE
    CHECK (choice (*p, "mode") == 3);
    panel.instrument (2); // track 3
    for (const int pattern : { 1, 4, 0 })
    {
        panel.key (pattern);
        writeNext();
    }
    auto& songs = p->songs();
    CHECK (songs.length (2) == 3 && songs.pattern (2, 0) == 1 && songs.pattern (2, 1) == 4 && songs.pattern (2, 2) == 0 && songs.length (0) == 0);
    function();
    panel.key (0); // bar 1
    CHECK (p->selectedPattern() == 1);
    writeNext();
    CHECK (p->selectedPattern() == 4);
    function();
    at (2350, 933); // the sign on bar 2
    CHECK (songs.sign (2) == 1);
    at (463.0f + 112.9f * 15, 1244); // INS
    CHECK (songs.length (2) == 4 && songs.pattern (2, 1) == 4 && songs.pattern (2, 2) == 4);
    at (463.0f + 112.9f * 14, 1244); // DEL
    CHECK (songs.length (2) == 3 && songs.pattern (2, 2) == 0);

    at (1300, 585); // TRACK PLAY, in the DAW's time: a bar every four quarters
    CHECK (choice (*p, "mode") == 2);
    Host host;
    p->setPlayHead (&host);
    set (*p, "run", 1.0f);
    juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    for (const auto& [ppq, pattern] : { std::pair { 0.0, 1 }, { 5.0, 4 }, { 9.0, 0 }, { 13.0, 1 }, { 6.0, 4 } })
    {
        host.ppq = ppq;
        p->processBlock (b, midi);
        CHECK (p->playingPattern() == pattern && p->playingBar() == (int) (ppq / 4.0) % 3);
    }
    p->setPlayHead (nullptr);

    juce::MemoryBlock saved;
    p->getStateInformation (saved);
    auto q = make();
    q->setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (q->songs().length (2) == 3 && q->songs().pattern (2, 1) == 4 && q->songs().sign (2) == 1 && q->songMode() == Rd6Processor::SongMode::play);
    q->getPresets().loadFactory (1); // a sound leaves them alone
    CHECK (q->songs().length (2) == 3);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    followsTheSong();
    everythingIsSaved();
    theInstrumentKnobAndSelectChoose();
    nothingOverlaps();
    presetsAreAsLoudAsTheFamily();
    keysChooseAndWritePatterns();
    songsAreWrittenAndPlayed();
    std::printf (failures == 0 ? "All RD-6 processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
