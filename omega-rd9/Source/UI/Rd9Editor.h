#pragma once

#include <UI/DesignerPanel.h>

namespace omega::rd9
{
class Rd9Processor;

// The front panel, laid out from the owner's picture of the original: the same keys and knobs in the same places, and no
// sockets, which are at the back there.
class Rd9Editor : public omega::ui::DesignerPanel
{
public:
    explicit Rd9Editor (Rd9Processor&);
};
} // namespace omega::rd9
