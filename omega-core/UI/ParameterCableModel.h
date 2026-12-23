#pragma once

#include "UI/CableModel.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>
#include <vector>

namespace omega
{
class ProcessorBase;
}

namespace omega::ui
{
// The cables of one instrument, one bay: every cable is its input's parameter (`<prefix><id>`), so
// patching saves, restores and automates, and the audio thread reads it as any other parameter. A
// cable's colour, the input it is stacked on and its place in a stack are non-parameter properties of
// the state tree (`cableColour.<id>`, `cableFrom.<id>`, `cableOrder.<id>`), saved with the project.
//
// Its callbacks (choice and appearance) arrive on the message thread. The state tree also changes on
// a host's save thread (copyState flushes the parameter values into it), so a tree change seen there
// is passed to the message thread rather than announced where it happened.
class ParameterCableModel : public CableModel, private juce::ValueTree::Listener, private juce::AsyncUpdater
{
public:
    // The processor whose state holds the cables; its stateTreeLock guards every read and write here.
    ParameterCableModel (omega::ProcessorBase&, const PatchBay& jackLayout, const juce::String& cableIdPrefix);
    ~ParameterCableModel() override;

    int numInputs() const override { return layout.numInputs(); }
    int numOutputs() const override { return layout.numOutputs(); }
    const JackDef& input (int i) const override { return layout.input (i); }
    const JackDef& output (int o) const override { return layout.output (o); }
    int bayOfInput (int) const override { return 0; }
    int bayOfOutput (int) const override { return 0; }

    int choice (int input) const override { return choices[(size_t) input]; }
    void setChoice (int input, int choice) override;
    int link (int input) const override;
    void setLink (int input, int onInput) override;
    int order (int input) const override;
    void setOrder (int input, int order) override;
    std::optional<juce::Colour> colour (int input) const override;
    void setColour (int input, std::optional<juce::Colour>) override;

    const PatchBay& jackLayout() const noexcept { return layout; }

private:
    // Only a cable look (cableColour., cableFrom., cableOrder.) changes how the cables look: the
    // parameter values APVTS writes into the tree on every knob move are ignored.
    void valueTreePropertyChanged (juce::ValueTree&, const juce::Identifier& property) override
    {
        if (property.toString().startsWith ("cable"))
            treeChanged();
    }
    void valueTreeRedirected (juce::ValueTree&) override { treeChanged(); } // a project or preset was loaded
    void treeChanged();
    void handleAsyncUpdate() override { appearanceChanged(); }

    juce::AudioProcessorValueTreeState& state;
    const juce::CriticalSection& treeLock; // its ProcessorBase's stateTreeLock
    const PatchBay layout;
    std::vector<juce::RangedAudioParameter*> parameters;
    std::vector<std::unique_ptr<juce::ParameterAttachment>> attachments;
    std::vector<int> choices;
};
} // namespace omega::ui
