#include "Persistence/ProgramBank.h"

#include <algorithm>
#include <cstring>

namespace omega::volcafm
{
namespace
{
constexpr size_t packedSize = 128, voicesInBank = 32, bankBytes = packedSize * voicesInBank, singleBytes = (size_t) byte::count;

std::uint8_t limited (int which, int value) { return (std::uint8_t) std::clamp (value, 0, mostOf (which)); }

// The packed form of a voice puts the small values two or three to a byte.
Program unpacked (const std::uint8_t* d) noexcept
{
    Program p {};
    const auto put = [&p] (int which, int value) { p[(size_t) which] = limited (which, value); };
    for (int i = 0; i < 6; ++i)
    {
        const auto* o = d + 17 * i;
        const int at = i * byte::perOperator;
        for (int b = 0; b <= byte::rightDepth; ++b)
            put (at + b, o[b] & 0x7f);
        put (at + byte::leftCurve, o[11] & 3);
        put (at + byte::rightCurve, o[11] >> 2 & 3);
        put (at + byte::rateScaling, o[12] & 7);
        put (at + byte::detune, o[12] >> 3 & 15);
        put (at + byte::ampSensitivity, o[13] & 3);
        put (at + byte::velocity, o[13] >> 2 & 7);
        put (at + byte::level, o[14] & 0x7f);
        put (at + byte::mode, o[15] & 1);
        put (at + byte::coarse, o[15] >> 1 & 31);
        put (at + byte::fine, o[16] & 0x7f);
    }
    for (int i = 0; i < 8; ++i)
        put (byte::pitchRate1 + i, d[102 + i] & 0x7f);
    put (byte::algorithm, d[110] & 31);
    put (byte::feedback, d[111] & 7);
    put (byte::oscSync, d[111] >> 3 & 1);
    for (int i = 0; i < 4; ++i)
        put (byte::lfoSpeed + i, d[112 + i] & 0x7f);
    put (byte::lfoSync, d[116] & 1);
    put (byte::lfoWave, d[116] >> 1 & 7);
    put (byte::pitchSensitivity, d[116] >> 4 & 7);
    put (byte::transpose, d[117] & 0x7f);
    for (int i = 0; i < 10; ++i)
        put (byte::name + i, d[118 + i] & 0x7f);
    return p;
}

void pack (const Program& p, std::uint8_t* d)
{
    const auto at = [&p] (int which) { return (int) p[(size_t) which]; };
    for (int i = 0; i < 6; ++i)
    {
        auto* o = d + 17 * i;
        const int from = i * byte::perOperator;
        for (int b = 0; b <= byte::rightDepth; ++b)
            o[b] = (std::uint8_t) at (from + b);
        o[11] = (std::uint8_t) (at (from + byte::leftCurve) | at (from + byte::rightCurve) << 2);
        o[12] = (std::uint8_t) (at (from + byte::rateScaling) | at (from + byte::detune) << 3);
        o[13] = (std::uint8_t) (at (from + byte::ampSensitivity) | at (from + byte::velocity) << 2);
        o[14] = (std::uint8_t) at (from + byte::level);
        o[15] = (std::uint8_t) (at (from + byte::mode) | at (from + byte::coarse) << 1);
        o[16] = (std::uint8_t) at (from + byte::fine);
    }
    for (int i = 0; i < 8; ++i)
        d[102 + i] = (std::uint8_t) at (byte::pitchRate1 + i);
    d[110] = (std::uint8_t) at (byte::algorithm);
    d[111] = (std::uint8_t) (at (byte::feedback) | at (byte::oscSync) << 3);
    for (int i = 0; i < 4; ++i)
        d[112 + i] = (std::uint8_t) at (byte::lfoSpeed + i);
    d[116] = (std::uint8_t) (at (byte::lfoSync) | at (byte::lfoWave) << 1 | at (byte::pitchSensitivity) << 4);
    d[117] = (std::uint8_t) at (byte::transpose);
    for (int i = 0; i < 10; ++i)
        d[118 + i] = (std::uint8_t) at (byte::name + i);
}

// Head, data, the sum that checks it, and the end.
std::vector<std::uint8_t> wrapped (int format, const std::vector<std::uint8_t>& data)
{
    std::vector<std::uint8_t> out { 0xf0, 0x43, 0x00, (std::uint8_t) format, (std::uint8_t) (data.size() >> 7), (std::uint8_t) (data.size() & 0x7f) };
    int sum = 0;
    for (const auto b : data)
    {
        out.push_back (b);
        sum += b;
    }
    out.push_back ((std::uint8_t) (-sum & 0x7f));
    out.push_back (0xf7);
    return out;
}
} // namespace

int mostOf (int which) noexcept
{
    if (which >= byte::name)
        return 127;
    if (which < byte::pitchRate1)
        switch (which % byte::perOperator)
        {
            case byte::leftCurve: case byte::rightCurve: case byte::ampSensitivity: return 3;
            case byte::rateScaling: case byte::velocity: return 7;
            case byte::mode:   return 1;
            case byte::coarse: return 31;
            case byte::detune: return 14;
            default:           return 99;
        }
    switch (which)
    {
        case byte::algorithm: return 31;
        case byte::feedback: case byte::pitchSensitivity: return 7;
        case byte::oscSync: case byte::lfoSync: return 1;
        case byte::lfoWave:   return 5;
        case byte::transpose: return 48;
        default:              return 99;
    }
}

std::string nameOf (const Program& p)
{
    std::string s;
    for (int i = 0; i < 10; ++i)
    {
        const auto c = (char) p[(size_t) (byte::name + i)];
        s += c >= 32 && c < 127 ? c : ' ';
    }
    while (! s.empty() && s.back() == ' ')
        s.pop_back();
    return s;
}

void setName (Program& p, std::string_view s)
{
    for (size_t i = 0; i < 10; ++i)
        p[(size_t) byte::name + i] = (std::uint8_t) (i < s.size() && s[i] >= 32 && s[i] < 127 ? s[i] : ' ');
}

void ProgramBank::restoreFactory() noexcept
{
    const auto& own = factoryPrograms();
    for (size_t i = 0; i < (size_t) size; ++i)
        write (slots[i], own[std::min (i, own.size() - 1)]);
    editing.store (-1, std::memory_order_release);
    changed();
}

void ProgramBank::store (int index, const Program& p) noexcept
{
    write (slots[(size_t) index], p);
    if (editedIndex() == index)
        editing.store (-1, std::memory_order_release);
    changed();
}

void ProgramBank::edit (int index, const Program& p) noexcept
{
    write (edited, p);
    editing.store (index, std::memory_order_release);
    changed();
}

void ProgramBank::discardEdit() noexcept
{
    editing.store (-1, std::memory_order_release);
    changed();
}

Program ProgramBank::read (const Slot& s) noexcept
{
    Program p;
    for (size_t i = 0; i < p.size(); ++i)
        p[i] = s[i].load (std::memory_order_relaxed);
    return p;
}
void ProgramBank::write (Slot& s, const Program& p) noexcept
{
    for (size_t i = 0; i < p.size(); ++i)
        s[i].store (limited ((int) i, p[i]), std::memory_order_relaxed);
}

ProgramBank::Taken ProgramBank::takeSysEx (const std::uint8_t* d, size_t length, int chosen, int firstPlace) noexcept
{
    // A bare bank, as some files have it, or anywhere in the data the head of either kind
    size_t at = 0;
    bool isBank = length == bankBytes && d[0] != 0xf0;
    bool isOne = false;
    for (size_t i = 0; ! isBank && ! isOne && i + 6 < length; ++i)
        if (d[i] == 0xf0 && d[i + 1] == 0x43 && (d[i + 2] & 0x70) == 0)
        {
            at = i + 6;
            isBank = d[i + 3] == 9 && at + bankBytes <= length;
            isOne = d[i + 3] == 0 && at + singleBytes <= length;
        }
    if (isBank)
    {
        for (int i = 0; i < (int) voicesInBank && firstPlace + i < size; ++i)
            write (slots[(size_t) (firstPlace + i)], unpacked (d + at + packedSize * (size_t) i));
        discardEdit();
        return Taken::bank;
    }
    if (! isOne)
        return Taken::nothing;
    Program p;
    for (size_t i = 0; i < p.size(); ++i)
        p[i] = limited ((int) i, d[at + i] & 0x7f);
    edit (chosen, p);
    return Taken::one;
}

std::vector<std::uint8_t> ProgramBank::sysExOf (const Program& p) { return wrapped (0, { p.begin(), p.end() }); }

std::vector<std::uint8_t> ProgramBank::bankSysEx (int firstPlace) const
{
    std::vector<std::uint8_t> data (bankBytes, 0);
    for (int i = 0; i < (int) voicesInBank && firstPlace + i < size; ++i)
        pack (heard (firstPlace + i), data.data() + packedSize * (size_t) i);
    return wrapped (9, data);
}
} // namespace omega::volcafm
