#pragma once

#include "Plugin/BassLineProcessor.h"
#include "UI/PanelEditor.h"

namespace omega::bassline
{
// The front panel of both bass line machines (BassLinePrint.h has its places). The lower half is the same on the two. A mouse
// has one finger, so the word between two keys (RAND, SYNC) does what holding both does, and FUNCTION stays on until used.
class BassLineEditor : public omega::ui::PanelEditor
{
public:
    BassLineEditor (BassLineProcessor&, const omega::ui::art::Face&);

private:
    using LedButton = omega::ui::LedButton;
    using PanelKnob = omega::ui::PanelKnob;

    PanelKnob& turning (const char* id, float px, float py, bool big);
    void addSelectors();
    void addPlain();
    void addModded();
    void addSockets();
    void addKeys();
    LedButton& key (int which, float px, float py, LedButton::Look, int height, juce::Colour own, const juce::String& hint);
    void light (int which, float px, float py);
    void word (float l, float t, float r, float b, std::function<juce::String()> hint, std::function<void()> clicked);
    void pressed (int key, bool secondary);
    void choosePattern (int number, bool asLast);
    void useSync (int number);
    bool settingSync() const { return juce::Time::getMillisecondCounter() < syncUntil; }
    std::uint32_t lights() const;
    juce::String describePattern() const;

    BassLineProcessor& processor;
    const Model model;
    juce::uint32 syncUntil = 0; // SYNC: the next white key sets the clock
};
} // namespace omega::bassline
