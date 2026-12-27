#include "UI/EditorBase.h"
#include "Plugin/ProcessorBase.h"

#include <OmegaBuildStamp.h>

// The version (versions.json) of the plugin this is built into, set in cmake/OmegaPlugin.cmake; a test program has none.
#ifndef OMEGA_VERSION_STRING
 #define OMEGA_VERSION_STRING "0"
#endif

namespace omega
{
EditorBase::EditorBase (ProcessorBase& p)
    : AudioProcessorEditor (p)
{
    setSize (640, 400);
}

juce::String EditorBase::versionText()
{
    return juce::String ("v" OMEGA_VERSION_STRING "  |  built " OMEGA_BUILD_TIME "  |  " OMEGA_BUILD_COMMIT);
}

void EditorBase::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (20.0f));
    g.drawFittedText (processor.getName() + " v" OMEGA_VERSION_STRING,
                      getLocalBounds(), juce::Justification::centred, 1);
}
} // namespace omega
