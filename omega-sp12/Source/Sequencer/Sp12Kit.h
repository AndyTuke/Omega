#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace omega::sp12
{
// The sounds, in four banks of eight as the play keys have them. The last bank is the player's own.
enum Sound
{
    bass1, bass2, snare1, snare2, elSnare1, elSnare2, rim, cowbell,
    tom1, tom2, tom3, tom4, elTom1, elTom2, elTom3, elTom4,
    hihat1, hihat2, hihat3, claps1, claps2, ride1, ride2, crash,
    user1, user2, user3, user4, user5, user6, user7, user8,
    numSounds
};
inline constexpr int numBanks = 4, keysInBank = 8, numMixes = 8;
constexpr int bankOf (int sound) noexcept { return sound / keysInBank; }
constexpr bool isCymbal (int sound) noexcept { return (sound >= hihat1 && sound <= hihat3) || (sound >= ride1 && sound <= crash); }
inline constexpr const char* soundNames[numSounds] = {
    "Bass 1", "Bass 2", "Snare 1", "Snare 2", "ElSnare1", "ElSnare2", "Rim", "Cowbell", "Tom 1", "Tom 2", "Tom 3", "Tom 4", "El Tom 1", "El Tom 2", "El Tom 3", "El Tom 4",
    "Hihat 1", "Hihat 2", "Hihat 3", "Claps 1", "Claps 2", "Ride 1", "Ride 2", "Crash", "User 1", "User 2", "User 3", "User 4", "User 5", "User 6", "User 7", "User 8" };
// Three letters, for four side by side.
inline constexpr const char* shortNames[numSounds] = {
    "Bs1", "Bs2", "Sn1", "Sn2", "ES1", "ES2", "Rim", "Cow", "Tm1", "Tm2", "Tm3", "Tm4", "ET1", "ET2", "ET3", "ET4",
    "HH1", "HH2", "HH3", "Cl1", "Cl2", "Rd1", "Rd2", "Crs", "Us1", "Us2", "Us3", "Us4", "Us5", "Us6", "Us7", "Us8" };

inline constexpr int topLevel = 31, topTune = 15, middleTune = 8; // tuning goes in semitones from -8 to +7, decay in as many steps

// How one sound stands: what a slider, CHANNEL ASSIGN and DECAY/TUNE SELECT set.
struct Place
{
    std::uint8_t level = 24, tune = middleTune, decay = middleTune, channel = 0; // channel: bits 0 to 2; bit 7: the slider is for decay
    static constexpr std::uint8_t decayBit = 0x80;
    constexpr bool usesDecay() const noexcept { return (channel & decayBit) != 0; }
    constexpr int output() const noexcept { return channel & 7; }
    constexpr int slider() const noexcept { return usesDecay() ? decay : tune; }
    void setSlider (int v) noexcept { (usesDecay() ? decay : tune) = (std::uint8_t) v; }
    void setOutput (int c) noexcept { channel = (std::uint8_t) ((channel & decayBit) | c); }
    void setUsesDecay (bool on) noexcept { channel = (std::uint8_t) ((channel & 7) | (on ? decayBit : 0)); }
};
using Mix = std::array<Place, numSounds>;

// The mix it is made with. Sounds that go together share a channel, as a hi-hat and its foot do.
constexpr Mix standardMix() noexcept
{
    constexpr std::uint8_t channels[numSounds] = { 0, 0, 4, 4, 3, 3, 5, 5, 1, 1, 1, 1, 2, 2, 2, 2, 6, 6, 6, 5, 5, 7, 7, 7, 6, 7, 6, 7, 6, 7, 6, 7 };
    Mix m {};
    for (int s = 0; s < numSounds; ++s)
        m[(std::size_t) s].channel = (std::uint8_t) (channels[s] | (isCymbal (s) ? Place::decayBit : 0));
    return m;
}

// A bank given over to one sound, at eight pitches or eight levels.
struct Multi
{
    enum Kind : std::uint8_t { off, pitch, level };
    std::uint8_t kind = off, sound = 0;
    std::array<std::uint8_t, keysInBank> levels {}, tunes {};
    void begin (Kind k, int s, const Place& p) noexcept
    {
        kind = k;
        sound = (std::uint8_t) s;
        for (int i = 0; i < keysInBank; ++i) // the key on the left is the highest, or the softest
        {
            levels[(std::size_t) i] = (std::uint8_t) (k == level ? 10 + 3 * i : topLevel);
            tunes[(std::size_t) i] = (std::uint8_t) (k == pitch ? topTune - 2 * i : p.slider());
        }
    }
};

// What part of a recording is played. end 0: all of it.
struct Cut { std::uint32_t start = 0, end = 0, loop = 0; };

// Everything about the sounds but the recordings themselves.
struct Kit
{
    std::uint32_t version = 1;
    Mix now = standardMix();
    std::array<Mix, numMixes> mixes = [] { std::array<Mix, numMixes> all {}; all.fill (standardMix()); return all; }();
    std::array<Multi, numBanks> multis {};
    std::array<Cut, numSounds> cuts {};
    std::array<std::uint8_t, numSounds> ranges {}; // of the player's own sounds: 0 to 2
    std::uint8_t defaultDecay = 31, dynamicKeys = 0, midiChannel = 0, omni = 1, pitchKeys = 0, threshold = 0, gainStep = 0, followsMidi = 0; // the last: it waits for MIDI clock

    // What a preset without recordings is: the mixes, and banks given over to one sound. How the recordings are cut and the machine is
    // set up goes with the project.
    void takeMixesOf (const Kit& preset) noexcept
    {
        now = preset.now;
        mixes = preset.mixes;
        multis = preset.multis;
    }

    bool repair() noexcept
    {
        if (version != 1)
            return false;
        const auto mend = [] (Mix& m)
        {
            for (auto& p : m)
            {
                p.level = std::min<std::uint8_t> (p.level, topLevel);
                p.tune = std::min<std::uint8_t> (p.tune, topTune);
                p.decay = std::min<std::uint8_t> (p.decay, topTune);
                p.channel &= Place::decayBit | 7;
            }
        };
        mend (now);
        for (auto& m : mixes)
            mend (m);
        for (auto& m : multis)
        {
            m.kind = m.kind > Multi::level ? (std::uint8_t) Multi::off : m.kind;
            m.sound = std::min<std::uint8_t> (m.sound, numSounds - 1);
            for (int i = 0; i < keysInBank; ++i)
            {
                m.levels[(std::size_t) i] = std::min<std::uint8_t> (m.levels[(std::size_t) i], topLevel);
                m.tunes[(std::size_t) i] = std::min<std::uint8_t> (m.tunes[(std::size_t) i], topTune);
            }
        }
        for (auto& r : ranges)
            r = std::min<std::uint8_t> (r, 2);
        defaultDecay = std::min<std::uint8_t> (defaultDecay, 31);
        midiChannel = std::min<std::uint8_t> (midiChannel, 15);
        threshold = std::min<std::uint8_t> (threshold, 15);
        gainStep = std::min<std::uint8_t> (gainStep, 2);
        return true;
    }
};
} // namespace omega::sp12
