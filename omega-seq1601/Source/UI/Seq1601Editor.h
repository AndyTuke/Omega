#pragma once

#include <UI/PanelEditor.h>

namespace omega::seq1601
{
class Seq1601Processor;

// The 1601's front panel: sixteen lit sliders under their gate switches, the clock, and the two quantizers, with the way
// the signals go drawn between them in orange.
class Seq1601Editor : public omega::ui::PanelEditor
{
public:
    explicit Seq1601Editor (Seq1601Processor&);
};
} // namespace omega::seq1601
