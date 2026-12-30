#pragma once

#include "UI/Sq64Surface.h"

#include <UI/LitKey.h>
#include <UI/PanelEditor.h>
#include <UI/PixelScreen.h>

#include <array>
#include <functional>
#include <optional>
#include <vector>

namespace omega::sq64
{
class Sq64Processor;

// The SQ-64's front panel. What everything on it does is in Sq64Surface; here it is drawn, and joined to the processor.
class Sq64Editor : public omega::ui::PanelEditor, private Sq64Surface::Device
{
public:
    explicit Sq64Editor (Sq64Processor&);

private:
    class SocketLights;
    void addPads();
    void addKeys();
    void addKnobs();
    void addSockets();
    void refresh();
    void showScreen (const Sq64Surface::Screen&);
    void setValue (const char* id, float value);
    float valueOf (const char* id) const;

    double tempo() const override;
    void setTempo (double) override;
    bool followsSong() const override;
    double swing() const override;
    void setSwing (double) override;
    int syncSource() const override;
    void setSyncSource (int) override;
    bool isMuted (int line) const override;
    void setMuted (int line, bool) override;
    void pressPlay() override;
    void stop() override;
    bool isRunning() const override;
    bool hasProject (int slot) const override;
    int currentProject() const override;
    std::string projectName (int slot) const override;
    void loadProject (int slot) override;
    void saveProject (int slot) override;
    void clearProject (int slot) override;
    void changed() override;

    Sq64Processor& sequencer;
    Sq64Surface surface;
    std::array<omega::ui::LitKey*, (size_t) (Sq64Surface::columns * Sq64Surface::rows)> pads {};
    std::array<omega::ui::LitKey*, numKeys> keys {};
    SocketLights* lights = nullptr;
    omega::ui::PixelScreen* dots = nullptr;
    Sq64Surface::Screen shown;
    // What the surface asks for while it is at work is done once it has finished: a host may be saving on another thread.
    std::vector<std::function<void()>> toDo;
    std::optional<double> newTempo, newSwing;
    int loadsSeen = 0, padUnder = -1;
    bool hasShown = false;
};
} // namespace omega::sq64
