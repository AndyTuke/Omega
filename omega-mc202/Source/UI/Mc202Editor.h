#pragma once

#include "Plugin/Mc202Processor.h"

#include <UI/PanelEditor.h>

namespace omega::ui { class DigitDisplay; }

namespace omega::mc202
{
// The front of the MicroComposer, with a strip of its back above it for the sockets (Mc202Print.h has the places). SHIFT stays
// down when clicked, since a mouse has one finger; a right-click on a key is the key with SHIFT.
class Mc202Editor : public omega::ui::PanelEditor
{
public:
    explicit Mc202Editor (Mc202Processor&);

private:
    void addSockets();
    void addSynthesizer();
    void addDisplay();
    void addKeys();
    omega::ui::LedButton& key (Key, float px, float py, omega::ui::LedButton::Look, int height, juce::Colour plastic, const juce::String& name, const juce::String& hint);
    void moved (Key, bool down, bool secondary);
    void refresh();

    Mc202Processor& processor;
    omega::ui::DigitDisplay* digits = nullptr;
    omega::ui::LedButton* shift = nullptr;
};
} // namespace omega::mc202
