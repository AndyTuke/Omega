// Renders the Labyrinth editor to a PNG so a layout change can be looked at without a host.
// Usage: omega-labyrinth-preview <output.png> [patch]   ("patch" plugs in a few cables first)
#include "Plugin/LabyrinthProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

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


    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    juce::File (juce::String::fromUTF8 (argv[1])).deleteFile();
    juce::FileOutputStream out (juce::File (juce::String::fromUTF8 (argv[1])));
    juce::PNGImageFormat().writeImageToStream (image, out);
    return 0;
}
