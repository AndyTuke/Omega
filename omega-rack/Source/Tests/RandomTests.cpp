// Throws random commands at one instrument, as nobody would by hand: omega-random-tests <type> [seed] [steps] [say]
//
// Knobs to any value, notes and controllers, MIDI clock, clicks, drags and wheel turns anywhere on the panel, presets, a
// project saved and loaded, the DAW starting, stopping and jumping, and blocks of every size. After each step every sample
// must be a number and no louder than a fault would be. Afterwards a preset must sound as it does on a fresh instrument, and
// a stop must leave no sent note on. A failure names its last steps; the same seed does the same again, and "say" prints each.
//
// It never touches the preset bar, the one place that writes and deletes the user's files.

#include "Plugin/InstrumentRegistry.h"
#include "UI/PresetBar.h"

#include <Tests/NoDialogs.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <set>

namespace
{
constexpr double rate = 48000.0;
constexpr int maxBlock = 512;
constexpr float loudestAllowed = 1.01f; // what leaves an instrument is held to full scale

struct Song : juce::AudioPlayHead
{
    bool playing = true;
    double ppq = 0.0, bpm = 120.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (bpm);
        p.setIsPlaying (playing);
        return p;
    }
};

// An instrument in its DAW, with what comes out of it looked at.
struct Played
{
    explicit Played (const omega::rack::InstrumentType& type) : instrument (type.create())
    {
        instrument->setCanSyncToHost (true);
        instrument->setPlayHead (&song);
        instrument->setRateAndBufferSizeDetails (rate, maxBlock);
        instrument->prepareToPlay (rate, maxBlock);
    }
    ~Played() { instrument->setPlayHead (nullptr); }

    // One block; false if any sample of it is wrong.
    bool play (int samples, juce::MidiBuffer& midi)
    {
        juce::AudioBuffer<float> buffer (std::max (2, instrument->getTotalNumOutputChannels()), samples);
        buffer.clear();
        instrument->processBlock (buffer, midi);
        for (const auto m : midi)
        {
            const auto message = m.getMessage();
            const auto key = message.getChannel() * 128 + message.getNoteNumber();
            if (message.isNoteOn())
                sentOn.insert (key);
            else if (message.isNoteOff())
                sentOn.erase (key);
        }
        if (song.playing)
            song.ppq += samples / rate * song.bpm / 60.0;
        bool fine = true;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int n = 0; n < samples; ++n)
            {
                const float v = buffer.getSample (ch, n);
                fine = fine && std::isfinite (v) && std::fabs (v) < loudestAllowed;
                loudest = std::max (loudest, std::fabs (v));
                power += (double) v * v;
            }
        return fine;
    }

    // How loud the first preset is over three seconds from the start, with a note now and then for those that wait for one.
    double loudnessOfFirstPreset()
    {
        instrument->restoreDefaultState();
        instrument->getPresets().loadFactory (0);
        instrument->startSequencer(); // a preset leaves RUN as the player had it
        song = {};
        juce::MidiBuffer midi;
        for (int b = 0; b < 40; ++b) // what sounded before fades out
            play (maxBlock, midi), midi.clear();
        power = 0.0;
        for (int b = 0; b < 280; ++b)
        {
            midi.clear();
            if (b % 47 == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 48, 1.0f), 0);
            if (b % 47 == 30)
                midi.addEvent (juce::MidiMessage::noteOff (1, 48), 0);
            play (maxBlock, midi);
        }
        return 10.0 * std::log10 (power / (280 * maxBlock) + 1.0e-12);
    }

    Song song;
    std::unique_ptr<omega::SynthProcessor> instrument;
    std::set<int> sentOn;
    float loudest = 0.0f;
    double power = 0.0;
};

class Storm : private juce::Timer
{
public:
    Storm (const omega::rack::InstrumentType& t, int seed, int numSteps, bool sayAll)
        : type (t), random (seed), left (numSteps), say (sayAll), played (t)
    {
        // The OXI ONE's panel can open the system's file window from a pad; its own tests press its keys at random.
        if (std::strcmp (type.info->typeId, "oxione") != 0)
            editor.reset (played.instrument->createEditorAndMakeActive());
        startTimer (1); // from the message loop, so that the panel's own timers and messages come in between
    }
    ~Storm() override
    {
        if (editor != nullptr)
            played.instrument->editorBeingDeleted (editor.get());
    }

    bool passed = true;

private:
    void did (const juce::String& what)
    {
        if (say)
            std::printf ("%s\n", what.toRawUTF8());
        last.push_back (what);
        if (last.size() > 15)
            last.pop_front();
    }

    void fail (const juce::String& why)
    {
        passed = false;
        std::printf ("  WRONG: %s. Its last steps:\n", why.toRawUTF8());
        for (const auto& l : last)
            std::printf ("    %s\n", l.toRawUTF8());
    }

    void timerCallback() override
    {
        for (int i = 0; i < 25 && left > 0 && passed; ++i, --left)
            step();
        if (left > 0 && passed)
            return;
        stopTimer();
        if (passed)
            finish();
        juce::MessageManager::getInstance()->stopDispatchLoop();
    }

