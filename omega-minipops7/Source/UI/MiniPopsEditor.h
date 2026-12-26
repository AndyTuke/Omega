#pragma once

#include <UI/PanelEditor.h>

#include <Sequencer/DrumSequencer.h>

#include <utility>

namespace omega::minipops7
{
class MiniPopsProcessor;

// The front panel, laid out from the owner's picture of Behringer's version, with its controls and sockets and no others.
// Where the original wants two keys held at once, a mouse clicks the word printed between them (RAND, SYNC) or one key
// after the other; the bar keys' words (1 to 4, CPY, PST, DEL) are clicked too.
class MiniPopsEditor : public omega::ui::PanelEditor
{
public:
    explicit MiniPopsEditor (MiniPopsProcessor&);

private:
    enum class Armed { nothing, clear, lastStep, sync }; // what the next key does

    void addSound();
    void addInstrumentAndMode();
    void addTransport();
    void addSteps();
    void addSockets();

    void arm (Armed);
    void stepPressed (int key);
    void barWordPressed (int key);
    void showPage (int);
    void edit (const omega::DrumPattern&);
    void randomise();
    void refresh();
    bool isWriting() const;
    int instrument() const;
    std::uint32_t stepLights() const;
    juce::String stepHint (int key) const;
    juce::String barHint (int key) const;
    juce::String describePattern() const;

    MiniPopsProcessor& processor;
    omega::ui::LedButton *clearKey = nullptr, *functionKey = nullptr;
    std::function<void()> refreshScale, refreshBars;
    int page = 0; // which sixteen of up to 64 steps the keys show
    std::pair<int, bool> shownBar { -1, false };
    Armed armed = Armed::nothing;
};
} // namespace omega::minipops7
