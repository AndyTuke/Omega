#pragma once

#include "Plugin/Sp12Processor.h"

#include <UI/PanelEditor.h>

#include <array>

namespace omega::ui { class CharacterScreen; }

namespace omega::sp12
{
// The front of the sampling drum machine (Sp12Print.h has the places). A mouse has one finger, so a right-click on a play key
// is that key with TAP/REPEAT, and a right-click on RUN/STOP is with RECORD. A sound file dropped on a play key goes there.
class Sp12Editor : public omega::ui::PanelEditor, public juce::FileDragAndDropTarget
{
public:
    explicit Sp12Editor (Sp12Processor&);
    ~Sp12Editor() override;

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int x, int y) override;

private:
    void addKnobs();
    void addLamps();
    void addKeys();
    omega::ui::LedButton& key (Key, float px, float py, int height, juce::Colour plastic, const juce::String& hint);
    void chooseFile (int sound);
    void loadFile (int sound, const juce::File&);
    int bankShown() const noexcept;
    juce::String soundOf (int playKey) const;
    void refresh();

    Sp12Processor& processor;
    View seen;
    omega::ui::CharacterScreen* screen = nullptr;
    std::array<omega::ui::LedButton*, keysInBank> playKeys {};
    std::unique_ptr<juce::FileChooser> chooser;
    Key arrowHeld = numKeys;
    int heldFor = 0, clock = 0; // ticks of the editor's timer
};
} // namespace omega::sp12
