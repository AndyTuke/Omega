// Unit tests for the effects in Audio/Effects: what each does to a sound, that nothing clicks when a knob or the type is
// changed in the smallest blocks, and that nothing runs away. Plain executable, run by CTest.

#include "NoDialogs.h"
#include <Audio/Effects/InsertPlace.h>
#include <Audio/Effects/ModulationEffect.h>
#include <Audio/Effects/Reverb.h>

#include "RetriggerClick.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <random>
#include <string>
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
// ---------------------------------------------------------------- Inserts

using Places = omega::InsertEffect::Knobs;

Places standardPlaces (int type)
{
    Places p {};
    for (size_t k = 0; k < p.size(); ++k)
        if (const auto& knob = omega::insertType (type).knobs[k]; knob.label != nullptr)
            p[k] = knob.placeOf (knob.standard);
    return p;
}
Places with (int type, std::initializer_list<std::pair<int, float>> values) // knobs in their own units
{
    auto p = standardPlaces (type);
    for (const auto& [k, v] : values)
        p[(size_t) k] = omega::insertType (type).knobs[k].placeOf (v);
    return p;
}

struct Insert
{
    explicit Insert (double rate = 48000.0) { place.prepare (rate, true); }
    void process (float* l, float* r, int n) { place.process (l, r, n); }
    omega::InsertPlace place;
};

// How strong one frequency is in part of a sound: 1 for a sine of level 1.
double tone (const std::vector<float>& v, double hz, double rate, size_t from, size_t to)
{
    double c = 0.0, s = 0.0;
    for (size_t i = from; i < to; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (6.283185307179586 * (double) (i - from) / (double) (to - from)), a = 6.283185307179586 * hz * (double) i / rate;
        c += w * v[i] * std::cos (a);
        s += w * v[i] * std::sin (a);
    }
    return 4.0 * std::hypot (c, s) / (double) (to - from);
}
auto sine (double hz, double level, double rate = 48000.0) { return [=] (int i) { return (float) (level * std::sin (6.283185307179586 * hz * i / rate)); }; }

Stereo through (int type, const Places& p, const std::function<float (int)>& sound, double seconds = 1.0, int block = 64, double rate = 48000.0)
{
    auto insert = std::make_unique<Insert> (rate);
    return play (*insert, rate, seconds, block, sound, [&] (double) { insert->place.set (type, true, p); });
}

void insertTable()
{
    for (int type = 1; type < omega::numInsertTypes; ++type)
    {
        const auto& t = omega::insertType (type);
        CHECK (t.name != nullptr && std::string (t.shown).size() <= 10 && omega::makeInsert (type) != nullptr);
        for (const auto& k : t.knobs)
            if (k.label != nullptr)
            {
                CHECK (std::string (k.label).size() <= 6 && k.name != nullptr && k.middle > k.from && k.middle < k.to);
                CHECK (k.standard >= k.from && k.standard <= k.to);
                for (float v : { k.from, k.middle, k.standard, k.to })
                    CHECK (k.choices != nullptr || std::fabs (k.valueAt (k.placeOf (v)) - v) < 1.0e-3f * (k.to - k.from));
            }
    }
}

