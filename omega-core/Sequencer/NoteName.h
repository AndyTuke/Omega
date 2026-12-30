#pragma once

#include <cstddef>
#include <string_view>

namespace omega
{
// A note as it is written: its letter, a # or a b if it has one, and its octave, which may be below nought. Middle C, 60, is
// the C of the octave given. i goes past it; -1 where there is no note.
constexpr int noteIn (std::string_view text, std::size_t& i, int middleC = 4) noexcept
{
    constexpr int ofLetter[] = { 9, 11, 0, 2, 4, 5, 7 }; // A to G
    if (i >= text.size() || text[i] < 'A' || text[i] > 'G')
        return -1;
    int note = ofLetter[text[i++] - 'A'];
    if (i < text.size() && (text[i] == '#' || text[i] == 'b'))
        note += text[i++] == '#' ? 1 : -1;
    const bool below = i < text.size() && text[i] == '-';
    if (below)
        ++i;
    if (i >= text.size() || text[i] < '0' || text[i] > '9')
        return -1;
    const int octave = text[i++] - '0';
    return note + ((below ? -octave : octave) + 5 - middleC) * 12;
}
static_assert ([] { std::size_t i = 0; return noteIn ("C4", i) == 60 && i == 2; }());
} // namespace omega
