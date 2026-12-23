#pragma once

#include <algorithm>
#include <cassert>
#include <string>
#include <utility>
#include <vector>

namespace omega
{
// What a jack carries; used only for editor colours, never to restrict a patch.
enum class JackKind { audio, cv, gate, clock };

struct JackDef
{
    std::string id;     // stable identifier, saved with the project
    std::string label;  // panel text
    JackKind kind = JackKind::cv;
    bool hidden = false; // an internal source with no panel jack (a normalling source); outputs only, listed last
};

// A product's patch bay: a fixed list of output and input jacks, one cable choice per input.
// Every jack carries one float per sample, in volts. An input reads whatever its cable says,
// or its normalled source while no cable is in it. Nothing here allocates after construction.
//
// Sources are numbered in one space: 0 is a 0 V rail, 1 is a +5 V rail, then the product's
// outputs. A cable choice is 0 for "normalled", otherwise source + 1, so the same list of
// choices serves every input and maps straight onto an APVTS choice parameter.
//
// Each input also has an external source: a value written from outside the product (in Omega
// Rack, another instrument's output). While an input's external source is on it wins over the
// input's cable and its normal, and the input counts as cabled. The patch bay does not know who
// writes it.
class PatchBay
{
public:
    static constexpr int groundSource = 0;
    static constexpr int fiveVoltSource = 1;
    static constexpr int firstOutputSource = 2;
    static constexpr float fiveVolts = 5.0f;

    PatchBay (std::vector<JackDef> outputJacks, std::vector<JackDef> inputJacks)
        : outputs (std::move (outputJacks)), inputs (std::move (inputJacks))
    {
        // Cable choices count outputs in order, so the ones with no jack must come last.
        [[maybe_unused]] bool seenHidden = false;
        for (const auto& o : outputs)
        {
            assert (! seenHidden || o.hidden);
            seenHidden = seenHidden || o.hidden;
        }

        const auto numIn = inputs.size();
        numSources = firstOutputSource + (int) outputs.size();
        values.assign ((size_t) numSources + numIn, 0.0f); // the external sources follow the outputs
        values[fiveVoltSource] = fiveVolts;
        cables.assign (numIn, 0);
        external.assign (numIn, 0);
        sourceOf.assign (numIn, groundSource);
        normalSource.assign (numIn, groundSource);
        normalInput.assign (numIn, -1);
        resolve();
    }

    int numInputs() const noexcept { return (int) inputs.size(); }
    int numOutputs() const noexcept { return (int) outputs.size(); }
    const JackDef& input (int i) const { return inputs[(size_t) i]; }
    const JackDef& output (int o) const { return outputs[(size_t) o]; }

    // Position of a jack in its list, found by id; -1 if there is none. Setup only.
    int findInput (const std::string& id) const { return find (inputs, id); }
    int findOutput (const std::string& id) const { return find (outputs, id); }

    static constexpr int sourceOfOutput (int output) noexcept { return firstOutputSource + output; }

    // --- Setup (before audio runs) ---

    // An uncabled input reads this source; the default is the 0 V rail.
    void setNormalSource (int input, int source)
    {
        normalSource[(size_t) input] = source;
        normalInput[(size_t) input] = -1;
        resolve();
    }

    // An uncabled input reads whatever another input is reading (CLOCK 2 follows CLOCK 1).
    void setNormalFromInput (int input, int otherInput)
    {
        normalInput[(size_t) input] = otherInput;
        resolve();
    }

    // The list of choices every cable parameter offers, in choice order (hidden sources are not offered).
    std::vector<std::string> cableChoiceNames() const
    {
        std::vector<std::string> names { "Normalled", "0 V", "+5 V" };
        for (const auto& o : outputs)
            if (! o.hidden)
                names.push_back (o.label);
        return names;
    }

    // --- Block rate ---

    // Set one input's cable choice. Anything out of range reads the 0 V rail.
    void setCable (int input, int choice) noexcept
    {
        auto& c = cables[(size_t) input];
        if (c != choice)
        {
            c = choice;
            dirty = true;
        }
    }

    // Rebuild the lookup table after cables changed; call once per block, it is cheap.
    void resolveIfChanged() noexcept { if (dirty) resolve(); }

    // Turn an input's external source on or off (a cable from outside the product plugged in or pulled).
    void setExternal (int input, bool on) noexcept
    {
        auto& e = external[(size_t) input];
        if (e != (on ? 1 : 0))
        {
            e = on ? 1 : 0;
            dirty = true;
        }
    }

    bool isExternal (int input) const noexcept { return external[(size_t) input] != 0; }

    // A cable is in the jack: one of the product's own, or one from outside.
    bool isCabled (int input) const noexcept { return cables[(size_t) input] != 0 || external[(size_t) input] != 0; }

    // --- Sample rate ---

    void write (int output, float volts) noexcept { values[(size_t) (firstOutputSource + output)] = volts; }
    float read (int input) const noexcept { return values[(size_t) sourceOf[(size_t) input]]; }
    // The value an input's external source carries this sample; read only while that source is on.
    void writeExternal (int input, float volts) noexcept { values[(size_t) (numSources + input)] = volts; }
    float readOutput (int output) const noexcept { return values[(size_t) (firstOutputSource + output)]; }

    // Silence every output and external source (not the rails), for prepareToPlay and transport resets.
    void clear() noexcept { std::fill (values.begin() + firstOutputSource, values.end(), 0.0f); }

private:
    static int find (const std::vector<JackDef>& list, const std::string& id)
    {
        for (size_t i = 0; i < list.size(); ++i)
            if (list[i].id == id)
                return (int) i;
        return -1;
    }

    // The source an input reads: its cable, else its normal. A chain of "reads what that one
    // reads" is followed, and a loop in the chain falls back to the 0 V rail.
    int resolveInput (int input, int depth) const noexcept
    {
        const auto i = (size_t) input;
        if (external[i] != 0)
            return numSources + input;

        const int choice = cables[i];
        if (choice != 0)
            return (choice >= 1 && choice - 1 < numSources) ? choice - 1 : groundSource;

        if (normalInput[i] >= 0)
            return depth < (int) inputs.size() ? resolveInput (normalInput[i], depth + 1) : groundSource;

        return normalSource[i];
    }

    void resolve() noexcept
    {
        for (int i = 0; i < (int) inputs.size(); ++i)
            sourceOf[(size_t) i] = resolveInput (i, 0);
        dirty = false;
    }

    std::vector<JackDef> outputs, inputs;
    std::vector<float> values;     // current value of every source, then each input's external source;
                                   // an unwritten output keeps last sample's
    int numSources = firstOutputSource; // rails + outputs: where the external sources start
    std::vector<int> cables;       // per input: 0 normalled, else source + 1
    std::vector<char> external;    // per input: 1 while its external source is on
    std::vector<int> sourceOf;     // per input: the resolved source
    std::vector<int> normalSource; // per input: source read while uncabled
    std::vector<int> normalInput;  // per input: other input read while uncabled, or -1
    bool dirty = false;
};
} // namespace omega
