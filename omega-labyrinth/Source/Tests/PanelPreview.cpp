// Renders the Labyrinth editor to a PNG so a layout change can be looked at without a host.
// Usage: omega-labyrinth-preview <output.png> [patch]   ("patch" plugs in a few cables first)
#include "Plugin/LabyrinthProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdio>
#include <typeinfo>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2)
        return 2;

    std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());

    if (argc > 2 && juce::String (argv[2]) == "patch")
    {
        auto& state = static_cast<omega::ProcessorBase&> (*processor).getState();
        const auto plug = [&state] (const char* input, int choice)
        {
            auto* p = state.getParameter (juce::String ("cable.") + input);
            p->setValueNotifyingHost (p->convertTo0to1 ((float) choice));
        };
        plug ("vco1VOct", 3 + 7);   // SEQ1 CV
        plug ("fold", 3 + 9);       // SEQ2 CV
        plug ("uMix2", 3 + 2);      // NOISE
        plug ("eg2Trig", 3 + 8);    // SEQ1 TRIG
        plug ("blend", 3 + 4);      // EG1
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor->createEditorAndMakeActive());
    editor->setVisible (true);

    // Let the cables settle: run the message loop for a moment, then stop it from a timer.
    struct Stopper : juce::Timer { void timerCallback() override { juce::MessageManager::getInstance()->stopDispatchLoop(); } } stopper;
    stopper.startTimer (1800);
    juce::MessageManager::getInstance()->runDispatchLoop();


    // "hit x y" (reference coordinates): report which component the mouse would reach there.
    for (int i = 2; i + 2 < argc; ++i)
        if (juce::String (argv[i]) == "hit")
        {
            auto* content = editor->getChildComponent (0);
            const juce::Point<int> p (juce::String (argv[i + 1]).getIntValue(), juce::String (argv[i + 2]).getIntValue());
            auto* target = content->getComponentAt (p);
            std::printf ("hit %d,%d -> %s\n", p.x, p.y, target == nullptr ? "nothing" : typeid (*target).name());
        }

    // "click x y" (reference coordinates): press and release the mouse there, then print the ORDER setting.
    for (int i = 2; i + 2 < argc; ++i)
        if (juce::String (argv[i]) == "click")
        {
            auto* content = editor->getChildComponent (0);
            const juce::Point<int> p (juce::String (argv[i + 1]).getIntValue(), juce::String (argv[i + 2]).getIntValue());
            if (auto* target = content->getComponentAt (p))
            {
                const auto local = target->getLocalPoint (content, p).toFloat();
                auto source = juce::Desktop::getInstance().getMainMouseSource();
                const juce::MouseEvent e (source, local, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, target, target,
                                          juce::Time::getCurrentTime(), local, juce::Time::getCurrentTime(), 1, false);
                target->mouseDown (e);
                target->mouseUp (e);
            }
            auto& state = static_cast<omega::ProcessorBase&> (*processor).getState();
            std::printf ("click %d,%d -> order = %s\n", p.x, p.y, state.getParameter ("order")->getCurrentValueAsText().toRawUTF8());
        }

    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    juce::File (juce::String::fromUTF8 (argv[1])).deleteFile();
    juce::FileOutputStream out (juce::File (juce::String::fromUTF8 (argv[1])));
    juce::PNGImageFormat().writeImageToStream (image, out);
    return 0;
}
