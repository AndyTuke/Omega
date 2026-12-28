#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace omega::ui
{
class PatchPanel;
class StatusBar;
} // namespace omega::ui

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

    // The editor's patch area, for a window that draws the cables across several panels (Omega
    // Rack); null for an editor with none.
    virtual omega::ui::PatchPanel* patchPanel() noexcept { return nullptr; }

    // Shown inside another window (docs/design-ui-family.md, "Panels inside another window"): the
    // editor's status messages go to that window's one status bar, its top bar is not shown
    // (the window has its own), and its patch panel draws only its jacks (the window's cable layer
    // draws the cables). The window shows the panel above its status strip.
    // presetSelector() is then the window's to place, above the panel.
    virtual void showInside (omega::ui::StatusBar& windowStatus) { juce::ignoreUnused (windowStatus); }
    virtual juce::Component* presetSelector() noexcept { return nullptr; }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EditorBase)
};
} // namespace omega
