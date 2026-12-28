#pragma once

#include "Plugin/RackProcessor.h"

#include <UI/PanelControls.h>
#include <UI/Theme.h>

#include <functional>
#include <memory>
#include <vector>

namespace omega::rack
{
// "DFAM", "MOTHER-32": the product's panel title.
inline juce::String panelName (const omega::ProductInfo& info) { return juce::String (omega::shortName (info)).toUpperCase(); }

// Printed on the panel, its middle there.
inline void printText (juce::Graphics& g, const juce::String& text, int x, int y, float size, bool bold = true)
{
    g.setFont (omega::ui::panelFont (size, bold));
    g.drawText (text, x - 90, y - 8, 180, 16, juce::Justification::centred, false);
}

// The knobs, faders and lit buttons a rack panel puts on the rack's own parameters: made, wired and kept here, so the
// panel at the foot of the window and the mixer page have the same ones.
class RackControls
{
public:
    RackControls (juce::Component& panelToFill, RackProcessor& r, omega::ui::StatusBar& s) : panel (panelToFill), rack (r), status (s) {}

    omega::ui::PanelKnob& knob (const juce::String& id, omega::ui::PanelKnob::Kind kind = omega::ui::PanelKnob::Kind::knob)
    {
        knobs.push_back (std::make_unique<omega::ui::PanelKnob> (rack.getState(), id, status, kind));
        panel.addAndMakeVisible (*knobs.back());
        return *knobs.back();
    }

    omega::ui::LedButton& button (const juce::String& label, juce::Colour lit)
    {
        buttons.push_back (std::make_unique<omega::ui::LedButton> (label, lit, omega::ui::LedButton::Look::black, buttonDiameter));
        panel.addAndMakeVisible (*buttons.back());
        return *buttons.back();
    }

    // An on/off parameter. `means` adds what the current value does to the status text; `action` says what a click does.
    omega::ui::LedButton& toggle (const juce::String& id, const juce::String& label, juce::Colour lit,
                                  std::function<juce::String (bool on)> means = {}, std::function<juce::String (bool on)> action = {})
    {
        auto& b = button (label, lit);
        auto* p = parameter (id);
        b.setHint ([p, means, action] {
            const bool on = p->getValue() > 0.5f;
            auto text = p->getName (60) + ":  " + p->getCurrentValueAsText();
            if (means)
                text << ", " << means (on);
            return text + "  |  " + (action ? action (on) : juce::String ("click to switch"));
        }, &status);
        b.onDown = [this, id, p] (bool) { set (id, p->getValue() > 0.5f ? 0.0f : 1.0f); };
        watch (id, [&b] (float v) { b.setLit (v > 0.5f); });
        return b;
    }

    // A channel's OWN OUT, which says where the channel is heard.
    omega::ui::LedButton& ownOut (int n)
    {
        return toggle ("mix." + juce::String (n + 1) + ".ownOut", "OWN OUT", omega::ui::colour::ownOutLit, [&r = rack, n] (bool on) -> juce::String
        {
            const auto c = juce::String (n + 1);
            if (! on)
                return juce::String ("plays in the main out");
            return r.ownOutputOn (n) ? "plays on output " + c + " only, not in the main out"
                                     : "but output " + c + " is off in the host, so channel " + c + " plays in the main out";
        });
    }

    static constexpr int buttonDiameter = 16;
    static void place (omega::ui::LedButton& b, int x, int y, int width = 50) { b.setBounds (omega::ui::LedButton::boundsFor ({ x, y }, buttonDiameter, width, false)); }

    juce::RangedAudioParameter* parameter (const juce::String& id) const
    {
        auto* p = rack.getState().getParameter (id);
        jassert (p != nullptr);
        return p;
    }
    float value (const juce::String& id) const { auto* p = parameter (id); return p->convertFrom0to1 (p->getValue()); }

    // As if by hand: the host sees one gesture.
    void set (const juce::String& id, float realValue)
    {
        auto* p = parameter (id);
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        p->endChangeGesture();
    }

    // Calls back now and whenever the parameter changes, on the window's thread.
    void watch (const juce::String& id, std::function<void (float)> changed)
    {
        watchers.push_back (std::make_unique<juce::ParameterAttachment> (*parameter (id), std::move (changed)));
        watchers.back()->sendInitialUpdate();
    }

private:
    juce::Component& panel;
    RackProcessor& rack;
    omega::ui::StatusBar& status;
    std::vector<std::unique_ptr<omega::ui::PanelKnob>> knobs;
    std::vector<std::unique_ptr<omega::ui::LedButton>> buttons;
    std::vector<std::unique_ptr<juce::ParameterAttachment>> watchers;
};
} // namespace omega::rack
