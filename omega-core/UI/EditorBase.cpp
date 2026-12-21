#include "UI/EditorBase.h"
#include "Plugin/BuildNumber.h"
#include "Plugin/ProcessorBase.h"

namespace omega
{
EditorBase::EditorBase (ProcessorBase& p)
    : AudioProcessorEditor (p)
{
    setSize (640, 400);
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
