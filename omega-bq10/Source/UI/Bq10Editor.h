#pragma once

#include <UI/PanelEditor.h>

namespace omega::bq10
{
class Bq10Processor;

// The BQ-10's front panel: three rows of eight knobs with a light over each column, the clock and the ways through the rows
// on the left, and four small amplifiers on the right.
class Bq10Editor : public omega::ui::PanelEditor
{
public:
    explicit Bq10Editor (Bq10Processor&);
};
} // namespace omega::bq10
