#include "UI/Rd6Print.h"

namespace omega::rd6::print
{
namespace
{
using omega::ui::Face;
using Printer = omega::ui::StepBoxPrinter;

const Printer::Colours colours { ink, paper, ink, juce::Colour (0xff9c2a20) };
} // namespace

void paintBarWord (juce::Graphics& g, int key, bool chosen) { Printer (g, colours).barWord (key, chosen); }

void paint (juce::Graphics& g, const juce::String& title, const juce::String& line, const juce::String& side)
{
    const Printer p (g, colours);
    p.say (title, 95, 129, 48, Face::name, ink, 1);
    p.say (line, 355, 137, 30, Face::narrow, ink, 1);
    p.say (side, 2412, 137, 30, Face::narrow, ink, -1);

    static constexpr const char* names[] = { "ACCENT", "BASS DRUM", "SNARE DRUM", "L.H. TOM", "CYMBAL/CLAP", "O.C. HI HAT", "DISTORTION", "TONE", "LEVEL" };
    for (size_t i = 0; i < Printer::knobs.size(); ++i)
    {
        p.say (names[i], Printer::knobs[i], 218, 18, Face::narrow);
        p.marks (Printer::knobs[i], Printer::knobRow, Printer::Marks::small);
    }
    for (const float kx : { 155.0f, 2350.0f })
        p.marks (kx, Printer::bigRow, Printer::Marks::big);

    p.sockets ({ "IN", "OUT", "LT", "HT", "PHONES" });
    p.say ("SYNC", 0.5f * (Printer::socketX (0) + Printer::socketX (1)), 319, 14);
    p.say ("TRIGGER OUT", 0.5f * (Printer::socketX (2) + Printer::socketX (3)), 319, 14);

    p.headings ("");
    p.line ({ { 555, 430 }, { 555, 735 } });
    p.solid (312, 429, 360, 473, 4.0f, ink);
    p.say ("6", 336, 451, 19, Face::wide, paper);
    p.say ("SELECT", 455, 451, 19);
    p.say ("CY", 348, 604, 15);
    p.say ("RD-6", 348, 632, 15);
    p.say ("CP", 510, 604, 15);
    p.say ("BR110", 510, 632, 15);
    p.say ("OFF", 1996, 618, 15);
    p.say ("ON", 2158, 618, 15);
    for (size_t i = 0; i < places.size(); ++i)
    {
        const auto& at = places[i];
        p.solid (at.numberX - 12.5f, at.y - 13.5f, at.numberX + 12.5f, at.y + 13.5f, 2.5f);
        p.say (juce::String ((int) i + 1), at.numberX, at.y, 17, Face::narrow, paper);
        p.say (at.name, at.nameX, at.y, 15);
    }
    p.mode();
    p.nameAndGroove();
    p.keyArea();
    p.lip (title.replace ("-", " - ").replace ("RD", "R D"), juce::Colour (0xff7e7e7a));
}
} // namespace omega::rd6::print
