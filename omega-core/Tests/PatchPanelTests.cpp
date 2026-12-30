// Unit tests for the patch cables under the mouse: stacking one on another, moving and unplugging a stack, and the drops
// that are refused. Run by CTest.

#include "UI/PatchPanel.h"

#include <Tests/TestSupport.h>

#include <array>
#include <cstdio>
#include <memory>

namespace
{
int failures = 0;

using omega::PatchBay;
using omega::ui::CableModel;

// Cables kept in memory: three outputs and six inputs in one bay.
class Cables : public CableModel
{
public:
    static constexpr int inputs = 6, outputs = 3, leads = inputs * PatchBay::leadsPerInput;

    Cables()
    {
        for (int i = 0; i < inputs; ++i)
            in[(size_t) i] = { "in" + std::to_string (i), "IN" + std::to_string (i) };
        for (int o = 0; o < outputs; ++o)
            out[(size_t) o] = { "out" + std::to_string (o), "OUT" + std::to_string (o) };
        links.fill (-1);
    }

    int numInputs() const override { return inputs; }
    int numOutputs() const override { return outputs; }
    const omega::JackDef& input (int i) const override { return in[(size_t) i]; }
    const omega::JackDef& output (int o) const override { return out[(size_t) o]; }
    int bayOfInput (int) const override { return 0; }
    int bayOfOutput (int) const override { return 0; }
    int choice (int lead) const override { return choices[(size_t) lead]; }
    void setChoice (int lead, int c) override { choices[(size_t) lead] = c; choiceChanged (lead); }
    int link (int lead) const override { return links[(size_t) lead]; }
    void setLink (int lead, int on) override { links[(size_t) lead] = on; appearanceChanged(); }
    int order (int lead) const override { return orders[(size_t) lead]; }
    void setOrder (int lead, int o) override { orders[(size_t) lead] = o; appearanceChanged(); }
    std::optional<juce::Colour> colour (int lead) const override { return colours[(size_t) lead]; }
    void setColour (int lead, std::optional<juce::Colour> c) override { colours[(size_t) lead] = c; appearanceChanged(); }

    // The output a lead reads, or -1.
    int reads (int lead) const { return choice (lead) >= firstOutput ? choice (lead) - firstOutput : -1; }
    int cables() const
    {
        int n = 0;
        for (int lead = 0; lead < leads; ++lead)
            n += reads (lead) >= 0 ? 1 : 0;
        return n;
    }

private:
    std::array<omega::JackDef, inputs> in;
    std::array<omega::JackDef, outputs> out;
    std::array<int, leads> choices {}, links {}, orders {};
    std::array<std::optional<juce::Colour>, leads> colours;
};

struct Panel
{
    Panel()
    {
        panel.setVisible (true);
        panel.setSize (800, 400);
        for (int o = 0; o < Cables::outputs; ++o)
            panel.placeOutput (o, output (o));
        for (int i = 0; i < Cables::inputs; ++i)
            panel.placeInput (i, input (i));
        panel.resized();
    }

    static juce::Point<int> output (int o) { return { 100 + 120 * o, 100 }; }
    static juce::Point<int> input (int i) { return { 100 + 120 * i, 300 }; }
    static constexpr juce::Point<int> nowhere { 700, 40 };

    // Presses at one place, pulls the plug to another and lets go. The top plug of a stack is the one taken.
    void drag (juce::Point<int> from, juce::Point<int> to, bool ctrl = false)
    {
        auto* jack = panel.getComponentAt (from);
        CHECK (jack != nullptr && jack != &panel);
        if (jack == nullptr)
            return;
        const auto start = jack->getLocalPoint (&panel, from).toFloat();
        const auto time = juce::Time::getCurrentTime();
        const auto at = [&] (juce::Point<int> p, bool moved)
        {
            const int keys = juce::ModifierKeys::leftButtonModifier | (ctrl ? juce::ModifierKeys::ctrlModifier : 0);
            return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), jack->getLocalPoint (&panel, p).toFloat(), keys,
                                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f, jack, jack, time, start, time, 1, moved);
        };
        jack->mouseDown (at (from, false));
        jack->mouseDrag (at (to, true));
        jack->mouseUp (at (to, true));
    }

    Cables cables;
    omega::ui::StatusBar status;
    omega::ui::PatchPanel panel { cables, status };
};

// OUT0 into IN0, on to IN1, and from there on to IN2: leads 0, 1 and 2, each stacked on the one before.
std::unique_ptr<Panel> chained()
{
    auto p = std::make_unique<Panel>();
    p->drag (Panel::output (0), Panel::input (0));
    p->drag (Panel::input (0), Panel::input (1), true);
    p->drag (Panel::input (1), Panel::input (2), true);
    return p;
}

