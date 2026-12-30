#include "Audio/VolcaBeatsRecordings.h"

#include "Audio/VolcaBeatsVoices.h"

#include <Audio/StruckSound.h>

namespace omega::volcabeats
{
namespace
{
constexpr double rate = RecordedVoice::recordedAt;

std::vector<std::uint8_t> makeClap()
{
    StruckSound s (9500, rate, 0x11C1u);
    for (const double at : { 0.0, 0.0105, 0.0215 })
        s.noise (750.0, 3800.0, 0.0003, 0.0042, 1.0, at);
    s.noise (800.0, 3200.0, 0.0006, 0.055, 0.9, 0.031);
    s.press (1.4);
    return s.store (0.2);
}
std::vector<std::uint8_t> makeClaves()
{
    StruckSound s (3400, rate, 0x22C2u);
    s.ring ({ 2480.0, 0.016, 1.0 });
    s.ring ({ 5230.0, 0.006, 0.25 });
    s.noise (1500.0, 7000.0, 0.0001, 0.0015, 0.3);
    return s.store (0.2);
}
std::vector<std::uint8_t> makeAgogo()
{
    StruckSound s (15000, rate, 0x33C3u);
    s.ring ({ 910.0, 0.13, 1.0 });
    s.ring ({ 1392.0, 0.10, 0.55 });
    s.ring ({ 2415.0, 0.07, 0.6 });
    s.ring ({ 3608.0, 0.035, 0.35 });
    s.ring ({ 5170.0, 0.02, 0.22 });
    s.noise (2500.0, 9000.0, 0.0002, 0.003, 0.4);
    return s.store (0.15);
}
std::vector<std::uint8_t> makeCrash()
{
    StruckSound s (46000, rate, 0x44C4u);
    static constexpr Wash octaves[] = { { 700.0, -16.0, 0.25 }, { 1400.0, -9.0, 0.38 }, { 2800.0, -3.0, 0.45 }, { 5600.0, 0.0, 0.42 }, { 11000.0, 0.0, 0.30 } };
    s.wash (octaves, 0.0008);
    s.metal (40, 620.0, 9500.0, 0.55, 0.7);
    s.press (1.3);
    return s.store (0.3);
}
} // namespace

std::span<const std::uint8_t> recording (int which)
{
    static const std::array<std::vector<std::uint8_t>, 4> all { makeClap(), makeClaves(), makeAgogo(), makeCrash() };
    return all[(size_t) which];
}
} // namespace omega::volcabeats
