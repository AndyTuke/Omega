// Renders a plugin's editor to a PNG so a layout change can be looked at without a host. Shared by
// every product's preview program: the product links its plugin target, which supplies
// createPluginFilter().
// Usage: <preview> <output.png> [preset N] [cable <inputId> <outputLabel>] [click x y] [hit x y] [scale S] [text]
//   "preset N" loads factory preset N and prints its cables; "cable" patches one input before drawing;
//   "click" presses the mouse at a reference-pixel position; "hit" reports what is there; "scale" draws S times
//   the size (1), as on a high-resolution screen; "text" also writes the lettering beside it, for check-panels.py. The time to draw the whole panel is printed.
#include "TextMap.h"

#include <Plugin/ProcessorBase.h>
#include <UI/PanelEditor.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdio>
#include <typeinfo>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2)
        return 2;

    std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());
    auto& base = static_cast<omega::ProcessorBase&> (*processor);

    for (int i = 2; i < argc; ++i)
    {
        const juce::String arg (argv[i]);
        if (arg == "preset" && i + 1 < argc)
        {
            base.getPresets().loadFactory (juce::String (argv[i + 1]).getIntValue());
            std::printf ("preset: %s\n", base.getPresets().currentName().toRawUTF8());
            for (auto* p : processor->getParameters())
                if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
                    if (withId->paramID.startsWith ("cable.") && p->getValue() > 0.0f)
                        std::printf ("  %s <- %s\n", withId->paramID.toRawUTF8(), p->getCurrentValueAsText().toRawUTF8());
        }
        else if (arg == "cable" && i + 2 < argc)
        {
            if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (base.getState().getParameter ("cable." + juce::String (argv[i + 1]))))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) p->choices.indexOf (argv[i + 2])));
        }
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor->createEditorAndMakeActive());
    editor->setVisible (true);

    if (auto* panel = dynamic_cast<omega::ui::PanelEditor*> (editor.get()))
    {
        for (const auto& line : panel->overlaps())
            std::printf ("OVERLAP %s\n", line.toRawUTF8());
        if (panel->overlaps().isEmpty())
            std::printf ("no overlapping controls\n");
    }

    // Let the cables settle, press what was asked for, and let the lamps follow; then stop the message loop.
    const auto press = [&]
    {
        for (int i = 2; i + 2 < argc; ++i)
        {
            const juce::String arg (argv[i]);
            if (arg != "hit" && arg != "click")
                continue;
            auto* content = editor->getChildComponent (0);
            const juce::Point<int> p (juce::String (argv[i + 1]).getIntValue(), juce::String (argv[i + 2]).getIntValue());
            auto* target = content->getComponentAt (p);
            if (arg == "hit")
                std::printf ("hit %d,%d -> %s\n", p.x, p.y, target == nullptr ? "nothing" : typeid (*target).name());
            else if (target != nullptr)
            {
                const auto local = target->getLocalPoint (content, p).toFloat();
                auto source = juce::Desktop::getInstance().getMainMouseSource();
                const juce::MouseEvent e (source, local, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, target, target,
                                          juce::Time::getCurrentTime(), local, juce::Time::getCurrentTime(), 1, false);
                target->mouseDown (e);
                target->mouseUp (e);
            }
        }
    };
    juce::Timer::callAfterDelay (1500, press);
    juce::Timer::callAfterDelay (1900, [] { juce::MessageManager::getInstance()->stopDispatchLoop(); });
    juce::MessageManager::getInstance()->runDispatchLoop();

    float scale = 1.0f;
    for (int i = 2; i + 1 < argc; ++i)
        if (juce::String (argv[i]) == "scale")
            scale = juce::jlimit (0.25f, 4.0f, juce::String (argv[i + 1]).getFloatValue());
    if (juce::StringArray (argv + 2, argc - 2).contains ("text"))
    {
        omega::tests::TextMap::write (*editor, scale, juce::File (juce::String::fromUTF8 (argv[1])));
        return 0;
    }
    auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);
    const auto start = juce::Time::getMillisecondCounterHiRes(); // the second time: the pictures are loaded by now
    image = editor->createComponentSnapshot (editor->getLocalBounds(), true, scale);
    std::printf ("drawn in %.0f ms\n", juce::Time::getMillisecondCounterHiRes() - start);
    juce::File (juce::String::fromUTF8 (argv[1])).deleteFile();
    juce::FileOutputStream out (juce::File (juce::String::fromUTF8 (argv[1])));
    juce::PNGImageFormat().writeImageToStream (image, out);
    return 0;
}
