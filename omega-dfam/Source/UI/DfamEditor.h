#pragma once

#include <UI/PanelEditor.h>

namespace omega::dfam
{
class DfamProcessor;

// The DFAM front panel, laid out where the original has everything: the two oscillators and their
// envelope amounts on the left, the mixer, the filter and amplifier on the right, the eight-step
// sequencer along the foot and the 24-jack patch bay down the right-hand edge.
class DfamEditor : public omega::ui::PanelEditor
{
public:
    explicit DfamEditor (DfamProcessor&);

private:
    void addControls();
    void addSequencer();
    void addPatchJacks();

    DfamProcessor& processor;
};
} // namespace omega::dfam
