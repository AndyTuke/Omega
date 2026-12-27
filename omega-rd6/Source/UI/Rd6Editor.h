#pragma once

#include <UI/StepBoxPanel.h>

namespace omega::rd6
{
class Rd6Processor;

// The front panel, laid out from the owner's picture of Behringer's version, with its controls and sockets and no others.
class Rd6Editor : public omega::ui::StepBoxPanel
{
public:
    explicit Rd6Editor (Rd6Processor&);

private:
    void addSwitches();
    void addInstruments();
    juce::String groupHint() const override;
};
} // namespace omega::rd6