void insertsInGeneral()
{
    for (int type = 1; type < omega::numInsertTypes; ++type)
    {
        const char* name = omega::insertType (type).name;
        const double rate = 48000.0;
        // Its starting sound is about as loud as what went in.
        const auto out = through (type, standardPlaces (type), hiss(), 2.0);
        const double change = dB (level (out.left, 48000, 96000) / (0.3 / std::sqrt (3.0)));
        std::printf ("  %-18s %+5.1f dB on noise", name, change);
        CHECK (change > -9.0 && change < 7.0);

        // The size of the blocks makes no difference.
        const auto small = through (type, standardPlaces (type), sine (330.0, 0.5), 0.5, 1), big = through (type, standardPlaces (type), sine (330.0, 0.5), 0.5, 480);
        CHECK (std::equal (small.left.begin(), small.left.begin() + 23000, big.left.begin()));

        // Switched on, off and changed to the next type over a low note: no click beyond what either makes by itself.
        const int next = type % (omega::numInsertTypes - 1) + 1;
        auto insert = std::make_unique<Insert>();
        const auto changing = play (*insert, rate, 2.4, 16, lowNote (rate), [&] (double t)
        {
            const int now = t < 1.8 ? type : next;
            insert->place.set (now, (t >= 0.6 && t < 1.2) || t >= 1.5, standardPlaces (now));
        });
        const double own = std::max (click (through (type, standardPlaces (type), lowNote (rate)).left, rate, 0.5, 1.0),
                                     click (through (next, standardPlaces (next), lowNote (rate)).left, rate, 0.5, 1.0));
        double most = 0.0;
        for (double at : { 0.6, 1.2, 1.5, 1.8 })
            most = std::max (most, click (changing.left, rate, at - 0.005, at + 0.08));
        std::printf (", click %.4f, of its own %.4f\n", most, own);
        CHECK (most < own * 1.3 + 0.01);
        CHECK (std::equal (changing.left.begin() + 100, changing.left.begin() + 28000, play (*std::make_unique<Insert>(), rate, 0.6, 16, lowNote (rate), [] (double) {}).left.begin() + 100)); // off: untouched

        // Every knob thrown anywhere, loud noise and bad numbers: it stays a sound, and falls silent after.
        auto dice = std::make_shared<std::mt19937> ((unsigned) type);
        auto rough = std::make_unique<Insert>();
        auto p = standardPlaces (type);
        const auto wild = play (*rough, rate, 12.0, 32, [dice] (int i) { return i > 480000 ? 0.0f : i % 50021 == 50020 ? NAN : std::uniform_real_distribution<float> (-1.0f, 1.0f) (*dice); }, [&] (double)
        {
            if ((*dice)() % 40 == 0)
                p[(*dice)() % 4] = (float) ((*dice)() % 5) * 0.25f;
            rough->place.set (type, true, p);
        });
        double loudest = 0.0;
        bool finite = true;
        for (float v : wild.left)
        {
            finite = finite && std::isfinite (v);
            loudest = std::max (loudest, (double) std::fabs (v));
        }
        CHECK (finite && loudest < 60.0);
        CHECK (level (wild.left, 570000, 576000) < 1.0e-3);
        if (! finite || loudest >= 60.0 || level (wild.left, 570000, 576000) >= 1.0e-3)
            std::printf ("    %s: loudest %.1f, left over %.5f\n", name, loudest, level (wild.left, 570000, 576000));
    }
}