    void step()
    {
        juce::MidiBuffer midi;
        const int samples = random.nextInt (8) == 0 ? 1 + random.nextInt (3) : 1 + random.nextInt (maxBlock);
        const int at = random.nextInt (samples);
        switch (const int what = random.nextInt (100))
        {
            default:
                if (what < 40)
                    turnAKnob();
                else if (what < 70)
                    clickSomewhere();
                break;
            case 70: case 71: case 72: case 73: case 74: case 75: case 76: case 77: case 78: case 79: case 80: case 81:
            {
                const int note = random.nextInt (128), channel = 1 + (random.nextInt (4) == 0 ? random.nextInt (16) : 0);
                const bool on = random.nextInt (3) != 0;
                midi.addEvent (on ? juce::MidiMessage::noteOn (channel, note, (juce::uint8) (1 + random.nextInt (127))) : juce::MidiMessage::noteOff (channel, note), at);
                did ((on ? "note on " : "note off ") + juce::String (note) + " on channel " + juce::String (channel));
                break;
            }
            case 82: case 83:
            {
                const int cc = random.nextInt (128), value = random.nextInt (128);
                midi.addEvent (juce::MidiMessage::controllerEvent (1, cc, value), at);
                did ("controller " + juce::String (cc) + " to " + juce::String (value));
                break;
            }
            case 84:
                midi.addEvent (juce::MidiMessage::pitchWheel (1, random.nextInt (16384)), at);
                did ("pitch wheel");
                break;
            case 85: case 86: case 87: case 88:
                for (int n = 0; n < samples; n += 1 + random.nextInt (400))
                    midi.addEvent (juce::MidiMessage::midiClock(), n);
                did ("MIDI clocks");
                break;
            case 89: midi.addEvent (juce::MidiMessage::midiStart(), at); did ("MIDI start"); break;
            case 90: midi.addEvent (juce::MidiMessage::midiStop(), at); did ("MIDI stop"); break;
            case 91: midi.addEvent (juce::MidiMessage::midiContinue(), at); did ("MIDI continue"); break;
            case 92:
                played.song.playing = ! played.song.playing;
                did (played.song.playing ? "DAW plays" : "DAW stops");
                break;
            case 93:
                played.song.ppq = random.nextInt (4) == 0 ? 0.0 : random.nextDouble() * 1000.0;
                did ("DAW jumps to " + juce::String (played.song.ppq));
                break;
            case 94:
                played.song.bpm = 20.0 + 380.0 * random.nextDouble();
                did ("DAW's tempo " + juce::String (played.song.bpm));
                break;
            case 95: case 96:
            {
                const auto names = played.instrument->getPresets().factoryNames();
                const int n = random.nextInt (std::max (1, names.size()));
                did ("preset " + names[n]);
                played.instrument->getPresets().loadFactory (n);
                break;
            }
            case 97:
            {
                did ("project saved and loaded");
                juce::MemoryBlock saved;
                played.instrument->getStateInformation (saved);
                played.instrument->setStateInformation (saved.getData(), (int) saved.getSize());
                break;
            }
            case 98: midi.addEvent (juce::MidiMessage::allNotesOff (1), at); did ("all notes off"); break;
            case 99:
                did ("prepared again");
                played.instrument->prepareToPlay (rate, maxBlock);
                break;
        }
        if (! played.play (samples, midi))
            fail ("a sample that is not a number, or far too loud (loudest " + juce::String (played.loudest) + ")");
    }

    void turnAKnob()
    {
        const auto& all = played.instrument->getParameters();
        if (all.isEmpty())
            return;
        auto* p = all[random.nextInt (all.size())];
        const int end = random.nextInt (5);
        const float value = end == 0 ? 0.0f : end == 1 ? 1.0f : random.nextFloat();
        did (p->getName (60) + " to " + juce::String (value, 3));
        p->setValueNotifyingHost (value);
    }

