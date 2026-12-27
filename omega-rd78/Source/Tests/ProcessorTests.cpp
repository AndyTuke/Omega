// Unit tests for the RD-78 driven as a host drives it, and with the mouse on its panel. Run by CTest.

#include "Plugin/Rd78FactoryPresets.h"
#include "Plugin/Rd78Processor.h"
#include "UI/Rd78Print.h"

#include <UI/PanelEditor.h>

#include <Tests/TestSupport.h>

#include <cmath>
#include <memory>

namespace
{
int failures = 0;

using namespace omega::rd78;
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

float get (Rd78Processor& p, const juce::String& id) { return p.getState().getRawParameterValue (id)->load(); }
int choice (Rd78Processor& p, const juce::String& id) { return (int) std::lround (get (p, id)); }

void set (Rd78Processor& p, const juce::String& id, float value)
{
    auto* parameter = p.getState().getParameter (id);
    CHECK (parameter != nullptr);
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

std::unique_ptr<Rd78Processor> make()
{
    auto p = std::make_unique<Rd78Processor>();
    set (*p, "run", 0.0f);
    p->prepareToPlay (rate, block);
    juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    p->processBlock (b, midi); // a START already on when it is loaded does not start it, so it must be seen off first
    return p;
}

// The loudness of a quarter of a second, after a note.
float played (Rd78Processor& p, int note)
{
    juce::AudioBuffer<float> all (p.getTotalNumOutputChannels(), 24 * block);
    for (int b = 0; b < 24; ++b)
    {
        juce::MidiBuffer midi;
        if (b == 0 && note > 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, note, 1.0f), 100);
        juce::AudioBuffer<float> piece (all.getArrayOfWritePointers(), all.getNumChannels(), b * block, block);
        p.processBlock (piece, midi);
    }
    return all.getRMSLevel (0, 0, all.getNumSamples());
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
    mine.hits[longGuiro] = 0x10ull;
    mine.accents = 0x1ull;
    a->setPattern (20, mine);
    a->setPattern (0, {});
    set (*a, "rhythm", 21.0f);
    set (*a, "variation", 9.0f);
    set (*a, "fadeOut", 2.0f);
    set (*a, "instrument8", 1.0f);
    set (*a, Rd78Processor::muteId (3), 1.0f);
    juce::MemoryBlock saved;
    a->getStateInformation (saved);

    auto b = make();
    b->setStateInformation (saved.getData(), (int) saved.getSize());
    CHECK (b->pattern (20) == mine);
    CHECK (b->pattern (0) == omega::DrumPattern());
    CHECK (b->pattern (1) == startingPattern (1));
    CHECK (choice (*b, "rhythm") == 21 && choice (*b, "variation") == 9 && choice (*b, "fadeOut") == 2 && choice (*b, "instrument8") == 1);
    CHECK (choice (*b, Rd78Processor::muteId (3)) == 1 && choice (*b, Rd78Processor::muteId (2)) == 0);
}

void theInstrumentSwitchesChoose()
{
    auto p = make();
    for (int place = 0; place < numPlaces; ++place)
    {
        set (*p, "instrument", (float) place);
        CHECK (p->chosen() == places[(size_t) place].voice);
        if (place >= firstSwitched && place < firstSwitched + numInstrumentSwitches)
        {
            set (*p, "instrument" + juce::String (place + 1), 1.0f);
            CHECK (p->chosen() == places[(size_t) place].other);
        }
    }
}

// The mouse on the panel, at a place measured on the owner's picture.
struct Panel
{
    explicit Panel (Rd78Processor& p) : window (p.createEditor()) {}
    void click (float px, float py, bool right = false)
    {
        auto* content = window->getChildComponent (0);
        const auto at = print::spot (px, py);
        auto* target = content->getComponentAt (at);
        CHECK (target != nullptr && target != content);
        if (target == nullptr)
            return;
        const auto local = target->getLocalPoint (content, at).toFloat();
        const auto time = juce::Time::getCurrentTime();
        const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), local,
                                  right ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, target, target, time, local, time, 1, false);
        target->mouseDown (e);
        target->mouseUp (e);
    }
    void key (int which, bool right = false) { click (print::keyX (which), print::keyRow, right); }
    void function() { click (print::functionX, print::keyRow); }
    void clear() { click (124, 694); }
    void group() { click (1875, 694); }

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

void keysChooseRhythms()
{
    auto p = make();
    const auto mine = p->pattern (0);
    Panel panel (*p);
    set (*p, "rhythm", 0.0f);
    for (int key = 0; key < 16; ++key)
    {
        panel.key (key);
        CHECK (choice (*p, "rhythm") == 2 * (key + 1));
    }
    panel.group();
    CHECK (choice (*p, "rhythm") == 33);
    panel.key (3);
    CHECK (choice (*p, "rhythm") == 9 && juce::String (rhythms[9].name).containsIgnoreCase ("tango"));
    panel.function();
    CHECK (choice (*p, "rhythm") == 1);
    panel.group();
    CHECK (choice (*p, "rhythm") == 0 && p->selectedPattern() == 0 && p->pattern (0) == mine);

    // A right-click mutes what is printed under the key, and brings it back.
    set (*p, "sync", 0.0f);
    set (*p, "run", 1.0f);
    const auto loudestOfABar = [&p]
    {
        float most = 0.0f;
        for (int i = 0; i < 8; ++i)
            most = std::max (most, played (*p, 0));
        return most;
    };
    const float loud = loudestOfABar();
    CHECK (loud > 0.005f);
    for (int key = 1; key < 16; ++key)
        panel.key (key, true);
    panel.key (0, true);
    CHECK (choice (*p, Rd78Processor::muteId (0)) == 1 && choice (*p, "rhythm") == 0);
    for (int i = 0; i < 6; ++i)
        played (*p, 0); // what is ringing dies away
    CHECK (loudestOfABar() < 0.001f * loud);
    panel.key (0, true);
    CHECK (loudestOfABar() > 0.1f * loud);
}