void insertsDoTheirWork()
{
    using I = omega::Insert;
    const auto levelOf = [] (I type, const Places& p, double hz, double loud) // dB out over in, once settled
    {
        return dB (level (through ((int) type, p, sine (hz, loud), 1.5).left, 48000, 72000) / (loud / std::sqrt (2.0)));
    };
    const auto near = [] (double value, double wanted, double by) { if (std::fabs (value - wanted) > by) std::printf ("  %.3f, wanted %.3f\n", value, wanted); return std::fabs (value - wanted) <= by; };

    // EQ: flat is untouched; each band where it says.
    const auto flat = through ((int) I::equaliser, standardPlaces ((int) I::equaliser), hiss());
    auto same = hiss();
    double off = 0.0;
    for (float v : flat.left)
        off = std::max (off, (double) std::fabs (v - same (0)));
    CHECK (off < 1.0e-6);
    const auto eq = with ((int) I::equaliser, { { 0, 12.0f }, { 1, -12.0f }, { 2, 1000.0f }, { 3, 6.0f } });
    CHECK (near (levelOf (I::equaliser, eq, 40.0, 0.1), 12.0, 0.6) && near (levelOf (I::equaliser, eq, 1000.0, 0.1), -12.0, 0.8) && near (levelOf (I::equaliser, eq, 18000.0, 0.1), 6.0, 0.6));

    // Compressor: 4 to 1 above the threshold, untouched below.
    const auto squeeze = with ((int) I::compressor, { { 0, -20.0f }, { 1, 1.0f }, { 2, 300.0f } });
    CHECK (near (levelOf (I::compressor, squeeze, 1000.0, 0.01), 0.0, 0.05) && near (levelOf (I::compressor, squeeze, 1000.0, 1.0), -15.0, 1.0));

    // Gate: a quiet sound goes, a loud one stays.
    CHECK (levelOf (I::gate, standardPlaces ((int) I::gate), 1000.0, 0.003) < -55.0 && near (levelOf (I::gate, standardPlaces ((int) I::gate), 1000.0, 0.3), 0.0, 0.01));

    // Limiter: nothing over the ceiling, whatever comes; and quiet sounds only late.
    const auto wall = through ((int) I::limiter, with ((int) I::limiter, { { 0, 18.0f }, { 1, -6.0f }, { 2, 20.0f } }), hiss(), 3.0);
    double top = 0.0;
    for (float v : wall.left)
        top = std::max (top, (double) std::fabs (v));
    std::printf ("  limiter at -6 dB: %.2f dB at most\n", dB (top));
    CHECK (dB (top) < -5.95 && dB (top) > -7.0);
    const auto quiet = through ((int) I::limiter, standardPlaces ((int) I::limiter), sine (1000.0, 0.1), 0.5);
    CHECK (std::fabs (quiet.left[10000] - sine (1000.0, 0.1) (10000 - 71)) < 1.0e-5f);

    // Drives: harmonics rise, and what a high note folds back stays low.
    for (auto type : { I::overdrive, I::tape, I::folder })
    {
        const auto low = through ((int) type, with ((int) type, { { 0, 60.0f } }), sine (500.0, 0.5)), high = through ((int) type, with ((int) type, { { 0, 40.0f } }), sine (7000.0, 0.3));
        const double third = tone (low.left, 1500.0, 48000.0, 24000, 48000), folded = tone (high.left, 48000.0 * 2.0 - 7000.0 * 13.0, 48000.0, 24000, 48000), one = tone (high.left, 7000.0, 48000.0, 24000, 48000);
        std::printf ("  %s: third harmonic %.1f dB, folded back %.1f dB\n", omega::insertType ((int) type).name, dB (third), dB (folded / one));
        CHECK (dB (third) > -40.0 && dB (folded / one) < -40.0);
    }

    // The ones with a pitch are in tune.
    const auto shifted = through ((int) I::shifter, with ((int) I::shifter, { { 0, 100.0f }, { 3, 100.0f } }), sine (1000.0, 0.5));
    CHECK (near (tone (shifted.left, 1100.0, 48000.0, 24000, 48000), 0.5, 0.03) && tone (shifted.left, 900.0, 48000.0, 24000, 48000) < 0.01 && tone (shifted.left, 1000.0, 48000.0, 24000, 48000) < 0.01);
    const auto rung = through ((int) I::ringModulator, with ((int) I::ringModulator, { { 0, 200.0f }, { 1, 100.0f } }), sine (1000.0, 0.5));
    CHECK (near (tone (rung.left, 1200.0, 48000.0, 24000, 48000), 0.25, 0.01) && near (tone (rung.left, 800.0, 48000.0, 24000, 48000), 0.25, 0.01));
    const auto comb = with ((int) I::comb, { { 0, 440.0f }, { 1, 90.0f }, { 2, 40.0f }, { 3, 100.0f } });
    const double atPitch = levelOf (I::comb, comb, 440.0, 0.1);
    CHECK (atPitch > levelOf (I::comb, comb, 434.0, 0.1) && atPitch > levelOf (I::comb, comb, 446.0, 0.1) && atPitch > 8.0 && levelOf (I::comb, comb, 220.0, 0.1) < -10.0);

    // Filter: each kind; vowel: the first peak of "ah"; tremolo: as deep as it says, and side to side.
    const auto kind = [] (float k) { return with ((int) I::filter, { { 0, 1000.0f }, { 1, 0.0f }, { 2, k } }); };
    CHECK (levelOf (I::filter, kind (0.0f), 8000.0, 0.1) < -30.0 && near (levelOf (I::filter, kind (0.0f), 100.0, 0.1), 0.0, 0.3));
    CHECK (levelOf (I::filter, kind (2.0f), 100.0, 0.1) < -30.0 && near (levelOf (I::filter, kind (2.0f), 8000.0, 0.1), 0.0, 0.3));
    CHECK (levelOf (I::vowel, standardPlaces ((int) I::vowel), 800.0, 0.1) > levelOf (I::vowel, standardPlaces ((int) I::vowel), 200.0, 0.1) + 15.0);
    const auto swung = through ((int) I::tremolo, with ((int) I::tremolo, { { 0, 1.0f }, { 1, 100.0f }, { 2, 180.0f } }), [] (int) { return 0.5f; }, 1.0);
    CHECK (near (swung.left[12000], 0.5, 0.005) && near (swung.right[12000], 0.0, 0.005) && near (swung.left[36000], 0.0, 0.005) && near (swung.right[36000], 0.5, 0.005));
}
} // namespace

int main()
{
    modulationTypes();
    delayTimes();
    reverbTypes();
    anything();
    insertTable();
    insertsInGeneral();
    insertsDoTheirWork();
    std::printf (failures == 0 ? "All effects tests passed\n" : "%d effects tests FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
