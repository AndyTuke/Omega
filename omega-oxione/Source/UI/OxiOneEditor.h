#pragma once

#include "UI/OxiOneSurface.h"

#include <UI/LitKey.h>
#include <UI/PadGrid.h>
#include <UI/PanelEditor.h>
#include <UI/PixelScreen.h>

#include <array>
#include <functional>
#include <optional>
#include <vector>

namespace omega::oxione
{
class OxiOneProcessor;

// The OXI ONE MKII's front panel. What everything on it does is in OxiOneSurface; here it is drawn, and joined to the processor.
class OxiOneEditor : public omega::ui::PanelEditor, public juce::FileDragAndDropTarget, private OxiOneSurface::Device
{
public:
    explicit OxiOneEditor (OxiOneProcessor&);
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override; // a MIDI file goes to the sequencer that is shown

private:
    void addKeys();
    void addKnobs();
    void addSockets();
    void refresh();
    void showScreen (const OxiOneSurface::Screen&);
    void setWhole (const char* id, int value);
    int whole (const char* id) const;

    double tempo() const override;
    void setTempo (double) override;
    bool followsSong() const override;
    int syncSource() const override;
    void setSyncSource (int) override;
    bool isMuted (int s) const override;
    void setMuted (int s, bool) override;
    int transposeOf (int s) const override;
    void setTranspose (int s, int) override;
    void pressPlay() override;
    void stop() override;
    bool isRunning() const override;
    int playingStep (int s, int row) const override;
    void chooseMidiFile (int s) override;
    void changed() override;
    void loadFile (int s, const juce::File&);

    OxiOneProcessor& sequencer;
    OxiOneSurface surface;
    omega::ui::PadGrid* grid = nullptr;
    omega::ui::PixelScreen* dots = nullptr;
    std::array<omega::ui::LitKey*, numKeys> keys {};
    OxiOneSurface::Screen shown;
    // What the surface asks of the host while it holds the project's lock is done once it has let go: the host might be
    // saving the project on another thread, and wait for the lock while we waited for the host.
    std::vector<std::function<void()>> toDo;
    std::optional<double> newTempo;
    int loadsSeen = 0;
    bool hasShown = false;
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace omega::oxione
