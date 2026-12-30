// Plaits needs the constants of the maths header by their old names, and that header may only be asked once.
#ifndef _USE_MATH_DEFINES
 #define _USE_MATH_DEFINES
#endif
#include "Audio/FmVoices.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

// Plaits builds for a computer, and not for its own chip, with this name defined; nothing outside this file sees it.
#define TEST
#if defined (_MSC_VER)
 #pragma warning (push, 0)
#endif
#include "plaits/dsp/fm/lfo.h"
#include "plaits/dsp/fm/voice.h"
#if defined (_MSC_VER)
 #pragma warning (pop)
#endif

namespace omega::volcafm
{
using plaits::fm::Patch;

struct FmVoices::Player
{
    plaits::fm::Voice<6> voice;
    int key = -1;
    float note = 60.0f, velocity = 0.8f, level = 1.0f;
    float fade = 1.0f;                 // below 1 it is making room for another
    bool gate = false, sounds = false, fading = false;
    bool early = false;                // begun while another program was still to come: it begins again with that one
    int quietBlocks = 0;
    std::uint32_t age = 0;
};

struct FmVoices::Parts
{
    plaits::fm::Algorithms<6> algorithms;
    plaits::fm::Lfo lfo;
    std::array<Player, numPlayers> players;
    Patch patch;                       // the program with the panel's changes: what the players read
    Program program {}, wanted {};
    Shape shape, wantedShape;
    float dip = 1.0f;                  // to 0 and back while the operators are wired another way
    std::uint32_t age = 0;
    int algorithmOf (const Program& p, const Shape& s) const { return s.algorithm > 0 ? s.algorithm - 1 : p[byte::algorithm]; }
};

namespace
{
constexpr float dipPerSample = 1.0f / (0.005f * (float) FmVoices::sampleRate), fadePerSample = 1.0f / (0.004f * (float) FmVoices::sampleRate);
constexpr float quiet = 3.0e-5f;
constexpr int plainPitchDepth = 3; // for a program whose LFO is not let near the pitch, when the knob asks for it
} // namespace

FmVoices::FmVoices() : parts (std::make_unique<Parts>())
{
    parts->algorithms.Init();
    parts->program = parts->wanted = plainProgram();
    prepare();
}
FmVoices::~FmVoices() = default;

void FmVoices::prepare()
{
    parts->lfo.Init ((float) sampleRate);
    for (auto& p : parts->players)
        p.gate = p.sounds = p.fading = false;
    parts->program = parts->wanted;
    parts->shape = parts->wantedShape;
    parts->dip = 1.0f;
    build();
}

void FmVoices::set (const Program& p, const Shape& s) noexcept
{
    parts->wanted = p;
    parts->wantedShape = s;
}

// The program as Plaits has it: the same bytes in the same order. Both knobs of an envelope make it longer to the right.
void FmVoices::build() noexcept
{
    static_assert (sizeof (Patch) == (size_t) byte::count + 1);
    auto& patch = parts->patch;
    std::memcpy (&patch, parts->program.data(), parts->program.size());
    patch.active_operators = 0x3f;
    patch.algorithm = (std::uint8_t) parts->algorithmOf (parts->program, parts->shape);

    const auto& s = parts->shape;
    const auto slower = [] (std::uint8_t& rate, int by) { rate = (std::uint8_t) std::clamp ((int) rate - by, 0, 99); };
    for (int i = 0; i < 6; ++i)
    {
        const bool modulates = parts->algorithms.is_modulator (patch.algorithm, i);
        auto& e = patch.op[i].envelope;
        slower (e.rate[0], modulates ? s.modAttack : s.carAttack);
        for (int r = 1; r < 4; ++r)
            slower (e.rate[r], modulates ? s.modDecay : s.carDecay);
    }
    auto& m = patch.modulations;
    m.rate = (std::uint8_t) std::clamp ((int) m.rate + s.lfoRate, 0, 99);
    m.pitch_mod_depth = (std::uint8_t) std::clamp ((int) m.pitch_mod_depth + s.lfoDepth, 0, 99);
    if (s.lfoDepth > 0 && m.pitch_mod_sensitivity == 0)
        m.pitch_mod_sensitivity = plainPitchDepth;
    parts->lfo.Set (m);

    for (auto& p : parts->players)
        if (p.sounds)
        {
            if (std::exchange (p.early, false))
                p.voice.Init (&parts->algorithms, (float) sampleRate);
            p.voice.SetPatch (&patch);
            p.voice.Setup();
        }
}

void FmVoices::adopt() noexcept
{
    parts->program = parts->wanted;
    parts->shape = parts->wantedShape;
    build();
}
bool FmVoices::anySounding() const noexcept
{
    return std::any_of (parts->players.begin(), parts->players.end(), [] (const Player& p) { return p.sounds; });
}

void FmVoices::start (int key, float note, int velocity, int voices, float level) noexcept
{
    auto& players = parts->players;
    int busy = 0;
    for (const auto& p : players)
        busy += p.sounds && ! p.fading ? 1 : 0;
    for (; busy >= std::max (1, voices); --busy)
    {
        // One that was let go before one that is held, and of those the oldest
        Player* oldest = nullptr;
        for (auto& p : players)
            if (p.sounds && ! p.fading && (oldest == nullptr || p.gate < oldest->gate || (p.gate == oldest->gate && p.age < oldest->age)))
                oldest = &p;
        if (oldest == nullptr)
            break;
        oldest->fading = true;
        oldest->gate = false;
    }

    const bool changes = parts->wanted != parts->program || ! (parts->wantedShape == parts->shape);
    if (changes && ! anySounding())
        adopt();
    if (! anyGated())
        parts->lfo.Reset();
    Player* chosen = &players[0];
    for (auto& p : players)
        if (! p.sounds || (chosen->sounds && p.fade < chosen->fade))
        {
            chosen = &p;
            if (! p.sounds)
                break;
        }
    auto& p = *chosen;
    p.voice.Init (&parts->algorithms, (float) sampleRate);
    p.voice.SetPatch (&parts->patch);
    p.voice.Setup();
    p.key = key;
    p.note = note;
    p.velocity = (float) std::clamp (velocity, 1, 127) / 127.0f;
    p.level = level;
    p.fade = 1.0f;
    p.gate = p.sounds = true;
    p.fading = false;
    p.early = parts->wanted != parts->program;
    p.quietBlocks = 0;
    p.age = ++parts->age;
}

void FmVoices::release (int key) noexcept
{
    for (auto& p : parts->players)
        if (p.key == key)
            p.gate = false;
}
void FmVoices::releaseAll() noexcept
{
    for (auto& p : parts->players)
        p.gate = false;
}
void FmVoices::fadeAll() noexcept
{
    for (auto& p : parts->players)
    {
        p.fading = p.fading || p.sounds;
        p.gate = false;
    }
}
bool FmVoices::isGated (int key) const noexcept
{
    return std::any_of (parts->players.begin(), parts->players.end(), [key] (const Player& p) { return p.gate && p.key == key; });
}
bool FmVoices::anyGated() const noexcept
{
    return std::any_of (parts->players.begin(), parts->players.end(), [] (const Player& p) { return p.gate; });
}

void FmVoices::renderVoices (float* out, float bend) noexcept
{
    auto& lfo = parts->lfo;
    lfo.Step ((float) blockSize);
    std::array<float, blockSize> own, second, third;
    for (auto& p : parts->players)
    {
        if (! p.sounds)
            continue;
        plaits::fm::Voice<6>::Parameters s;
        s.sustain = false;
        s.gate = p.gate;
        s.note = std::clamp (p.note + bend + (float) (parts->patch.transpose - 24), -12.0f, 132.0f);
        s.velocity = p.velocity;
        s.brightness = 0.5f;
        s.envelope_control = p.gate ? 0.5f : 0.3f; // where neither the rates before the release, nor the release, are changed
        s.pitch_mod = lfo.pitch_mod();
        s.amp_mod = lfo.amp_mod();
        own.fill (0.0f);
        second.fill (0.0f);
        third.fill (0.0f);
        float* buffers[4] = { own.data(), second.data(), third.data(), third.data() };
        p.voice.Render (s, buffers, (size_t) blockSize);

        float loudest = 0.0f;
        for (int i = 0; i < blockSize; ++i)
        {
            if (p.fading)
                p.fade = std::max (0.0f, p.fade - fadePerSample);
            const float x = own[(size_t) i];
            loudest = std::max (loudest, std::fabs (x));
            out[i] += p.level * p.fade * x;
        }
        p.quietBlocks = loudest < quiet && ! p.gate ? p.quietBlocks + 1 : 0;
        if (p.fade <= 0.0f || p.quietBlocks > 60)
            p.sounds = false;
    }
}

void FmVoices::render (float* out, float bend) noexcept
{
    const bool another = parts->wanted != parts->program || ! (parts->wantedShape == parts->shape);
    const bool sounding = anySounding();
    const bool rewired = another && sounding && parts->algorithmOf (parts->wanted, parts->wantedShape) != parts->algorithmOf (parts->program, parts->shape);
    if (another && (! rewired || parts->dip <= 0.0f))
        adopt();
    std::fill_n (out, blockSize, 0.0f);
    renderVoices (out, bend);
    const bool down = rewired && parts->dip > 0.0f;
    if (! down && parts->dip >= 1.0f)
        return;
    for (int i = 0; i < blockSize; ++i)
    {
        parts->dip = std::clamp (parts->dip + (down ? -dipPerSample : dipPerSample), 0.0f, 1.0f);
        out[i] *= parts->dip * parts->dip * (3.0f - 2.0f * parts->dip);
    }
}

bool isModulator (int algorithm, int op) noexcept
{
    static const auto all = [] { auto a = std::make_unique<plaits::fm::Algorithms<6>>(); a->Init(); return a; }();
    return all->is_modulator (std::clamp (algorithm, 0, 31), 5 - std::clamp (op, 0, 5));
}
} // namespace omega::volcafm
