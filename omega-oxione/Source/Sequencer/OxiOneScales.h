#pragma once

#include <Sequencer/Quantizer.h>
#include <Sequencer/ScaleOnRoot.h>

#include <array>

namespace omega::oxione
{
inline constexpr std::array scales
{
    ScaleInfo { "CHROMATIC", 0xfff },
    ScaleInfo { "MAJOR",     detail::notes ({ 0, 2, 4, 5, 7, 9, 11 }) },
    ScaleInfo { "MINOR",     detail::notes ({ 0, 2, 3, 5, 7, 8, 10 }) },
    ScaleInfo { "DORIAN",    detail::notes ({ 0, 2, 3, 5, 7, 9, 10 }) },
    ScaleInfo { "PHRYGIAN",  detail::notes ({ 0, 1, 3, 5, 7, 8, 10 }) },
    ScaleInfo { "LYDIAN",    detail::notes ({ 0, 2, 4, 6, 7, 9, 11 }) },
    ScaleInfo { "MIXOLYDIAN", detail::notes ({ 0, 2, 4, 5, 7, 9, 10 }) },
    ScaleInfo { "LOCRIAN",   detail::notes ({ 0, 1, 3, 5, 6, 8, 10 }) },
    ScaleInfo { "PENTAMAJ",  detail::notes ({ 0, 2, 4, 7, 9 }) },
    ScaleInfo { "PENTAMIN",  detail::notes ({ 0, 3, 5, 7, 10 }) },
    ScaleInfo { "HARM MIN",  detail::notes ({ 0, 2, 3, 5, 7, 8, 11 }) },
    ScaleInfo { "MELODIC",   detail::notes ({ 0, 2, 3, 5, 7, 9, 11 }) },
    ScaleInfo { "BLUES",     detail::notes ({ 0, 3, 5, 6, 7, 10 }) },
    ScaleInfo { "ARABIAN",   detail::notes ({ 0, 2, 4, 5, 6, 8, 10 }) },
    ScaleInfo { "ROMANIAN",  detail::notes ({ 0, 2, 3, 6, 7, 9, 10 }) },
    ScaleInfo { "BALINESE",  detail::notes ({ 0, 1, 3, 7, 8 }) },
    ScaleInfo { "HUNGAR 1",  detail::notes ({ 0, 2, 3, 6, 7, 8, 11 }) },
    ScaleInfo { "HUNGAR 2",  detail::notes ({ 0, 3, 4, 6, 7, 9, 10 }) },
    ScaleInfo { "ORIENTAL",  detail::notes ({ 0, 1, 4, 5, 6, 9, 10 }) },
    ScaleInfo { "RAGA TODI", detail::notes ({ 0, 1, 3, 6, 7, 8, 11 }) },
    ScaleInfo { "CHINESE",   detail::notes ({ 0, 4, 6, 7, 11 }) },
    ScaleInfo { "JAPAN 1",   detail::notes ({ 0, 2, 3, 7, 8 }) },
    ScaleInfo { "JAPAN 2",   detail::notes ({ 0, 1, 5, 7, 8 }) },
    ScaleInfo { "PERSIAN",   detail::notes ({ 0, 1, 4, 5, 6, 8, 11 }) },
    ScaleInfo { "DIMINISH",  detail::notes ({ 0, 2, 3, 5, 6, 8, 9, 11 }) },
    ScaleInfo { "PHRYGDOM",  detail::notes ({ 0, 1, 4, 5, 7, 8, 10 }) },
    ScaleInfo { "BYZANTINE", detail::notes ({ 0, 1, 4, 5, 7, 8, 11 }) },
    ScaleInfo { "SPAIN PHRY", detail::notes ({ 0, 1, 3, 4, 5, 7, 8, 10 }) },
    ScaleInfo { "NEAPOL MIN", detail::notes ({ 0, 1, 3, 5, 7, 8, 11 }) },
    ScaleInfo { "NEAPOL MAJ", detail::notes ({ 0, 1, 3, 5, 7, 9, 11 }) },
    ScaleInfo { "UKRAINIAN", detail::notes ({ 0, 2, 3, 6, 7, 9, 10 }) },
};
inline constexpr int numScales = (int) scales.size();
} // namespace omega::oxione
