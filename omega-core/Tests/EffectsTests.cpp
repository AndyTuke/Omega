// Unit tests for the effects in Audio/Effects: what each does to a sound, that nothing clicks when a knob or the type is
// changed in the smallest blocks, and that nothing runs away. Plain executable, run by CTest.

#include <Audio/Effects/ModulationEffect.h>
#include <Audio/Effects/Reverb.h>

#include "RetriggerClick.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <random>
#include <vector>

namespace
{
int failures = 0;
#define CHECK(x) do { if (! (x)) { std::printf ("FAILED line %d: %s\n", __LINE__, #x); ++failures; } } while (false)

struct Stereo { std::vector<float> left, right; };

double level (const std::vector<float>& v, size_t from, size_t to)
{
    double sum = 0.0;
    for (size_t i = from; i < to; ++i)
        sum += (double) v[i] * v[i];
    return std::sqrt (sum / (double) (to - from));
}
double dB (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

// Plays `seconds` of a sound through an effect in small blocks; `change` is called before each block with the time.
template <class Effect>
Stereo play (Effect& effect, double rate, double seconds, int block, const std::function<float (int)>& sound, const std::function<void (double)>& change)
{
    Stereo s;
    const int total = (int) (seconds * rate);
    std::vector<float> l ((size_t) block), r ((size_t) block);
    for (int at = 0; at < total; at += block)
    {
        change (at / rate);
        for (int i = 0; i < block; ++i)
            l[(size_t) i] = r[(size_t) i] = sound (at + i);
        effect.process (l.data(), r.data(), block);
        s.left.insert (s.left.end(), l.begin(), l.end());
        s.right.insert (s.right.end(), r.begin(), r.end());
    }
    return s;
}

// The loudest thing above 2 kHz from a time on: with a low note playing, that is a click.
double click (const std::vector<float>& v, double rate, double from, double to)
{
    omega::tests::ClickFilter filter (rate);
    double most = 0.0;
    for (size_t i = 0; i < v.size() && i < (size_t) (to * rate); ++i)
    {
        const double y = std::fabs (filter.process (v[i]));
        if (i >= (size_t) (from * rate))
            most = std::max (most, y);
    }
    return most;
}

auto lowNote (double rate) { return [rate] (int i) { return 0.5f * (float) std::sin (6.283185307179586 * 110.0 * i / rate); }; }
auto oneClick() { return [] (int i) { return i == 0 ? 1.0f : 0.0f; }; }
auto hiss()
{
    auto dice = std::make_shared<std::mt19937> (1u);
    return [dice] (int) { return std::uniform_real_distribution<float> (-0.3f, 0.3f) (*dice); };
}

void modulationTypes()
{
    using M = omega::ModulationEffect;
    for (double rate : { 44100.0, 96000.0 })
        for (int type = 0; type < M::numTypes; ++type)
        {
            M m;
            m.prepare (rate);
            M::Settings s;
            s.type = type;
            s.feedback = 0.5f;
            m.set (s);
            const auto out = play (m, rate, 2.0, 64, hiss(), [] (double) {});
            const double in = 0.3 / std::sqrt (3.0), wet = level (out.left, (size_t) rate, (size_t) (rate * 2));
            std::printf ("  modulation %d at %.0f: %+.1f dB\n", type, rate, dB (wet / in));
            CHECK (dB (wet / in) > -6.0 && dB (wet / in) < 6.0);
        }

    // A new type, and every knob thrown from end to end, in blocks of 16: no click over a low note.
    M m;
    const double rate = 48000.0;
    for (int from = 0; from < M::numTypes; ++from)
        for (int to = 0; to < M::numTypes; ++to)
        {
            m.prepare (rate);
            M::Settings s;
            s.type = from;
            const auto out = play (m, rate, 1.6, 16, lowNote (rate), [&] (double t) { s.type = t < 1.0 ? from : to; m.set (s); });
            const double before = click (out.left, rate, 0.6, 0.99), after = click (out.left, rate, 0.99, 1.6);
            CHECK (after < before + 0.004); // -48 dB
            if (after >= before + 0.004)
                std::printf ("  type %d to %d: %.4f, was %.4f\n", from, to, after, before);
        }
    using Turn = std::function<void (M::Settings&, bool)>;
    const std::pair<const char*, Turn> knobs[] = {
        { "depth", [] (M::Settings& s, bool on) { s.depth = on ? 1.0f : 0.0f; } }, { "feedback", [] (M::Settings& s, bool on) { s.feedback = on ? 0.8f : 0.0f; } },
        { "spread", [] (M::Settings& s, bool on) { s.spread = on ? 1.0f : 0.0f; } }, { "voices", [] (M::Settings& s, bool on) { s.voices = on ? 4 : 2; } },
        { "stages", [] (M::Settings& s, bool on) { s.stages = on ? 12 : 2; } }, { "rate", [] (M::Settings& s, bool on) { s.rate = on ? 2.0f : 0.1f; } } };
    for (int type = 0; type < M::numTypes; ++type)
        for (const auto& [name, turn] : knobs)
        {
            m.prepare (rate);
            M::Settings s;
            s.type = type;
            const auto out = play (m, rate, 1.6, 16, lowNote (rate), [&, &turnIt = turn] (double t) { turnIt (s, t >= 1.0 && t < 1.3); m.set (s); });
            const double worst = std::max (click (out.left, rate, 0.99, 1.6), click (out.right, rate, 0.99, 1.6));
            if (worst > 0.006)
                std::printf ("  type %d, %s: click %.4f\n", type, name, worst);
            CHECK (worst < 0.02);
        }
}

void delayTimes()
{
    const double rate = 48000.0;
    struct D : omega::StereoDelay
    {
        void process (float* l, float* r, int n) { for (int i = 0; i < n; ++i) tick (l[i], r[i]); }
    } d;
    d.prepare (rate, 6.0);
    omega::StereoDelay::Settings s;
    s.timeMs = 250.0f;
    s.feedback = 0.5f;
    d.set (s);
    auto out = play (d, rate, 1.0, 64, oneClick(), [] (double) {});
    CHECK (std::fabs (out.left[12000] - 1.0f) < 0.01f);
    CHECK (std::fabs (out.left[24000] - 0.5f) < 0.02f);
    CHECK (std::fabs (level (out.left, 100, 11900)) < 1.0e-6);

    d.reset();
    s.pingPong = true;
    d.set (s);
    out = play (d, rate, 1.0, 64, oneClick(), [] (double) {});
    CHECK (std::fabs (out.left[12000]) > 0.9f && std::fabs (out.right[12000]) < 0.01f);  // left first
    CHECK (std::fabs (out.right[24000]) > 0.4f && std::fabs (out.left[24000]) < 0.01f);  // then right

    // Longer than there is room for: the longest there is. And flat out for a minute: it stays in bounds.
    d.reset();
    s = {};
    s.timeMs = 60000.0f;
    d.set (s);
    out = play (d, rate, 6.5, 64, oneClick(), [] (double) {});
    CHECK (std::fabs (out.left[(size_t) (6.0 * rate)]) > 0.9f);
    d.reset();
    s = { 100.0f, 0.98f, 1.0f, 1.0f, 20000.0f, true };
    d.set (s);
    out = play (d, rate, 60.0, 64, hiss(), [] (double) {});
    double most = 0.0;
    for (float v : out.left)
        most = std::max (most, (double) std::fabs (v));
    std::printf ("  delay flat out: %.1f at most\n", most);
    CHECK (most < 8.0);

    // Knobs thrown about, over a low note.
    d.reset();
    s = {};
    s.timeMs = 200.0f;
    out = play (d, rate, 2.0, 16, lowNote (rate), [&] (double t)
    {
        s.feedback = t > 1.2 ? 0.0f : 0.5f;
        s.toneHz = t > 1.4 ? 500.0f : 20000.0f;
        s.dirt = t > 1.6 ? 0.2f : 0.0f;
        s.pingPong = t > 1.8;
        d.set (s);
    });
    const double worst = click (out.left, rate, 1.0, 2.0);
    std::printf ("  delay, knobs thrown: click %.4f\n", worst);
    CHECK (worst < 0.01);
}

void reverbTypes()
{
    using R = omega::Reverb;
    for (double rate : { 44100.0, 96000.0 })
        for (int type = 0; type < R::numTypes; ++type)
        {
            R r;
            r.prepare (rate, 256);
            auto s = R::startingSettings (type);
            r.set (s);
            const auto loud = play (r, rate, 6.0, 256, hiss(), [] (double) {});
            const double in = 0.3 / std::sqrt (3.0), wet = level (loud.left, (size_t) (rate * 3), (size_t) (rate * 6));

            // How long it takes to fall from 5 to 35 dB below its start, doubled: the time to fall 60.
            r.reset();
            r.set (s);
            const auto tail = play (r, rate, 8.0, 256, [h = hiss(), rate] (int i) { const float x = h (i); return i < (int) rate ? x : 0.0f; }, [] (double) {});
            const auto window = (size_t) (rate * 0.05);
            double from = -1.0, to = -1.0, start = level (tail.left, (size_t) rate - window * 4, (size_t) rate);
            for (size_t at = (size_t) rate; at + window < tail.left.size() && to < 0.0; at += window / 5)
            {
                const double now = dB (level (tail.left, at, at + window) / start);
                if (from < 0.0 && now < -5.0)
                    from = at / rate;
                if (now < -35.0)
                    to = at / rate;
            }
            double both = 0.0, l2 = 0.0, r2 = 0.0;
            for (size_t i = (size_t) (rate * 3); i < loud.left.size(); ++i)
            {
                both += loud.left[i] * loud.right[i];
                l2 += loud.left[i] * loud.left[i];
                r2 += loud.right[i] * loud.right[i];
            }
            std::printf ("  reverb %d at %.0f: %+.1f dB, falls 60 dB in %.2f s (set %.2f), sides alike %.2f\n", type, rate, dB (wet / in), 2.0 * (to - from), s.decay, both / std::sqrt (l2 * r2));
            CHECK (to > 0.0 && 2.0 * (to - from) > 0.4 * s.decay && 2.0 * (to - from) < 1.6 * s.decay);
            CHECK (both / std::sqrt (l2 * r2) < 0.7); // wide
        }

    // A new type, a new size, and the other knobs, in blocks of 16.
    const double rate = 48000.0;
    R r;
    for (int from = 0; from < R::numTypes; ++from)
        for (int to = 0; to < R::numTypes; ++to)
        {
            r.prepare (rate, 16);
            auto s = R::startingSettings (from);
            const auto out = play (r, rate, 2.0, 16, lowNote (rate), [&] (double t) { if (t >= 1.5) s = R::startingSettings (to); r.set (s); });
            const double before = click (out.left, rate, 1.0, 1.49), after = click (out.left, rate, 1.49, 2.0);
            std::printf ("  reverb %d to %d: click %.4f, was %.4f\n", from, to, after, before);
            CHECK (after < before + 0.01);
        }
    r.prepare (rate, 16);
    auto s = R::startingSettings (R::hall);
    const auto out = play (r, rate, 3.0, 16, lowNote (rate), [&] (double t)
    {
        s.size = t > 1.2 && t < 1.8 ? 0.1f : 0.9f;
        s.decay = t > 2.0 ? 0.5f : 2.0f;
        s.dirt = t > 2.4 ? 1.0f : 0.0f;
        s.preDelayMs = t > 2.6 ? 0.0f : 50.0f;
        r.set (s);
    });
    std::printf ("  reverb, size %.4f, decay %.4f, dirt %.4f, pre-delay %.4f\n", click (out.left, rate, 1.1, 1.95), click (out.left, rate, 1.95, 2.35), click (out.left, rate, 2.35, 2.59), click (out.left, rate, 2.59, 3.0));
    CHECK (click (out.left, rate, 1.1, 3.0) < 0.02);
}

// Anything at all, for a while: finite and in bounds, and a reset leaves nothing behind.
void anything()
{
    std::mt19937 dice (3);
    const auto roll = [&] (float from, float to) { return std::uniform_real_distribution<float> (from, to) (dice); };
    const double rate = 48000.0;
    omega::ModulationEffect m;
    omega::Reverb r;
    m.prepare (rate);
    r.prepare (rate, 64);
    omega::ModulationEffect::Settings ms;
    omega::Reverb::Settings rs;
    const auto throwKnobs = [&] (double)
    {
        if (roll (0, 1) < 0.02f)
            ms = { (int) roll (0, 8), roll (0.01f, 20), roll (0, 1), roll (-1, 1), roll (0, 1), (int) roll (2, 5), (int) roll (2, 13), roll (1, 500) };
        if (roll (0, 1) < 0.02f)
            rs = { (int) roll (0, 8), roll (0, 1), roll (0.1f, 10), roll (0, 100), roll (0, 1), roll (0, 1), roll (0, 1), roll (0, 1) };
        m.set (ms);
        r.set (rs);
    };
    for (auto* out : { new Stereo (play (m, rate, 30.0, 64, hiss(), throwKnobs)), new Stereo (play (r, rate, 30.0, 64, hiss(), throwKnobs)) })
    {
        double most = 0.0;
        bool finite = true;
        for (float v : out->left)
        {
            finite = finite && std::isfinite (v);
            most = std::max (most, (double) std::fabs (v));
        }
        std::printf ("  anything at all: %.2f at most\n", most);
        CHECK (finite && most < 6.0);
        delete out;
    }
    m.reset();
    r.reset();
    CHECK (level (play (m, rate, 1.0, 64, [] (int) { return 0.0f; }, [&] (double) { m.set (ms); }).left, 0, 48000) == 0.0);
    CHECK (level (play (r, rate, 1.0, 64, [] (int) { return 0.0f; }, [&] (double) { r.set (rs); }).left, 0, 48000) == 0.0);
}
} // namespace

int main()
{
    modulationTypes();
    delayTimes();
    reverbTypes();
    anything();
    std::printf (failures == 0 ? "All effects tests passed\n" : "%d effects tests FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
