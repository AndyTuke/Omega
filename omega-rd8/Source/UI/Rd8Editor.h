#pragma once

#include <UI/DesignerPanel.h>

namespace omega::rd8
{
class Rd8Processor;

// The front panel, laid out from the owner's picture of the original: the same keys, knobs and switches in the same places,
// and no sockets, which are at the back there.
class Rd8Editor : public omega::ui::DesignerPanel
{
public:
    explicit Rd8Editor (Rd8Processor&);
};
} // namespace omega::rd8
