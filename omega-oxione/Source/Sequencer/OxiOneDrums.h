#pragma once

#include "Sequencer/OxiOnePattern.h"

#include <algorithm>
#include <cmath>

namespace omega::oxione
{
// Drums made up as they play: for a multitrack's first three lines a map of rhythms, four styles at its corners and all
// between them. Each step has a weight from 0 to 9; the more density, the lighter the steps that sound.
namespace drums
{
enum Style { straight, broken, slow, latin, numStyles }; // X goes from the first to the second, Y from those to the others
inline constexpr const char* weights[numDrumLines][numStyles] = {
    { "90109020901090309010902090109042", "90030040109020030090302010904030", "90001000200010304000101030902010", "90040090900400919004009090040295" }, // kick
    { "00109010002090200010901002309034", "01209012030290410120901203149043", "00001020910020100000103091003124", "03090030090301600309003009160351" }, // snare
    { "50908060509080705090806050908473", "80629064806290468062907480649567", "70305030903050407030503090405362", "90468094608496048094608490468475" }, // hat
};

struct Hit { bool on = false; int velocity = 0; };
inline Hit at (const Drums& d, int line, int step, std::int64_t count, int voiceLuck, int denser = 0) noexcept
{
    const float x = (float) d.x / 127.0f, y = (float) d.y / 127.0f, density = d.density[(size_t) line] == 0 ? 0.0f : (float) std::clamp (d.density[(size_t) line] + denser, 0, 100) * 0.01f;
    const auto weight = [&] (int style) { return (float) (weights[line][style][step & 31] - '0') / 9.0f; };
    const float top = weight (straight) + (weight (broken) - weight (straight)) * x, bottom = weight (slow) + (weight (latin) - weight (slow)) * x;
    const float w = top + (bottom - top) * y + (luck (count, voiceLuck, 81) - 0.5f) * (float) d.chaos * 0.01f;
    if (density <= 0.0f || w <= 0.0f || w < 1.0f - density)
        return {};
    return { true, std::clamp ((int) std::lround (50.0f + 65.0f * std::min (w, 1.0f)), 1, 127) };
}
} // namespace drums
} // namespace omega::oxione
