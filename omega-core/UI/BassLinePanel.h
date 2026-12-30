#pragma once

#include "Plugin/BassLineProcessor.h"
#include "UI/PanelEditor.h"
#include "UI/PanelPrinter.h"

namespace omega::bassline
{
// What the keys and lamps of every bass line machine's panel do; where they are is the panel's own. A mouse has one finger,
// so a word printed between two keys does what holding both does, and FUNCTION stays on until used.
class BassLinePanel : public omega::ui::PanelEditor
{
protected:
    using LedButton = omega::ui::LedButton;
    using PanelKnob = omega::ui::PanelKnob;

    BassLinePanel (BassLineProcessor& p, const omega::ui::PictureMap& map, juce::Colour lamps) : PanelEditor (p), processor (p), picture (map), lampColour (lamps) {}

    // Places are the picture's.
    LedButton& key (int which, float px, float py, LedButton::Look, int height, juce::Colour own, const juce::String& hint);
    void light (int which, float px, float py);
    void word (float l, float t, float r, float b, std::function<juce::String()> hint, std::function<void()> clicked);
    void pressed (int key, bool secondary);
    void choosePattern (int number, bool asLast);
    void useSync (int number);
    void askForSync() { syncUntil = settingSync() ? 0 : juce::Time::getMillisecondCounter() + 6000; } // the word SYNC
    bool settingSync() const { return juce::Time::getMillisecondCounter() < syncUntil; }
    std::uint32_t lights() const;
    juce::String describePattern() const;

    BassLineProcessor& processor;

private:
    const omega::ui::PictureMap picture;
    const juce::Colour lampColour;
    juce::uint32 syncUntil = 0; // SYNC: the next white key sets the clock
};
} // namespace omega::bassline