// Two bars of every rhythm and every preset: heard, and within the converter's range.
void nothingIsSilentOrTooLoud()
{
    const auto peakOf = [] (Rd78Processor& p)
    {
        set (p, "sync", 0.0f);
        set (p, "run", 1.0f);
        juce::AudioBuffer<float> b (p.getTotalNumOutputChannels(), block);
        juce::MidiBuffer midi;
        const int blocks = (int) (8.0 * 60.0 / get (p, "tempo") * rate) / block;
        float peak = 0.0f;
        for (int i = 0; i < blocks; ++i)
        {
            p.processBlock (b, midi);
            peak = std::max (peak, b.getMagnitude (0, block));
        }
        return peak;
    };
    float least = 9.0f, most = 0.0f;
    for (int r = 0; r < numRhythms; ++r)
    {
        auto p = make();
        set (*p, "rhythm", (float) r);
        const float peak = peakOf (*p);
        least = std::min (least, peak);
        most = std::max (most, peak);
    }
    std::printf ("  rhythms: peaks %.2f to %.2f\n", (double) least, (double) most);
    CHECK (least > 0.2f && most < 1.0f);
    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        auto p = make();
        for (const auto& [id, value] : factoryPresets()[(size_t) i].values)
            set (*p, id, value);
        const float peak = peakOf (*p);
        std::printf ("  %-18s peak %.2f\n", factoryPresets()[(size_t) i].name, (double) peak);
        CHECK (peak > 0.2f && peak < 1.0f);
    }
}

void manualVariesTheNextBar()
{
    auto p = make();
    set (*p, "rhythm", 22.0f);
    set (*p, "tempo", 240.0f);
    set (*p, "sync", 0.0f);
    set (*p, "variation", (float) (variationOff + 3));
    set (*p, "variationAuto", 0.0f);
    set (*p, "run", 1.0f);
    Panel panel (*p);
    juce::AudioBuffer<float> b (p->getTotalNumOutputChannels(), block);
    juce::MidiBuffer midi;
    const auto barsVaried = [&]
    {
        int changes = 0;
        bool was = p->isVarying();
        for (int i = 0; i < (int) (4 * rate) / block; ++i) // four bars
        {
            p->processBlock (b, midi);
            if (p->isVarying() && ! was)
                ++changes;
            was = p->isVarying();
        }
        return changes;
    };
    CHECK (barsVaried() == 0);
    panel.clear();
    CHECK (barsVaried() == 1);
    CHECK (barsVaried() == 0);
    panel.click (151, 774); // to AUTO: the last of every four
    CHECK (choice (*p, "variationAuto") == 1);
    CHECK (barsVaried() == 1);
}

void keysWritePatterns()
{
    auto p = make();
    Panel panel (*p);
    p->setPattern (0, {});
    p->setPattern (3, {});
    panel.click (1030, 510); // PLAY
    CHECK (choice (*p, "mode") == playPattern);
    panel.key (3);
    CHECK (p->selectedPattern() == 3);
    panel.group();
    CHECK (p->selectedPattern() == 19);
    panel.group();
    panel.click (1030, 537); // WRITE
    CHECK (choice (*p, "mode") == writePattern);
    panel.click (560, 389); // CY
    CHECK (p->chosen() == cymbal);
    panel.key (0);
    panel.key (9);
    CHECK (p->pattern (3).hits[cymbal] == 0x201ull);
    panel.key (9);
    CHECK (p->pattern (3).hits[cymbal] == 0x1ull);
    panel.click (640, 548); // AC
    panel.key (4);
    CHECK (p->pattern (3).accents == 0x10ull && p->pattern (3).hits[cymbal] == 0x1ull);
    panel.click (681, 447); // 9, high bongo or guiro
    CHECK (p->chosen() == highBongo);
    panel.click (print::instrumentSwitchX + 14, print::instrumentSwitchRows[1]);
    CHECK (p->chosen() == guiro);
    panel.key (15);
    CHECK (p->pattern (3).hits[guiro] == 0x8000ull && p->pattern (3).hits[highBongo] == 0 && p->pattern (0) == omega::DrumPattern());
    panel.click (1030, 401); // RHYTHM
    CHECK (choice (*p, "mode") == playRhythm);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    followsTheSong();
    everythingIsSaved();
    theInstrumentSwitchesChoose();
    nothingOverlaps();
    keysChooseRhythms();
    nothingIsSilentOrTooLoud();
    manualVariesTheNextBar();
    keysWritePatterns();
    std::printf (failures == 0 ? "All RD-78 processor tests passed\n" : "%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