void stacksTakeTheSignalOn()
{
    const auto p = chained();
    const auto& c = p->cables;
    CHECK (c.cables() == 3 && c.reads (0) == 0 && c.reads (1) == 0 && c.reads (2) == 0);
    CHECK (c.link (0) == -1 && c.link (1) == 0 && c.link (2) == 1);

    // An input's plug dropped on a patched input shares its signal.
    p->drag (Panel::input (3), Panel::input (2));
    CHECK (c.reads (3) == 0 && c.link (3) == 2);
}

void refusesWhatCannotBe()
{
    const auto p = chained();
    const auto& c = p->cables;

    // The first cable's far end, put on the last of those stacked on it: a loop.
    p->drag (Panel::output (0), Panel::input (2), true);
    CHECK (p->status.text() == "Can't stack a cable on itself");
    CHECK (c.cables() == 3 && c.link (0) == -1 && c.link (1) == 0 && c.link (2) == 1);

    p->drag (Panel::output (0), Panel::input (0)); // the same output twice
    p->drag (Panel::output (0), Panel::output (1));
    p->drag (Panel::input (3), Panel::input (4)); // two inputs with nothing in them
    CHECK (c.cables() == 3);
}

void aCableThatGoesLeavesTheOthers()
{
    // The top plug on IN0 is the stacked cable's; its far end let go of is that cable unplugged, and the one on it goes back to the output.
    const auto p = chained();
    const auto& c = p->cables;
    p->drag (Panel::input (0), Panel::nowhere);
    CHECK (c.reads (0) == 0 && c.reads (1) == -1 && c.link (1) == -1);
    CHECK (c.reads (2) == 0 && c.link (2) == -1);
    CHECK (c.order (2) > c.order (0)); // on top of the output's stack

    // The first goes: the next is the root now, and keeps the one on it.
    const auto q = chained();
    q->drag (Panel::output (0), Panel::nowhere, true);
    CHECK (q->cables.reads (0) == -1 && q->cables.reads (1) == 0 && q->cables.link (1) == -1 && q->cables.link (2) == 1);
}

void aMovedCableTakesItsStack()
{
    const auto p = chained();
    auto& c = p->cables;
    // The last plug on IN1 is the third cable's far end: moved to OUT1, it reads that and is stacked on nothing.
    p->drag (Panel::input (1), Panel::output (1));
    CHECK (c.reads (2) == 1 && c.link (2) == -1);

    // The second cable's own plug goes to IN4, still stacked on the first, with the cable stacked on it.
    p->drag (Panel::input (1), Panel::input (3), true);
    CHECK (c.reads (3) == 0 && c.link (3) == 1);
    const auto below = Panel::input (1) - juce::Point<int> (8, 5); // of its two plugs, the one underneath
    p->drag (below, Panel::input (4));
    CHECK (c.reads (1) == -1 && c.link (1) == -1);
    CHECK (c.reads (4) == 0 && c.link (4) == 0 && c.link (3) == 4);
}

void aStaleLinkIsIgnored()
{
    const auto p = chained();
    auto& c = p->cables;
    // A preset gives the second cable another output: it hangs from that one, though its link is still saved.
    c.setChoice (1, CableModel::firstOutput + 1);
    CHECK (c.link (1) == 0);
    p->drag (Panel::input (0), Panel::nowhere); // so the only plug on IN0 is the first cable's own
    CHECK (c.reads (0) == -1 && c.reads (1) == 1);

    // A cable the host took away leaves a link to its place; another cable moved there is not what it was stacked on.
    const auto q = chained();
    auto& d = q->cables;
    d.setChoice (0, CableModel::normalled);
    q->drag (Panel::input (2), Panel::input (0));
    CHECK (d.reads (0) == 0 && d.link (0) == 1 && d.link (1) == -1);
}

void anInputTakesSeveral()
{
    Panel p;
    p.drag (Panel::output (0), Panel::input (0));
    p.drag (Panel::output (1), Panel::input (0));
    p.drag (Panel::output (2), Panel::input (0));
    CHECK (p.cables.cables() == 3 && p.cables.reads (Cables::inputs) == 1 && p.cables.reads (2 * Cables::inputs) == 2);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    stacksTakeTheSignalOn();
    refusesWhatCannotBe();
    aCableThatGoesLeavesTheOthers();
    aMovedCableTakesItsStack();
    aStaleLinkIsIgnored();
    anInputTakesSeveral();
    std::printf (failures == 0 ? "omega-core patch panel tests: all passed\n" : "omega-core patch panel tests: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
