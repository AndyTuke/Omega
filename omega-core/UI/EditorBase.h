#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace omega
{
class ProcessorBase;

// Shared base for every Omega editor. For now it draws the product name and version;
// the shared editor shell (look and feel, status bar, preset bar) grows here.
class EditorBase : public juce::AudioProcessorEditor
{
public:
    explicit EditorBase (ProcessorBase&);

    void paint (juce::Graphics&) override;
    void resized() override {}

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EditorBase)
};
} // namespace omega
