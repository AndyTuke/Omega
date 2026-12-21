#pragma once

#include <UI/PanelEditor.h>

namespace omega::mother32
{
class Mother32Processor;

// The Mother-32 front panel: three rows of knobs and switches, the sequencer's buttons and step
// lights along the bottom, and the 32-point patch bay down the right-hand edge. A strip of extra
// controls under the panel holds what the real one has no knob for: host sync, the assign output's
// source and the selected step's note, gate length and ratchet.
class Mother32Editor : public omega::ui::PanelEditor
{
public:
    explicit Mother32Editor (Mother32Processor&);

private:
    void addSynthKnobs();
    void addSequencerButtons();
    void addExtraStrip();
    void addPatchJacks();

    Mother32Processor& processor;
};
} // namespace omega::mother32
