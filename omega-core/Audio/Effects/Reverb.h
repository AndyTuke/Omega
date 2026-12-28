#pragma once

#include "Audio/Effects/SpringReverb.h"
#include "Audio/SwitchFade.h"

#include <memory>
#include <vector>

namespace omega
{
// Room, hall and plate (Signalsmith's reverb network) and a spring tank. A new type fades the old one out, starts clean and
// fades in, and so does the sound going into it. Gives only its wet sound. From mu-core's ReverbSlot (mu 74f40827).
class Reverb
{
public:
    enum Type { room, hall, plate, spring, numTypes };

    struct Settings
    {
        int type = hall;
        float size = 0.75f;      // 0 to 1
        float decay = 2.5f;      // seconds to fall 60 dB
        float preDelayMs = 25.0f; // up to 100
        float diffusion = 0.8f;  // 0 to 1; the spring's chirp
        float damp = 0.3f;       // 0 to 1
        float mod = 0.15f;       // 0 to 1; not the spring's
        float dirt = 0.0f;       // 0 to 1
    };

    // Where a type sounds like its name. The window gives these to the parameters when someone picks the type.
    static Settings startingSettings (int type) noexcept;

    Reverb();
    ~Reverb();

    void prepare (double sampleRate, int maxBlockSize);
    void reset() noexcept;
    void set (const Settings&) noexcept;
    int longestGap() const noexcept { return (int) (0.4 * sampleRate); } // the pre-delay, and the first echo in a big room
    void process (float* left, float* right, int numSamples) noexcept;

private:
    void processPiece (float* left, float* right, int numSamples) noexcept;
    void clearNetwork() noexcept;

    struct Network; // Signalsmith's, kept out of this header
    std::unique_ptr<Network> network;
    SpringReverb theSpring;
    double sampleRate = 48000.0;
    int maxBlock = 512;
    std::vector<float> early[2];
    int write = 0;
    Smoother preDelay, dirt;
    float roomNow = 0.0f, decayNow = 0.0f; // what the network has now: they glide from piece to piece
    SwitchFade fade, entry; // the sound coming out, and going in
    Settings settings;
    int active = hall, wanted = hall;
    bool started = false, snapNext = true;
};
} // namespace omega
