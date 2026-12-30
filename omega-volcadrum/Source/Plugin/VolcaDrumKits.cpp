#include "Plugin/VolcaDrumKits.h"

namespace omega::volcadrum
{
namespace
{
struct LayerSpec { int source = sine, modulator = riseFall, shape = exponential; float level = 0.0f, hertz = 100.0f, bend = 0.0f, rate = 0.5f, attack = 0.0f, release = 0.4f; }; // bend: -1 to 1
struct PartSpec { LayerSpec one, two; float bit = 0.0f, fold = 0.0f, drive = 0.0f, pan = 0.0f, gain = 0.7f, send = 0.0f; bool chokes = false, inSemitones = false; }; // pan: -1 to 1
struct KitSpec { const char* name; bool isString; float decay, body, tune; std::array<PartSpec, numParts> parts; };

Kit kitOf (const KitSpec& spec)
{
    Kit kit {};
    for (int p = 0; p < numParts; ++p)
    {
        const auto& part = spec.parts[(size_t) p];
        for (int l = 0; l < layersPerPart; ++l)
        {
            const auto& from = l == 0 ? part.one : part.two;
            const float values[] = { (float) soundOf (from.source, from.modulator, from.shape), 12.0f * std::log2 (from.hertz / lowestHertz) / semitonesOfPitch, 0.5f + 0.5f * from.bend, from.rate, from.attack, from.release };
            std::copy (std::begin (values), std::end (values), kit.begin() + layerPlace (layerOf (p, l)));
        }
        const float own[] = { part.one.level, part.two.level, part.bit, part.fold, part.drive, 0.5f + 0.5f * part.pan, part.gain, part.send, part.inSemitones ? 1.0f : 0.0f, part.chokes ? 1.0f : 0.0f };
        std::copy (std::begin (own), std::end (own), kit.begin() + partPlace (p, 0));
    }
    const float wave[] = { spec.decay, spec.body, spec.tune, spec.isString ? 1.0f : 0.0f };
    std::copy (std::begin (wave), std::end (wave), kit.begin() + wavePlace (0));
    return kit;
}

// Shorter names for the table.
constexpr auto RF = riseFall;
constexpr auto OSC = oscillate;
constexpr auto RND = randomly;
constexpr auto EXP = exponential;
constexpr auto LIN = linear;
constexpr auto CLAP = peaks;
constexpr auto HN = highNoise;
constexpr auto LN = lowNoise;
constexpr auto BN = bandNoise;

// source, modulator, shape, level, hertz, bend, rate, attack, release; then .bit .fold .drive .pan .gain .send .chokes .inSemitones
const std::array<KitSpec, numKits> specs { {
    { "First Light", false, 0.42f, 0.55f, 0.50f, { {
        { .one = { sine, RF, EXP, 0.95f, 48, 0.72f, 0.50f, 0.0f, 0.66f }, .two = { HN, RF, EXP, 0.35f, 2500, 0.0f, 0.5f, 0.0f, 0.08f }, .drive = 0.15f },
        { .one = { sine, RF, EXP, 0.70f, 185, 0.45f, 0.60f, 0.0f, 0.42f }, .two = { HN, RF, EXP, 0.75f, 1400, 0.0f, 0.5f, 0.0f, 0.50f }, .send = 0.25f },
        { .one = { HN, RF, EXP, 0.55f, 8200, 0.0f, 0.5f, 0.0f, 0.26f }, .pan = 0.25f, .chokes = true },
        { .one = { HN, RF, EXP, 0.55f, 7400, 0.0f, 0.5f, 0.0f, 0.60f }, .pan = 0.25f, .chokes = true },
        { .one = { sine, RF, EXP, 0.75f, 220, 0.20f, 0.45f, 0.0f, 0.50f }, .pan = -0.35f, .send = 0.65f, .inSemitones = true },
        { .one = { BN, RF, CLAP, 0.80f, 1200, 0.0f, 0.5f, 0.12f, 0.50f }, .pan = -0.15f, .send = 0.2f } } } },
    { "Glass Bottles", true, 0.62f, 0.85f, 0.72f, { {
        { .one = { sine, RF, EXP, 0.95f, 55, 0.66f, 0.55f, 0.0f, 0.55f } },
        { .one = { BN, RF, EXP, 0.80f, 2600, -0.25f, 0.6f, 0.0f, 0.42f }, .two = { sine, RF, EXP, 0.45f, 330, 0.3f, 0.7f, 0.0f, 0.30f }, .send = 0.50f },
        { .one = { sine, RND, EXP, 0.40f, 5200, 0.45f, 0.92f, 0.0f, 0.22f }, .two = { HN, RF, EXP, 0.40f, 9000, 0.0f, 0.5f, 0.0f, 0.20f }, .pan = 0.3f, .chokes = true },
        { .one = { sine, RND, EXP, 0.40f, 4300, 0.5f, 0.95f, 0.0f, 0.55f }, .pan = 0.3f, .send = 0.3f, .chokes = true },
        { .one = { sine, RF, EXP, 0.60f, 660, 0.0f, 0.5f, 0.0f, 0.30f }, .two = { sine, RF, EXP, 0.35f, 1764, 0.0f, 0.5f, 0.0f, 0.22f }, .pan = -0.3f, .send = 0.80f, .inSemitones = true },
        { .one = { HN, RF, EXP, 0.60f, 3500, 0.0f, 0.5f, 0.0f, 0.12f }, .pan = -0.2f, .send = 0.90f } } } },
    { "Rust Belt", false, 0.35f, 0.40f, 0.38f, { {
        { .one = { sine, RF, EXP, 0.95f, 43, 0.80f, 0.45f, 0.0f, 0.62f }, .two = { saw, RF, EXP, 0.35f, 43, 0.6f, 0.6f, 0.0f, 0.30f }, .fold = 0.25f, .drive = 0.45f, .gain = 0.6f },
        { .one = { LN, RF, EXP, 0.80f, 4200, 0.3f, 0.6f, 0.0f, 0.52f }, .two = { saw, RF, EXP, 0.50f, 160, 0.4f, 0.65f, 0.0f, 0.30f }, .bit = 0.45f, .drive = 0.35f, .gain = 0.6f, .send = 0.3f },
        { .one = { saw, RND, EXP, 0.40f, 6400, 0.35f, 0.98f, 0.0f, 0.22f }, .bit = 0.5f, .pan = 0.2f, .chokes = true },
        { .one = { saw, RND, EXP, 0.40f, 5400, 0.4f, 1.0f, 0.0f, 0.55f }, .bit = 0.5f, .pan = 0.2f, .chokes = true },
        { .one = { sine, OSC, EXP, 0.70f, 110, 0.45f, 0.75f, 0.0f, 0.48f }, .fold = 0.4f, .pan = -0.3f, .send = 0.5f },
        { .one = { BN, RF, CLAP, 0.75f, 900, 0.0f, 0.5f, 0.2f, 0.52f }, .drive = 0.5f, .pan = -0.2f, .gain = 0.55f } } } },
    { "Pocket Tabla", false, 0.55f, 0.60f, 0.62f, { {
        { .one = { sine, RF, EXP, 0.90f, 82, 0.38f, 0.42f, 0.0f, 0.60f }, .send = 0.25f },
        { .one = { sine, RF, EXP, 0.75f, 392, 0.22f, 0.7f, 0.0f, 0.42f }, .two = { BN, RF, EXP, 0.45f, 1900, 0.0f, 0.5f, 0.0f, 0.14f }, .pan = 0.15f, .send = 0.5f },
        { .one = { BN, RF, EXP, 0.65f, 5200, 0.0f, 0.5f, 0.0f, 0.18f }, .pan = 0.3f },
        { .one = { sine, RF, EXP, 0.65f, 588, 0.12f, 0.6f, 0.0f, 0.46f }, .pan = -0.2f, .send = 0.6f },
        { .one = { sine, RF, EXP, 0.80f, 110, -0.36f, 0.30f, 0.0f, 0.56f }, .pan = -0.3f, .send = 0.35f },
        { .one = { BN, RF, EXP, 0.75f, 1250, 0.2f, 0.7f, 0.0f, 0.24f }, .two = { sine, RF, EXP, 0.4f, 784, 0.0f, 0.5f, 0.0f, 0.20f }, .pan = 0.2f, .send = 0.35f } } } },
    { "Circuit Rain", true, 0.50f, 0.95f, 0.80f, { {
        { .one = { sine, RF, EXP, 0.95f, 52, 0.62f, 0.62f, 0.0f, 0.48f }, .bit = 0.2f },
        { .one = { sine, RND, EXP, 0.60f, 900, 0.62f, 0.95f, 0.0f, 0.44f }, .two = { HN, RF, EXP, 0.50f, 3000, 0.0f, 0.5f, 0.0f, 0.36f }, .send = 0.3f },
        { .one = { sine, RND, EXP, 0.45f, 2600, 0.6f, 0.9f, 0.0f, 0.16f }, .pan = 0.45f, .send = 0.4f },
        { .one = { sine, RF, EXP, 0.50f, 1400, 0.55f, 0.62f, 0.0f, 0.36f }, .pan = -0.45f, .send = 0.5f },
        { .one = { sine, RND, LIN, 0.50f, 520, 0.5f, 0.55f, 0.0f, 0.62f }, .pan = -0.1f, .send = 0.55f, .inSemitones = true },
        { .one = { sine, RF, EXP, 0.55f, 3200, -0.5f, 0.6f, 0.0f, 0.30f }, .pan = 0.1f, .send = 0.7f } } } },
    { "Heavy Water", false, 0.70f, 0.30f, 0.30f, { {
        { .one = { sine, RF, EXP, 1.0f, 36, 0.62f, 0.38f, 0.0f, 0.78f }, .drive = 0.25f },
        { .one = { LN, RF, EXP, 0.80f, 1600, 0.35f, 0.5f, 0.0f, 0.60f }, .two = { sine, RF, EXP, 0.6f, 140, 0.3f, 0.5f, 0.0f, 0.44f }, .send = 0.6f },
        { .one = { BN, RF, EXP, 0.50f, 3800, 0.0f, 0.5f, 0.02f, 0.24f }, .pan = 0.2f, .send = 0.2f, .chokes = true },
        { .one = { BN, OSC, EXP, 0.50f, 3000, 0.4f, 0.4f, 0.1f, 0.62f }, .pan = 0.2f, .send = 0.4f, .chokes = true },
        { .one = { sine, RF, EXP, 0.80f, 98, 0.42f, 0.28f, 0.0f, 0.66f }, .pan = -0.3f, .send = 0.5f },
        { .one = { sine, RF, EXP, 0.60f, 420, 0.6f, 0.55f, 0.0f, 0.34f }, .pan = 0.35f, .send = 0.85f } } } },
    { "Paper Tiger", true, 0.25f, 0.70f, 0.56f, { {
        { .one = { sine, RF, EXP, 0.95f, 62, 0.55f, 0.66f, 0.0f, 0.40f }, .two = { LN, RF, EXP, 0.4f, 900, 0.0f, 0.5f, 0.0f, 0.12f } },
        { .one = { HN, RF, EXP, 0.80f, 2100, 0.0f, 0.5f, 0.0f, 0.34f }, .two = { sine, RF, EXP, 0.6f, 230, 0.3f, 0.7f, 0.0f, 0.24f } },
        { .one = { HN, RF, EXP, 0.50f, 9500, 0.0f, 0.5f, 0.0f, 0.12f }, .pan = 0.3f, .chokes = true },
        { .one = { HN, RF, LIN, 0.45f, 8000, 0.0f, 0.5f, 0.12f, 0.38f }, .pan = 0.3f, .chokes = true },
        { .one = { sine, RF, EXP, 0.70f, 294, 0.25f, 0.6f, 0.0f, 0.34f }, .pan = -0.3f, .send = 0.55f, .inSemitones = true },
        { .one = { BN, RF, CLAP, 0.80f, 1700, 0.0f, 0.5f, 0.05f, 0.38f }, .pan = -0.1f, .send = 0.3f } } } },
    { "Night Factory", false, 0.60f, 0.75f, 0.20f, { {
        { .one = { sine, RF, EXP, 1.0f, 46, 0.78f, 0.48f, 0.0f, 0.60f }, .drive = 0.6f, .gain = 0.6f },
        { .one = { BN, RND, EXP, 0.80f, 1500, 0.5f, 0.95f, 0.0f, 0.48f }, .two = { saw, RF, EXP, 0.35f, 210, 0.3f, 0.6f, 0.0f, 0.28f }, .drive = 0.4f, .gain = 0.55f, .send = 0.45f },
        { .one = { HN, RF, EXP, 0.55f, 7000, 0.0f, 0.5f, 0.0f, 0.20f }, .bit = 0.55f, .pan = 0.2f, .chokes = true },
        { .one = { HN, RF, EXP, 0.55f, 6000, 0.0f, 0.5f, 0.0f, 0.58f }, .bit = 0.55f, .pan = 0.2f, .chokes = true },
        { .one = { saw, OSC, EXP, 0.55f, 73.4f, 0.32f, 0.95f, 0.0f, 0.50f }, .fold = 0.3f, .pan = -0.25f, .send = 0.6f },
        { .one = { sine, OSC, EXP, 0.55f, 700, 0.7f, 0.9f, 0.0f, 0.42f }, .fold = 0.5f, .pan = 0.3f, .send = 0.5f } } } },
    { "Marble Run", true, 0.48f, 0.65f, 0.66f, { {
        { .one = { sine, RF, EXP, 0.90f, 65.4f, 0.45f, 0.6f, 0.0f, 0.46f }, .send = 0.2f, .inSemitones = true },
        { .one = { sine, RF, EXP, 0.65f, 523, 0.2f, 0.8f, 0.0f, 0.36f }, .two = { HN, RF, EXP, 0.35f, 5000, 0.0f, 0.5f, 0.0f, 0.12f }, .pan = 0.2f, .send = 0.5f, .inSemitones = true },
        { .one = { sine, RF, EXP, 0.45f, 2093, 0.0f, 0.5f, 0.0f, 0.22f }, .pan = 0.4f, .send = 0.4f, .inSemitones = true },
        { .one = { sine, RF, EXP, 0.50f, 1318, 0.0f, 0.5f, 0.0f, 0.42f }, .pan = -0.4f, .send = 0.4f, .inSemitones = true },
        { .one = { sine, RF, EXP, 0.65f, 262, 0.0f, 0.5f, 0.0f, 0.50f }, .two = { sine, RF, EXP, 0.35f, 1046, 0.0f, 0.5f, 0.0f, 0.26f }, .pan = -0.2f, .send = 0.45f, .inSemitones = true },
        { .one = { sine, RF, EXP, 0.60f, 784, 0.0f, 0.5f, 0.0f, 0.34f }, .pan = 0.3f, .send = 0.55f, .inSemitones = true } } } },
    { "Bad Wiring", false, 0.30f, 0.90f, 0.45f, { {
        { .one = { sine, RF, EXP, 0.95f, 50, 0.85f, 0.55f, 0.0f, 0.52f }, .bit = 0.72f, .gain = 0.6f },
        { .one = { saw, RND, EXP, 0.60f, 700, 0.7f, 1.0f, 0.0f, 0.42f }, .two = { HN, RF, EXP, 0.6f, 1800, 0.0f, 0.5f, 0.0f, 0.40f }, .bit = 0.62f, .gain = 0.62f },
        { .one = { saw, OSC, EXP, 0.35f, 3500, 0.6f, 1.0f, 0.0f, 0.16f }, .bit = 0.6f, .pan = 0.3f },
        { .one = { sine, RF, LIN, 0.45f, 5500, 0.7f, 0.5f, 0.0f, 0.42f }, .bit = 0.6f, .pan = -0.3f },
        { .one = { sine, OSC, EXP, 0.60f, 180, 0.62f, 0.86f, 0.0f, 0.52f }, .bit = 0.5f, .fold = 0.35f, .pan = -0.2f, .send = 0.3f },
        { .one = { saw, RF, EXP, 0.50f, 1600, -0.8f, 0.4f, 0.0f, 0.40f }, .bit = 0.55f, .pan = 0.2f, .send = 0.3f } } } },
    { "Long Corridor", false, 0.66f, 0.45f, 0.08f, { {
        { .one = { sine, RF, EXP, 0.95f, 50, 0.6f, 0.52f, 0.0f, 0.58f }, .send = 0.15f },
        { .one = { HN, RF, EXP, 0.70f, 1700, 0.0f, 0.5f, 0.0f, 0.40f }, .two = { sine, RF, EXP, 0.55f, 200, 0.3f, 0.6f, 0.0f, 0.32f }, .send = 0.60f },
        { .one = { HN, RF, EXP, 0.50f, 8800, 0.0f, 0.5f, 0.0f, 0.18f }, .pan = 0.25f, .send = 0.25f },
        { .one = { BN, RF, EXP, 0.60f, 2400, 0.0f, 0.5f, 0.0f, 0.24f }, .pan = -0.25f, .send = 0.7f },
        { .one = { sine, RF, EXP, 0.65f, 440, 0.1f, 0.5f, 0.0f, 0.38f }, .pan = -0.35f, .send = 0.7f, .inSemitones = true },
        { .one = { BN, RF, CLAP, 0.70f, 1400, 0.0f, 0.5f, 0.1f, 0.42f }, .pan = 0.2f, .send = 0.65f } } } },
    { "Wooden Spoons", true, 0.18f, 0.50f, 0.60f, { {
        { .one = { sine, RF, EXP, 0.90f, 70, 0.5f, 0.62f, 0.0f, 0.44f } },
        { .one = { sine, RF, EXP, 0.75f, 820, 0.25f, 0.85f, 0.0f, 0.24f }, .two = { BN, RF, EXP, 0.6f, 2400, 0.0f, 0.5f, 0.0f, 0.12f }, .send = 0.5f },
        { .one = { BN, RF, EXP, 0.60f, 6000, 0.0f, 0.5f, 0.0f, 0.10f }, .pan = 0.3f },
        { .one = { sine, RF, EXP, 0.65f, 1240, 0.2f, 0.85f, 0.0f, 0.22f }, .pan = -0.3f, .send = 0.5f },
        { .one = { sine, RF, EXP, 0.80f, 330, 0.3f, 0.75f, 0.0f, 0.34f }, .pan = -0.15f, .send = 0.4f },
        { .one = { BN, RND, EXP, 0.60f, 3200, 0.25f, 0.8f, 0.05f, 0.34f }, .pan = 0.15f, .send = 0.3f } } } },
    { "Deep Six", false, 0.45f, 0.25f, 0.42f, { {
        { .one = { sine, RF, EXP, 1.0f, 41.2f, 0.58f, 0.44f, 0.0f, 0.74f }, .two = { BN, RF, EXP, 0.4f, 2200, 0.0f, 0.5f, 0.0f, 0.06f }, .drive = 0.1f },
        { .one = { HN, RF, EXP, 0.55f, 1200, 0.0f, 0.5f, 0.0f, 0.46f }, .two = { sine, RF, EXP, 0.7f, 165, 0.25f, 0.6f, 0.0f, 0.38f }, .send = 0.3f },
        { .one = { HN, RF, EXP, 0.45f, 7800, 0.0f, 0.5f, 0.0f, 0.22f }, .pan = 0.2f, .chokes = true },
        { .one = { HN, RF, EXP, 0.45f, 6900, 0.0f, 0.5f, 0.0f, 0.56f }, .pan = 0.2f, .chokes = true },
        { .one = { saw, RF, EXP, 0.75f, 41.2f, 0.0f, 0.5f, 0.0f, 0.62f }, .two = { sine, RF, EXP, 0.6f, 82.4f, 0.0f, 0.5f, 0.0f, 0.62f }, .fold = 0.12f, .inSemitones = true },
        { .one = { BN, RF, CLAP, 0.75f, 1100, 0.0f, 0.5f, 0.1f, 0.52f }, .pan = -0.2f, .send = 0.4f } } } },
    { "Tin Angels", true, 0.80f, 0.90f, 0.78f, { {
        { .one = { sine, RF, EXP, 0.90f, 55, 0.6f, 0.55f, 0.0f, 0.52f }, .send = 0.1f },
        { .one = { HN, RF, EXP, 0.60f, 3800, 0.0f, 0.5f, 0.0f, 0.34f }, .two = { sine, OSC, EXP, 0.4f, 440, 0.4f, 0.96f, 0.0f, 0.34f }, .send = 0.4f },
        { .one = { sine, OSC, EXP, 0.40f, 6200, 0.35f, 1.0f, 0.0f, 0.24f }, .pan = 0.3f, .send = 0.2f, .chokes = true },
        { .one = { sine, OSC, EXP, 0.40f, 5100, 0.4f, 0.98f, 0.0f, 0.62f }, .pan = 0.3f, .send = 0.2f, .chokes = true },
        { .one = { sine, OSC, EXP, 0.55f, 880, 0.3f, 0.97f, 0.0f, 0.56f }, .pan = -0.35f, .send = 0.5f, .inSemitones = true },
        { .one = { sine, OSC, EXP, 0.50f, 587, 0.35f, 0.94f, 0.0f, 0.62f }, .pan = 0.1f, .send = 0.5f, .inSemitones = true } } } },
    { "Slow Machines", false, 0.52f, 0.50f, 0.34f, { {
        { .one = { sine, RF, LIN, 0.95f, 45, 0.6f, 0.42f, 0.0f, 0.62f }, .fold = 0.15f },
        { .one = { LN, RF, LIN, 0.75f, 5200, 0.0f, 0.5f, 0.0f, 0.44f }, .two = { sine, RF, LIN, 0.5f, 175, 0.2f, 0.5f, 0.0f, 0.36f }, .send = 0.35f },
        { .one = { HN, OSC, LIN, 0.45f, 6500, 0.2f, 0.7f, 0.05f, 0.24f }, .pan = 0.3f },
        { .one = { LN, OSC, LIN, 0.55f, 900, 0.5f, 0.45f, 0.45f, 0.60f }, .pan = -0.3f, .send = 0.5f },
        { .one = { sine, OSC, LIN, 0.65f, 130.8f, 0.25f, 0.5f, 0.1f, 0.62f }, .fold = 0.3f, .pan = -0.15f, .send = 0.45f, .inSemitones = true },
        { .one = { BN, RND, LIN, 0.60f, 1900, 0.5f, 0.6f, 0.1f, 0.50f }, .pan = 0.2f, .send = 0.4f } } } },
    { "Clean Slate", false, 0.40f, 0.60f, 0.50f, { {
        { .one = { sine, RF, EXP, 0.9f, 55, 0.6f, 0.5f, 0.0f, 0.55f } },
        { .one = { sine, RF, EXP, 0.8f, 110, 0.0f, 0.5f, 0.0f, 0.50f } },
        { .one = { sine, RF, EXP, 0.8f, 220, 0.0f, 0.5f, 0.0f, 0.50f } },
        { .one = { sine, RF, EXP, 0.7f, 440, 0.0f, 0.5f, 0.0f, 0.45f } },
        { .one = { HN, RF, EXP, 0.6f, 1500, 0.0f, 0.5f, 0.0f, 0.45f } },
        { .one = { HN, RF, EXP, 0.6f, 6000, 0.0f, 0.5f, 0.0f, 0.30f } } } } },
} };
} // namespace

const Kit& ownKit (int index)
{
    static const auto kits = [] { std::array<Kit, numKits> all; for (size_t i = 0; i < all.size(); ++i) all[i] = kitOf (specs[i]); return all; }();
    return kits[(size_t) std::clamp (index, 0, numKits - 1)];
}
const char* ownKitName (int index) { return specs[(size_t) std::clamp (index, 0, numKits - 1)].name; }
} // namespace omega::volcadrum
