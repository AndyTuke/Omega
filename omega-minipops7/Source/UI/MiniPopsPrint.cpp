#include "UI/MiniPopsPrint.h"

#include "Sequencer/PatternEditing.h"

namespace omega::minipops7::print
{
namespace
{
using omega::ui::Face;
using Printer = omega::ui::StepBoxPrinter;

const Printer::Colours colours { ink, paper, orange, orange };

void paintTop (const Printer& p, const juce::String& title)
{
    p.frame (68, 84, 444, 165, 7.0f, ink, 1.7f);
    p.say (title, 256, 125, 38, Face::name);
    p.say ("ANALOG DRUM MACHINE", 2151, 129, 30, Face::narrow, orange);
    p.say ("QUIJADA", 255, 197, 19);
    p.say ("GUIRO", 655, 197, 19);
    p.say ("PITCH", 156, 225, 15);
    p.say ("LEVEL", 355, 225, 15);
    p.say ("PITCH", 555, 225, 15);
    p.say ("LEVEL", 754, 225, 15);
    p.say ("TAMBOURINE", 954, 224, 19);
    p.say ("BALANCE", 1153, 224, 19);
    p.say ("DISTORTION", 1951, 224, 19);
    p.say ("TONE", 2152, 224, 19);
    p.say ("LEVEL", 2350, 224, 19);
    for (const float kx : Printer::knobs)
        p.marks (kx, Printer::knobRow, Printer::Marks::small);
    for (const float kx : { 155.0f, 2350.0f })
        p.marks (kx, Printer::bigRow, Printer::Marks::dots);
    p.sockets ({ "SYNC IN", "QUIJADA", "GUIRO", "TAMB", "PHONES" });
    p.say ("VOICE OUT", 1553, 324, 19);
}

} // namespace

void paintBarWord (juce::Graphics& g, int key, bool chosen) { Printer (g, colours).barWord (key, chosen); }

void paint (juce::Graphics& g, const juce::String& title, const juce::String& lip)
{
    const Printer p (g, colours);
    paintTop (p, title);
    p.headings ("DRUM VARIANT");
    p.say ("2", 429, 516, 14);
    p.say ("1", 429, 722, 14);
    p.say ("ON", 2078, 516, 14);
    p.say ("OFF", 2078, 722, 14);
    p.mode();
    p.nameAndGroove();

    // INSTRUMENT: the thirteen numbers round the knob, and what each is.
    struct Place { float nx, ny, px, py; };
    static constexpr Place places[numInstruments] = {
        { 627, 618, 591, 618 }, { 630, 585, 594, 585 }, { 641, 554, 606, 554 }, { 662, 527, 628, 527 }, { 688, 506, 628, 504 }, { 721, 494, 584, 527 },
        { 755, 491, 571, 487 }, { 788, 494, 918, 489 }, { 820, 506, 881, 505 }, { 847, 527, 882, 527 }, { 867, 554, 907, 554 }, { 878, 585, 922, 585 }, { 881, 618, 921, 618 } };
    for (int i = 0; i < numInstruments; ++i)
    {
        const auto& q = places[i];
        p.solid (q.nx - 11.5f, q.ny - 12.5f, q.nx + 11.5f, q.ny + 12.5f, 2.5f);
        p.say (juce::String (i + 1), q.nx, q.ny, i < 9 ? 16.0f : 14.0f, Face::narrow, paper);
        p.say (instruments[(size_t) i].shortName, q.px, q.py, 15, Face::wide, orange);
    }
    p.line ({ { 597, 481 }, { 700, 481 } }, ink, 1.0f);
    p.line ({ { 592, 513 }, { 614, 489 }, { 709, 489 } }, ink, 1.0f);
    p.line ({ { 652, 504 }, { 676, 504 } }, ink, 1.0f);
    p.line ({ { 800, 489 }, { 894, 489 } }, ink, 1.0f);
    p.line ({ { 832, 505 }, { 857, 505 } }, ink, 1.0f);

    p.keyArea();
    p.lip (lip, juce::Colour (0xff847f66));
}
} // namespace omega::minipops7::print
