#pragma once

#include "UI/BassLinePanel.h"

namespace omega::bassline
{
// The front panel of the two later bass line machines (BassLinePrint.h has its places). The lower half is the same on both.
class BassLineEditor : public BassLinePanel
{
public:
    BassLineEditor (BassLineProcessor&, const omega::ui::art::Face&);

private:
    PanelKnob& turning (const char* id, float px, float py, bool big);
    void addSelectors();
    void addPlain();
    void addModded();
    void addSockets();
    void addKeys();

    const Model model;
};
} // namespace omega::bassline
