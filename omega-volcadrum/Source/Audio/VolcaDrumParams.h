#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace omega::volcadrum
{
inline constexpr int numParts = 6, layersPerPart = 2, numLayers = numParts * layersPerPart, numSequences = 16, numKits = 16, numKeys = 16, stepCount = 64;

// A layer's number: the first layers of all parts, then the second ones.
constexpr int layerOf (int part, int which) noexcept { return part + numParts * which; }

// What a layer is made of. Its choice of sound is one number for the three together, as the original's SELECT knob goes through them.
enum Source { sine, saw, highNoise, lowNoise, bandNoise, numSources };
enum Modulator { riseFall, oscillate, randomly, numModulators };
enum Shape { linear, exponential, peaks, numShapes };
inline constexpr int numSounds = (int) numSources * (int) numModulators * (int) numShapes;
inline constexpr const char* sourceNames[numSources] = { "Sine", "Saw", "High Noise", "Low Noise", "Band Noise" };
inline constexpr const char* modulatorNames[numModulators] = { "Rise-Fall", "Oscillate", "Random" };
inline constexpr const char* shapeNames[numShapes] = { "Linear", "Exponential", "Multi-Peak" };
constexpr int soundOf (int source, int modulator, int shape) noexcept { return source + numSources * (modulator + numModulators * shape); }
constexpr int sourceOf (int sound) noexcept { return sound % numSources; }
constexpr int modulatorOf (int sound) noexcept { return sound / numSources % numModulators; }
constexpr int shapeOf (int sound) noexcept { return sound / ((int) numSources * (int) numModulators); }

// The knobs the sequence remembers. Each layer has the first five and each part the sixth; the resonator, which is a voice of
// the sequencer of its own, has the three after this. The last three are not knobs: what is written on a step.
enum MotionKnob { pitch, amount, rate, attack, release, send, chance, slices, stress, numMotionKnobs, numLayerKnobs = send };
enum WaveKnob { waveDecay, waveBody, waveTune, numWaveKnobs };
inline constexpr int waveVoice = numLayers, numVoices = numLayers + 1;

struct Named { const char *id, *name; float initially; }; // each goes from 0 to 1
inline constexpr Named layerKnobs[numLayerKnobs] = { { "Pitch", "Pitch", 0.2f }, { "Amount", "Mod Amount", 0.5f }, { "Rate", "Mod Rate", 0.5f }, { "Attack", "EG Attack", 0.0f }, { "Release", "EG Release", 0.4f } };
inline constexpr Named waveKnobs[numWaveKnobs] = { { "waveDecay", "Wave Guide Decay", 0.4f }, { "waveBody", "Wave Guide Body", 0.6f }, { "waveTune", "Wave Guide Tune", 0.5f } };

// A part's knobs that stay as they are set.
enum PartKnob { firstLevel, secondLevel, bit, fold, drive, pan, gain, numPartKnobs };
inline constexpr Named partKnobs[numPartKnobs] = { { "l1Level", "Layer 1 Level", 0.8f }, { "l2Level", "Layer 2 Level", 0.0f }, { "Bit", "Bit Reduction", 0.0f }, { "Fold", "Wave Folder", 0.0f },
                                                   { "Drive", "Overdrive", 0.0f }, { "Pan", "Pan", 0.5f }, { "Gain", "Pre-Mix Gain", 0.7f } };

// A kit: everything about the sound, as one row of numbers. Each part has its two layers (the choice of sound and the five
// knobs), its own knobs, SEND, whether its pitch keeps to semitones and whether it chokes; the resonator's come last.
using LayerValues = std::array<float, numLayerKnobs>;
inline constexpr int layerSize = 1 + numLayerKnobs, sendPlace = 2 * layerSize + numPartKnobs, partSize = sendPlace + 3, kitSize = numParts * partSize + numWaveKnobs + 1;
using Kit = std::array<float, (std::size_t) kitSize>;
constexpr int layerPlace (int layer) noexcept { return layer % numParts * partSize + layer / numParts * layerSize; } // its sound; the knobs follow
constexpr int partPlace (int part, int knob) noexcept { return part * partSize + 2 * layerSize + knob; }
constexpr int semitonesPlace (int part) noexcept { return part * partSize + sendPlace + 1; }
constexpr int chokePlace (int part) noexcept { return part * partSize + sendPlace + 2; }
constexpr int wavePlace (int knob) noexcept { return numParts * partSize + knob; }
inline constexpr int modelPlace = kitSize - 1; // 0: tube, 1: string

// What the knobs' travel means.
inline constexpr float lowestHertz = 20.6017f, semitonesOfPitch = 108.0f, semitonesOfAmount = 72.0f;
inline float semitoneOf (float knob) noexcept { return semitonesOfPitch * knob; }                 // above the lowest
inline float hertzOf (float semitone) noexcept { return lowestHertz * std::exp2 (semitone / 12.0f); }
inline float bendOf (float knob) noexcept { const float b = 2.0f * knob - 1.0f; return semitonesOfAmount * b * std::fabs (b); } // semitones, either way
inline float attackSeconds (float knob) noexcept { return 0.0007f * std::pow (3000.0f, knob); }   // to 2 s
inline float releaseSeconds (float knob) noexcept { return 0.006f * std::pow (800.0f, knob); }    // to 5 s
inline float fallSeconds (float knob) noexcept { return 1.5f * std::pow (0.0025f, knob); }        // of a pitch that rises or falls: quicker clockwise
inline float modulatorHertz (float knob) noexcept { return 0.2f * std::pow (2500.0f, knob); }     // to 500
inline float ringSeconds (float knob) noexcept { return 0.04f * std::pow (300.0f, knob); }        // the resonator's, to a thousandth: to 12 s
inline float dampHertz (float knob) noexcept { return 300.0f * std::pow (60.0f, knob); }
inline float tuneHertz (float knob) noexcept { return 5.0f * std::pow (400.0f, knob); }           // so low at first that it is an echo; to 2 kHz

// What is written on a step.
inline constexpr int fewestSlices = 2, mostSlices = 16;
inline int slicesOf (float share) noexcept { return fewestSlices + (int) std::lround (share * (float) (mostSlices - fewestSlices)); }
inline constexpr float slicesAtFirst = 2.0f / 14.0f, stressAtFirst = 0.7f;
} // namespace omega::volcadrum
