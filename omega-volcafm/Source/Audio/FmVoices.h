#pragma once

#include "Persistence/ProgramBank.h"

#include <array>
#include <memory>

namespace omega::volcafm
{
// The sound of the notes: up to six voices of six operators and their one LFO, playing one program. The operators, envelopes and
// algorithms are those of Mutable Instruments' Plaits (Emilie Gillet, MIT licence, ThirdParty/plaits), which follow the 1983
// original closely. It runs at a rate of its own and in blocks.
class FmVoices
{
public:
    static constexpr double sampleRate = 48000.0;
    static constexpr int blockSize = 16, numAtOnce = 6;

    // What the panel does to the program.
    struct Shape
    {
        int modAttack = 0, modDecay = 0, carAttack = 0, carDecay = 0; // -63 to 63: longer above 0
        int lfoRate = 0, lfoDepth = 0;                                // -99 to 99, added to the program's
        int algorithm = 0;                                            // 1 to 32, or 0 for the program's own
        bool operator== (const Shape&) const = default;
    };

    FmVoices();
    ~FmVoices();
    void prepare();
    void set (const Program&, const Shape&) noexcept; // heard at once; another algorithm or program after a short fade

    // voices: how many may sound at once with this one; the oldest makes room. key is what release() is told.
    void start (int key, float note, int velocity, int voices, float level = 1.0f) noexcept;
    void release (int key) noexcept;
    void releaseAll() noexcept;
    void fadeAll() noexcept; // at once, but without a click
    bool isGated (int key) const noexcept;
    bool anyGated() const noexcept;

    void render (float* out, float bendSemitones) noexcept; // blockSize samples

private:
    struct Player;
    struct Parts;
    void build() noexcept;
    void adopt() noexcept;
    bool anySounding() const noexcept;
    void renderVoices (float* out, float bend) noexcept;

    static constexpr int numPlayers = 2 * numAtOnce;
    std::unique_ptr<Parts> parts;
};
} // namespace omega::volcafm
