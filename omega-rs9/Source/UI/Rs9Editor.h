#pragma once

#include <UI/DesignerPanel.h>

namespace omega::rs9
{
class Rs9Processor;

// The RS-9's front panel: the RD-9's keys in a block of their own, with the names printed over them, a pair of sockets for
// each track along the top, and the keys after SETTINGS that only this machine has: CLOCK, MAP, PREFS and CV.
class Rs9Editor : public omega::ui::DesignerPanel
{
public:
    explicit Rs9Editor (Rs9Processor&);

private:
    bool useOwnFunction (int which) override;
    juce::String ownFunctionHint (int which) const override;
    void addSockets();
    void turn (const juce::String& id, int steps); // a choice, or a whole number
    int numberIn (const juce::String& id) const;
    juce::String textIn (const juce::String& id) const;

    int cvStep = 0; // the step CV is setting
};
} // namespace omega::rs9
