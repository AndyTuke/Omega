#include "Sequencer/GenerativeSequencer.h"

#include <algorithm>
#include <utility>

namespace omega::labyrinth
{
namespace
{
constexpr float maxVolts = 5.0f;
constexpr std::uint32_t factorySeed = 0x2545F491u;
} // namespace

void GenerativeSequencers::loadFactoryPattern()
{
    data = SequencerState();
    rng.setState (factorySeed);

    // Every step gets a stored voltage, even the ones that start off.
    for (int bank = 0; bank < numSequencers; ++bank)
        for (int step = 0; step < stepsPerBank; ++step)
            data.live.volts[(size_t) bank][(size_t) step] = rng.nextBipolar() * maxVolts;

    // A simple start: steps 3, 4, 5, 7 on the first sequencer and 2, 3, 4, 5, 7 on the second.
    for (int step : { 2, 3, 4, 6 })
        data.live.bits[0][(size_t) step] = 1;
    for (int step : { 1, 2, 3, 4, 6 })
        data.live.bits[1][(size_t) step] = 1;

    data.randomState = rng.getState();
}

void GenerativeSequencers::locate (int k, int ringIndex, int& bank, int& step) const noexcept
{
    const int n = ringSize (k);
    const int index = ((ringIndex % n) + n) % n;

    if (data.live.chained)
    {
        const int firstLength = data.live.length[0];
        bank = index < firstLength ? 0 : 1;
        step = index < firstLength ? index : index - firstLength;
    }
    else
    {
        bank = k;
        step = index;
    }
}

const std::uint8_t* GenerativeSequencers::bitCell (int k, int ringIndex) const noexcept
{
    int bank, step;
    locate (k, ringIndex, bank, step);
    return &data.live.bits[(size_t) bank][(size_t) step];
}

const float* GenerativeSequencers::voltCell (int k, int ringIndex) const noexcept
{
    int bank, step;
    locate (k, ringIndex, bank, step);
    return &data.live.volts[(size_t) bank][(size_t) step];
}

std::uint8_t* GenerativeSequencers::bitCell (int k, int ringIndex) noexcept
{
    return const_cast<std::uint8_t*> (std::as_const (*this).bitCell (k, ringIndex));
}

float* GenerativeSequencers::voltCell (int k, int ringIndex) noexcept
{
    return const_cast<float*> (std::as_const (*this).voltCell (k, ringIndex));
}

void GenerativeSequencers::writeHead (int k, float corrupt, bool flip) noexcept
{
    const auto index = (size_t) k;
    const int n = ringSize (k);
    const int position = (data.play[index] + data.live.writeOffset[index]) % n;

    // Corrupt: from 0 to halfway only voltages drift (up to 25% chance per pass); above halfway
    // voltages change more often (to 50%) and the bits themselves start to flip (also to 50%).
    const float flipChance = corrupt <= 0.5f ? 0.0f : (corrupt - 0.5f);
    const float voltageChance = corrupt <= 0.5f ? corrupt * 0.5f : 0.25f + (corrupt - 0.5f) * 0.5f;

    std::uint8_t& bit = *bitCell (k, position);
    float& volts = *voltCell (k, position);

    const bool corruptFlip = flipChance > 0.0f && rng.chance (flipChance);
    const bool corruptVoltage = bit != 0 && voltageChance > 0.0f && rng.chance (voltageChance);

    // The new bit is the old one XOR any flip request, as in the instrument's logic.
    const bool wasOn = bit != 0;
    const bool nowOn = wasOn != (flip || corruptFlip);

    if (nowOn && (! wasOn || corruptVoltage))
        volts = rng.nextBipolar() * maxVolts;

    bit = nowOn ? 1 : 0;
}

StepResult GenerativeSequencers::tick (int k, float corrupt, bool flip)
{
    const auto index = (size_t) k;
    const int n = ringSize (k);
    data.play[index] %= n;

    writeHead (k, corrupt, flip);

    const int position = data.play[index];
    StepResult result;
    result.trigger = bitAt (k, position);
    result.volts = voltsAt (k, position);

    data.lastPlayed[index] = position;
    data.play[index] = (position + 1) % n;
    return result;
}

void GenerativeSequencers::resetPlayHeads() noexcept
{
    data.play = { 0, 0 };
}

void GenerativeSequencers::advance() noexcept
{
    for (int k = 0; k < numSequencers; ++k)
        data.play[(size_t) k] = (data.play[(size_t) k] + 1) % ringSize (k);
}

void GenerativeSequencers::shortenLength (int k) noexcept
{
    auto& length = data.live.length[(size_t) k];
    length = length <= 1 ? stepsPerBank : length - 1;
    clampHeads();
}

void GenerativeSequencers::rotate (int k) noexcept
{
    // Chained, the whole ring turns together; otherwise only this sequencer's own steps.
    const int n = ringSize (k);
    std::array<std::uint8_t, 2 * stepsPerBank> bits {};
    std::array<float, 2 * stepsPerBank> volts {};

    for (int i = 0; i < n; ++i)
    {
        bits[(size_t) i] = *bitCell (k, i);
        volts[(size_t) i] = *voltCell (k, i);
    }
    for (int i = 0; i < n; ++i)
    {
        const int from = (i + n - 1) % n;
        *bitCell (k, i) = bits[(size_t) from];
        *voltCell (k, i) = volts[(size_t) from];
    }
}

void GenerativeSequencers::offsetSecondPlayHead() noexcept
{
    if (data.live.chained)
        data.play[1] = (data.play[1] + 1) % ringSize (1);
}

void GenerativeSequencers::shiftWriteHead (int k) noexcept
{
    auto& offset = data.live.writeOffset[(size_t) k];
    offset = (offset + 1) % ringSize (k);
}

void GenerativeSequencers::flipNow (int k) noexcept
{
    const auto index = (size_t) k;
    const int position = (data.play[index] + data.live.writeOffset[index]) % ringSize (k);
    std::uint8_t& bit = *bitCell (k, position);

    bit = bit != 0 ? 0 : 1;
    if (bit != 0)
        *voltCell (k, position) = rng.nextBipolar() * maxVolts;
}

void GenerativeSequencers::setChained (bool chained) noexcept
{
    if ((data.live.chained != 0) == chained)
        return;

    data.live.chained = chained ? 1 : 0;
    clampHeads();
    data.play[1] = data.play[0]; // chaining starts both play heads in phase
}

void GenerativeSequencers::saveBuffer() noexcept
{
    data.saved = data.live;
    data.hasSaved = 1;
}

void GenerativeSequencers::recallBuffer() noexcept
{
    if (data.hasSaved)
    {
        data.live = data.saved;
        clampHeads();
    }
}

void GenerativeSequencers::clear() noexcept
{
    data.live = Pattern();
    clampHeads();
}

void GenerativeSequencers::clampHeads() noexcept
{
    for (int k = 0; k < numSequencers; ++k)
    {
        const auto index = (size_t) k;
        const int n = std::max (ringSize (k), 1);
        data.play[index] = ((data.play[index] % n) + n) % n;
        data.lastPlayed[index] = ((data.lastPlayed[index] % n) + n) % n;
        data.live.writeOffset[index] = ((data.live.writeOffset[index] % n) + n) % n;
    }
}
} // namespace omega::labyrinth
