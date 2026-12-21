#pragma once

#include <UI/PanelEditor.h>

namespace omega::subharmonicon
{
class SubharmoniconProcessor;

// The Subharmonicon front panel: two oscillators each with two subharmonics across the middle, the
// two four-step sequencers and four rhythm generators on the left, the filter and envelopes on the
// right, and the 32-point patch bay down the right-hand edge.
class SubharmoniconEditor : public omega::ui::PanelEditor
{
public:
    explicit SubharmoniconEditor (SubharmoniconProcessor&);

private:
    void addSequencers();
    void addTransport();
    void addOscillators();
    void addFilterSection();
    void addPatchJacks();

    SubharmoniconProcessor& processor;
};
} // namespace omega::subharmonicon
