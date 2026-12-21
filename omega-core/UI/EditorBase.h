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

    // "v0.1.0  |  built 21 Dec 2026 21:46  |  060e8d2": the version, when this binary was built and
    // from which commit ("+" if there were uncommitted changes), for the corner of every panel.
    static juce::String versionText();
    void resized() override {}

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EditorBase)
};
} // namespace omega
