#pragma once

#include <UI/PanelEditor.h>

namespace omega::sds3
{
class Sds3Processor;

// The SDS-3 front panel, laid out as the original: four identical channels side by side, the shared
// pitch, effects and output on the right, and the blue and red printing that ties the controls to
// what they act on. Each channel also has a HIT button, which the hardware leaves to the drums.
class Sds3Editor : public omega::ui::PanelEditor
{
public:
    explicit Sds3Editor (Sds3Processor&);

private:
    void addDrum (int drum);
    void addMaster();
    void addJacks();
    // A two-way switch with its positions printed above and below it.
    void toggleSwitch (const juce::String& id, int x, int y, const juce::String& above, const juce::String& below, const juce::String& hint);
    void printFaderNames (int x, int y, int length, const juce::String& name);

    Sds3Processor& processor;
};
} // namespace omega::sds3
