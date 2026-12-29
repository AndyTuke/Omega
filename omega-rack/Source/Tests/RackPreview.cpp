// Renders the Omega Rack window to a PNG so its layout can be looked at without a host.
// Usage: omega-rack-preview <output.png> [size W H] [slot N type] [cable fromSlot fromJack toSlot toJack]
//        [fold N] [scroll Y] [hit x y] [mixer] [set parameter value] [play] [text]
//   A slot is its name in the window, 1 to 8 or A to H; "rack" means the rack's OUT jacks ("out1".."out8").
//   "text" writes the lettering too, for tests/scripts/check-panels.py, at 2.4 times the size.
//   "hit" reports which component is under a point of the window (window pixels).
#include "Plugin/RackProcessor.h"
#include "UI/RackMixerPage.h"

#include <Tests/TextMap.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdio>
#include <functional>
#include <typeinfo>

int slotNamed (const juce::String& name)
{
    for (int s = 0; s < omega::rack::numSlots; ++s)
        if (omega::rack::RackProcessor::slotName (s) == name)
            return s;
    return omega::rack::rackJacks;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2)
        return 2;

    omega::rack::RackProcessor rack;
    rack.setCanSyncToHost (false);
    rack.transport().expectDaw (false);
    int w = 1200, h = 900;

    for (int i = 2; i < argc; ++i)
    {
        const juce::String arg (argv[i]);
        const auto next = [&] (int k) { return juce::String (argv[i + k]); };
        if (arg == "size" && i + 2 < argc)
        {
            w = next (1).getIntValue();
            h = next (2).getIntValue();
        }
        else if (arg == "slot" && i + 2 < argc)
            rack.setInstrument (slotNamed (next (1)), next (2));
        else if (arg == "cable" && i + 4 < argc)
        {
            const bool ok = rack.addCable ({ slotNamed (next (1)), next (2), slotNamed (next (3)), next (4), juce::Colours::transparentBlack });
            std::printf ("cable %s %s -> %s %s: %s\n", argv[i + 1], argv[i + 2], argv[i + 3], argv[i + 4], ok ? "ok" : "REFUSED");
        }
        else if (arg == "fold" && i + 1 < argc)
            rack.setWindowSetting (juce::Identifier ("fold" + next (1)), true);
        else if (arg == "scroll" && i + 1 < argc)
            rack.setWindowSetting ("scroll", next (1).getIntValue());
        else if (arg == "mixer")
            rack.setWindowSetting ("page", "mixer");
        else if (arg == "set" && i + 2 < argc)
        {
            if (auto* p = rack.getState().getParameter (next (1)))
                p->setValueNotifyingHost (p->convertTo0to1 (next (2).getFloatValue()));
            else
                std::printf ("no parameter %s\n", argv[i + 1]);
        }
    }
    rack.setWindowSetting ("width", w);
    rack.setWindowSetting ("height", h);

    std::unique_ptr<juce::AudioProcessorEditor> editor (rack.createEditorAndMakeActive());
    editor->setVisible (true);

    // The page's controls at every height it can have.
    std::function<void (juce::Component&)> check = [&check] (juce::Component& c)
    {
        if (auto* page = dynamic_cast<omega::rack::RackMixerPage*> (&c))
        {
            const auto was = page->getHeight();
            for (const int height : { 888, 1059, 1128 })
            {
                page->setRoom (height);
                const auto found = page->overlaps();
                std::printf ("mixer page %d high: %s\n", height, found.isEmpty() ? "no overlaps" : found.joinIntoString ("\n").toRawUTF8());
            }
            page->setRoom (was);
        }
        for (auto* child : c.getChildren())
            check (*child);
    };
    check (*editor);

    // Let the cables settle: run the message loop for a moment, then stop it from a timer.
    struct Stopper : juce::Timer { void timerCallback() override { juce::MessageManager::getInstance()->stopDispatchLoop(); } } stopper;
    // With "play" the rack sounds meanwhile, a note a third of a second to every slot, so the meters have something to show.
    struct Player : juce::Timer
    {
        explicit Player (omega::rack::RackProcessor& r) : rack (r) {}
        void timerCallback() override
        {
            juce::AudioBuffer<float> audio (rack.getTotalNumOutputChannels(), 480);
            for (int i = 0; i < 3; ++i, ++block)
            {
                juce::MidiBuffer midi;
                if (block % 32 == 0)
                    for (int channel = 1; channel <= 8; ++channel) // each slot has its own
                        midi.addEvent (juce::MidiMessage::noteOn (channel, 36 + block / 32 % 5, (juce::uint8) 110), 0);
                if (block % 32 == 24)
                    for (int channel = 1; channel <= 8; ++channel) // each slot has its own
                        midi.addEvent (juce::MidiMessage::noteOff (channel, 36 + block / 32 % 5), 0);
                rack.processBlock (audio, midi);
            }
        }
        omega::rack::RackProcessor& rack;
        int block = 0;
    } player (rack);
    if (juce::StringArray (argv, argc).contains ("play"))
    {
        rack.prepareToPlay (48000.0, 480);
        rack.transport().setSwitchedOn (true);
        player.startTimer (30);
    }
    stopper.startTimer (1500);
    juce::MessageManager::getInstance()->runDispatchLoop();

    for (int i = 2; i + 2 < argc; ++i)
        if (juce::String (argv[i]) == "hit")
        {
            const juce::Point<int> p (juce::String (argv[i + 1]).getIntValue(), juce::String (argv[i + 2]).getIntValue());
            auto* target = editor->getComponentAt (p);
            std::printf ("hit %d,%d -> %s\n", p.x, p.y, target == nullptr ? "nothing" : typeid (*target).name());
        }

    player.stopTimer();
    if (juce::StringArray (argv, argc).contains ("text"))
    {
        omega::tests::TextMap::write (*editor, 2.4f, juce::File (juce::String::fromUTF8 (argv[1])));
        editor.reset();
        return 0;
    }
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    juce::File (juce::String::fromUTF8 (argv[1])).deleteFile();
    juce::FileOutputStream out (juce::File (juce::String::fromUTF8 (argv[1])));
    juce::PNGImageFormat().writeImageToStream (image, out);
    editor.reset();
    return 0;
}
