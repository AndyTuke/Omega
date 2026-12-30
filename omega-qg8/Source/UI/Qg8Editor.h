#pragma once

#include "UI/Qg8Surface.h"

#include <UI/LitKey.h>
#include <UI/PadGrid.h>
#include <UI/PanelEditor.h>
#include <UI/PixelScreen.h>

#include <array>
#include <functional>
#include <optional>
#include <vector>

namespace omega::qg8
{
class Qg8Processor;

// The QG-8's front panel. What everything on it does is in Qg8Surface; here it is drawn, and joined to the processor.
class Qg8Editor : public omega::ui::PanelEditor, private Qg8Surface::Device
{
public:
    explicit Qg8Editor (Qg8Processor&);

private:
    void addKeys();
    void addKnobs();
    void addSockets();
    void refresh();
    void showScreen (const Qg8Surface::Screen&);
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
    void changed() override;

    Qg8Processor& sequencer;
    Qg8Surface surface;
    omega::ui::PadGrid* grid = nullptr;
    omega::ui::PixelScreen* dots = nullptr;
    std::array<omega::ui::LitKey*, numKeys> keys {};
    Qg8Surface::Screen shown;
    // What the surface asks of the host while it holds the project's lock is done once it has let go: the host might be
    // saving the project on another thread, and wait for the lock while we waited for the host.
    std::vector<std::function<void()>> toDo;
    std::optional<double> newTempo;
    int loadsSeen = 0;
    bool hasShown = false;
};
} // namespace omega::qg8
