#include "UI/EditorBase.h"
#include "Plugin/BuildVersion.h"
#include "Plugin/ProcessorBase.h"

namespace omega
{
EditorBase::EditorBase (ProcessorBase& p)
    : AudioProcessorEditor (p)
{
    setSize (640, 400);
}

juce::String EditorBase::versionText()
{
    const auto& b = buildVersion();
    return juce::String ("v") + b.version + "  |  built " + b.time + "  |  " + b.commit;
}

void EditorBase::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (20.0f));
    g.drawFittedText (processor.getName() + " v" + buildVersion().version,
                      getLocalBounds(), juce::Justification::centred, 1);
}
} // namespace omega
