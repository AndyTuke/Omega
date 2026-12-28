#pragma once

#include "Plugin/RackProcessor.h"

#include <UI/NumberBox.h>
#include <UI/Theme.h>

#include <vector>

namespace omega::rack
{
// PLAY / STOP, the tempo and TAP on the rack bar, for every device at once (docs/rack/design-ui.md, "Play, stop and tempo").
class RackTransportControls : public juce::Component, private juce::Timer
{
public:
    static constexpr int wantedWidth = 234, wantedHeight = 26;

    RackTransportControls (RackProcessor& r, omega::ui::StatusBar& s)
        : status (s), transport (r.transport()), parameter (*r.getState().getParameter (RackProcessor::tempoId)), play ({}, s),
          tempo ({ 30.0, 300.0, 1.0, 0.1, 1, "BPM" }, s), tap ("TAP", s)
    {
        play.drawFace = [this] (juce::Graphics& g, juce::Rectangle<float> r) { drawPlay (g, r); };
        play.onClick = [this] { toggle(); };
        play.setHint ([this] { return playHint(); });
        tempo.onGesture = [this] (bool started) { started ? parameter.beginChangeGesture() : parameter.endChangeGesture(); };
        tempo.onChange = [this] (double bpm) { setTempo (bpm); };
        tempo.onTyped = [this]
        {
            if (auto* window = findParentComponentOfClass<juce::AudioProcessorEditor>(); window != nullptr && window->isShowing())
                window->grabKeyboardFocus(); // for the Space bar
        };
        tempo.setHint ([this]
        {
            if (! shown.daw)
                return "TEMPO:  " + tempo.text() + "  |  drag up or down, or scroll, to change it (Shift: fine); double-click to type it";
            return shown.bpm > 0.0 ? "TEMPO:  " + tempo.text() + "  |  set by the DAW; change it there" : juce::String ("TEMPO:  the DAW gives none");
        });
        tap.onDown = [this] { tapTempo(); };
        tap.setHint ([this] { return "TAP:  " + tempo.text() + (shown.daw ? "  |  the tempo is set by the DAW" : "  |  click three times or more in time to set the tempo"); });
        for (auto* c : std::initializer_list<juce::Component*> { &play, &tempo, &tap })
            addAndMakeVisible (*c);
        timerCallback();
        startTimerHz (30);
    }

    void toggle()
    {
        transport.setSwitchedOn (! transport.isSwitchedOn());
        timerCallback();
    }

    void resized() override
    {
        play.setBounds (0, 0, 64, wantedHeight);
        tempo.setBounds (70, 0, 110, wantedHeight);
        tap.setBounds (186, 0, 48, wantedHeight);
    }

private:
    struct Shown
    {
        bool daw = false, on = false, running = false;
        double bpm = -1.0;
        bool operator== (const Shown&) const = default;
    };

    void timerCallback() override
    {
        Shown now;
        now.daw = transport.isLedByDaw();
        now.on = transport.isSwitchedOn();
        now.running = now.daw ? transport.isRunning() : now.on;
        now.bpm = now.daw ? transport.tempoShown() : (double) parameter.convertFrom0to1 (parameter.getValue());
        if (now == shown)
            return;
        const auto before = std::exchange (shown, now);
        tempo.show (now.bpm > 0.0 ? now.bpm : std::numeric_limits<double>::quiet_NaN(), now.daw);
        tap.setAlpha (now.daw ? omega::ui::strength::emptyStrip : 1.0f);
        play.repaint();
        if (play.isMouseOver() && (before.on != now.on || before.running != now.running))
            status.show (playHint());
    }

    void setTempo (double bpm) { parameter.setValueNotifyingHost (parameter.convertTo0to1 ((float) bpm)); }

    void tapTempo()
    {
        if (shown.daw)
            return;
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (! taps.empty() && now - taps.back() > 3000.0) // slower than 20 a minute: a new start
            taps.clear();
        taps.push_back (now);
        if (taps.size() > 8)
            taps.erase (taps.begin());
        if (taps.size() < 3 || taps.back() <= taps.front())
            return;
        parameter.beginChangeGesture();
        setTempo (juce::jlimit (30.0, 300.0, 60000.0 * (double) (taps.size() - 1) / (taps.back() - taps.front())));
        parameter.endChangeGesture();
        timerCallback(); // the hint tells the new one
    }

    juce::String playHint() const
    {
        if (! shown.daw)
            return shown.on ? "PLAY:  playing  |  click to stop every device (Space)"
                            : "PLAY:  stopped  |  click to start every device together from the beginning (Space)";
        return ! shown.on    ? "PLAY:  stopped  |  click to bring every device back in time with the DAW"
             : shown.running ? "PLAY:  with the DAW  |  click to stop every device"
                             : "PLAY:  waiting for the DAW to play  |  click to keep every device stopped";
    }

    // A square while the devices may play, a triangle while they are stopped; lit while they do play.
    void drawPlay (juce::Graphics& g, juce::Rectangle<float> r) const
    {
        const auto icon = r.withSizeKeepingCentre (omega::ui::size::transportIcon, omega::ui::size::transportIcon);
        g.setColour (shown.running ? omega::ui::colour::accent : omega::ui::colour::text);
        if (shown.on)
        {
            g.fillRect (icon);
            return;
        }
        juce::Path triangle;
        triangle.addTriangle (icon.getTopLeft(), icon.getBottomLeft(), { icon.getRight(), icon.getCentreY() });
        g.fillPath (triangle);
    }

    omega::ui::StatusBar& status;
    RackTransport& transport;
    juce::RangedAudioParameter& parameter;
    omega::ui::BarButton play;
    omega::ui::NumberBox tempo;
    omega::ui::BarButton tap;
    std::vector<double> taps;
    Shown shown;
};
} // namespace omega::rack