    // The mouse over, down, perhaps dragged, and up, or its wheel, on whatever is at a random place.
    void clickSomewhere()
    {
        if (editor == nullptr)
            return;
        const juce::Point<int> from (random.nextInt (editor->getWidth()), random.nextInt (editor->getHeight()));
        juce::Component::SafePointer<juce::Component> on = editor->getComponentAt (from);
        if (on == nullptr || dynamic_cast<omega::ui::PresetBar*> (on.getComponent()) != nullptr || on->findParentComponentOfClass<omega::ui::PresetBar>() != nullptr)
            return;
        const int keys = random.nextInt (8), how = random.nextInt (10);
        const int held = keys == 0 ? juce::ModifierKeys::shiftModifier : keys == 1 ? juce::ModifierKeys::commandModifier : 0;
        const int button = random.nextInt (8) == 0 ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier;
        const auto source = juce::Desktop::getInstance().getMainMouseSource();
        const auto now = juce::Time::getCurrentTime();
        const auto event = [&] (juce::Point<int> place, int mods, bool dragged)
        {
            return juce::MouseEvent (source, on->getLocalPoint (editor.get(), place).toFloat(), juce::ModifierKeys (mods), juce::MouseInputSource::defaultPressure,
                                     juce::MouseInputSource::defaultOrientation, juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX,
                                     juce::MouseInputSource::defaultTiltY, on, on, now, on->getLocalPoint (editor.get(), from).toFloat(), now, 1, dragged);
        };
        did ((how == 0 ? "wheel at " : how < 4 ? "drag from " : "click at ") + from.toString() + (held != 0 ? " with Shift or Ctrl" : "") + (button == juce::ModifierKeys::rightButtonModifier ? ", right button" : ""));
        on->mouseEnter (event (from, held, false));
        if (how == 0 && on != nullptr)
            on->mouseWheelMove (event (from, held, false), { 0.0f, random.nextFloat() * 2.0f - 1.0f, false, false, false });
        if (how != 0 && on != nullptr)
            on->mouseDown (event (from, held | button, false));
        auto to = from;
        for (int i = 0; how > 0 && how < 4 && i < 3 && on != nullptr; ++i)
        {
            to += juce::Point<int> (random.nextInt (121) - 60, random.nextInt (121) - 60);
            on->mouseDrag (event (to, held | button, true));
        }
        if (how != 0 && on != nullptr)
            on->mouseUp (event (to, held | button, to != from));
        if (random.nextInt (12) == 0 && how != 0 && on != nullptr)
            on->mouseDoubleClick (event (to, held | button, false));
        if (on != nullptr)
            on->mouseExit (event (to, held, false));
        juce::PopupMenu::dismissAllActiveMenus();
    }

    void finish()
    {
        did ("the storm is over");
        const float loudest = played.loudest;
        // Everything let go and stopped: a sequencer must have ended every note it sent.
        played.song.playing = false;
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::midiStop(), 0);
        for (int channel = 1; channel <= 16; ++channel)
            midi.addEvent (juce::MidiMessage::allNotesOff (channel), 0);
        played.instrument->restoreDefaultState();
        for (int b = 0; b < 300; ++b)
            played.play (maxBlock, midi), midi.clear();
        if (! played.sentOn.empty())
            fail (juce::String (played.sentOn.size()) + " sent notes never ended");

        Played other (type);
        const double after = played.loudnessOfFirstPreset(), fresh = other.loudnessOfFirstPreset();
        std::printf ("  loudest %.2f; its first preset %.1f dB, on a fresh one %.1f dB\n", (double) loudest, after, fresh);
        if (std::fabs (after - fresh) > 6.0 && std::max (after, fresh) > -80.0)
        {
            fail ("the first preset does not sound as it does on a fresh one");
            const auto ours = played.instrument->stateAsXml(), theirs = other.instrument->stateAsXml();
            listDifferences (*ours, *theirs, "    ");
        }
    }

    // What the two saved states do not have in common: where to look for what a preset left behind.
    static void listDifferences (const juce::XmlElement& ours, const juce::XmlElement& theirs, const juce::String& in)
    {
        const auto name = in + ours.getTagName() + " " + ours.getStringAttribute ("id");
        for (int i = 0; i < ours.getNumAttributes(); ++i)
        {
            const auto& a = ours.getAttributeName (i);
            const juce::String one = ours.getAttributeValue (i), two = theirs.getStringAttribute (a);
            int at = 0;
            while (at < one.length() && one[at] == two[at])
                ++at;
            if (one != two)
                std::printf ("%s: %s from letter %d is %s, on a fresh one %s\n", name.toRawUTF8(), a.toRawUTF8(), at, one.substring (at, at + 60).toRawUTF8(), two.substring (at, at + 60).toRawUTF8());
        }
        const auto *a = ours.getFirstChildElement(), *b = theirs.getFirstChildElement();
        for (; a != nullptr && b != nullptr; a = a->getNextElement(), b = b->getNextElement())
            listDifferences (*a, *b, in);
    }

    const omega::rack::InstrumentType& type;
    juce::Random random;
    int left;
    const bool say;
    Played played;
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    std::deque<juce::String> last;
};
} // namespace

int main (int argc, char** argv)
{
    std::setvbuf (stdout, nullptr, _IONBF, 0);
    juce::ScopedJuceInitialiser_GUI juceRuntime;
    const auto* type = argc > 1 ? omega::rack::findInstrument (argv[1]) : nullptr;
    if (type == nullptr)
    {
        std::printf ("which instrument?\n");
        return 1;
    }
    const int seed = argc > 2 ? std::atoi (argv[2]) : 1, steps = argc > 3 ? std::atoi (argv[3]) : 6000;
    std::printf ("%s, seed %d, %d steps\n", argv[1], seed, steps);
    Storm storm (*type, seed, steps, argc > 4);
    juce::MessageManager::getInstance()->runDispatchLoop();
    std::printf (storm.passed ? "PASS\n" : "FAIL\n");
    return storm.passed ? 0 : 1;
}
