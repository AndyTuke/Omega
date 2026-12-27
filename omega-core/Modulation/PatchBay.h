#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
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

// A product's patch bay: a fixed list of output and input jacks. Every jack carries one float per
// sample, in volts. Up to leadsPerInput cables stack in an input, and their signals add; with none in
// it the input reads its normalled source. Nothing here allocates after construction.
//
// Cables are numbered as leads: lead i is input i's first cable, lead i + numInputs() its second, and
// so on. The places in an input fill in any order. The same output twice in one input counts once, as
// it would on a real stack of plugs.
//
// Sources are numbered in one space: 0 is a 0 V rail, 1 is a +5 V rail, then the product's
// outputs. A cable choice is 0 for "normalled", otherwise source + 1, so the same list of
// choices serves every input and maps straight onto an APVTS choice parameter.
//
// Each input also has an external source: a value written from outside the product (in Omega
// Rack, the sum of the other instruments' outputs patched to it). While it is on it adds to the
// input's own cables, and the input counts as cabled. The patch bay does not know who writes it.
class PatchBay
{
public:
    static constexpr int groundSource = 0;
    static constexpr int fiveVoltSource = 1;
    static constexpr int firstOutputSource = 2;
    static constexpr float fiveVolts = 5.0f;
    static constexpr int leadsPerInput = 4;
    // Stacked signals are held within these: as they are up to the first, then easing towards the
    // second (a modular's supply rail), which no sum ever passes.
    static constexpr float sumBends = 10.0f, sumLimit = 12.0f;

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
        cables.assign (numIn * leadsPerInput, 0);
        external.assign (numIn, 0);
        readings.assign (numIn, {});
        normalSource.assign (numIn, groundSource);
        normalInput.assign (numIn, -1);
        resolve();
    }

    int numInputs() const noexcept { return (int) inputs.size(); }
    int numLeads() const noexcept { return (int) cables.size(); }
    int numOutputs() const noexcept { return (int) outputs.size(); }
    const JackDef& input (int i) const { return inputs[(size_t) i]; }
    const JackDef& output (int o) const { return outputs[(size_t) o]; }

    // Position of a jack in its list, found by id; -1 if there is none. Setup only.
    int findInput (const std::string& id) const { return find (inputs, id); }
    int findOutput (const std::string& id) const { return find (outputs, id); }

    // A lead's saved name: its input's id, with ".2" to ".4" for the later places (no jack id has a dot).
    std::string leadId (int lead) const
    {
        const int place = lead / numInputs();
        const auto& id = inputs[(size_t) (lead % numInputs())].id;
        return place == 0 ? id : id + "." + std::to_string (place + 1);
    }
    int findLead (const std::string& leadName) const
    {
        const auto dot = leadName.find ('.');
        const int in = findInput (leadName.substr (0, dot));
        if (in < 0 || dot == std::string::npos)
            return in;
        const auto place = leadName.substr (dot + 1);
        const bool known = place.size() == 1 && place[0] >= '2' && place[0] < '1' + leadsPerInput;
        return known ? in + (place[0] - '1') * numInputs() : -1;
    }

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

    // Set one lead's cable choice. Anything out of range reads the 0 V rail.
    void setCable (int lead, int choice) noexcept
    {
        auto& c = cables[(size_t) lead];
        if (c != choice)
        {
            c = choice;
            dirty = true;
        }
    }

    // Rebuild the lookup table after cables changed; call once per block, it is cheap.
    void resolveIfChanged() noexcept { if (dirty) resolve(); }

    // How many cables from outside the product are in an input (none turns its external source off).
    void setExternal (int input, int numCables) noexcept
    {
        auto& e = external[(size_t) input];
        if (e != numCables)
        {
            e = numCables;
            dirty = true;
        }
    }

    int externalCables (int input) const noexcept { return external[(size_t) input]; }
    bool isExternal (int input) const noexcept { return external[(size_t) input] != 0; }

    // A cable is in the jack: one of the product's own, or one from outside.
    bool isCabled (int input) const noexcept
    {
        for (size_t lead = (size_t) input; lead < cables.size(); lead += inputs.size())
            if (cables[lead] != 0)
                return true;
        return external[(size_t) input] != 0;
    }

    // --- Sample rate ---

    void write (int output, float volts) noexcept { values[(size_t) (firstOutputSource + output)] = volts; }
    // True with a cable of this product's own from that source in the input.
    bool isSource (int input, int source) const noexcept
    {
        for (int lead = input; lead < numLeads(); lead += numInputs())
            if (cables[(size_t) lead] == source + 1)
                return true;
        return false;
    }
    float read (int input) const noexcept
    {
        const auto& r = readings[(size_t) input];
        if (! r.stacked)
            return values[(size_t) r.sources[0]];
        float sum = 0.0f;
        for (int k = 0; k < r.count; ++k)
            sum += values[(size_t) r.sources[(size_t) k]];
        return heldInRange (sum);
    }
    // The value an input's external source carries this sample; read only while that source is on.
    void writeExternal (int input, float volts) noexcept { values[(size_t) (numSources + input)] = volts; }
    void addExternal (int input, float volts) noexcept { values[(size_t) (numSources + input)] += volts; }
    float readOutput (int output) const noexcept { return values[(size_t) (firstOutputSource + output)]; }

    static float heldInRange (float sum) noexcept
    {
        const float size = std::abs (sum);
        if (size <= sumBends)
            return sum;
        if (! (size < 1.0e6f))
            return 0.0f; // a runaway or broken signal: silence, not full scale
        constexpr float room = sumLimit - sumBends;
        const float over = (size - sumBends) / room;
        return std::copysign (sumBends + room * over / (1.0f + over), sum);
    }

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

    // What an input reads: one source, or several to add.
    struct Reading
    {
        std::array<int, leadsPerInput + 1> sources {}; // the external source and every lead
        int count = 1;
        bool stacked = false; // more than one cable, so the sum is held in range
    };

    // An input's cables, else its normal. A chain of "reads what that one reads" is followed, and a
    // loop in the chain falls back to the 0 V rail.
    Reading resolveInput (int input) const noexcept
    {
        Reading r;
        for (int depth = 0; depth <= (int) inputs.size(); ++depth)
        {
            const auto i = (size_t) input;
            if (isCabled (input))
            {
                r.count = 0;
                if (external[i] != 0)
                    r.sources[(size_t) r.count++] = numSources + input;
                for (size_t lead = i; lead < cables.size(); lead += inputs.size())
                {
                    const int choice = cables[lead];
                    if (choice == 0)
                        continue;
                    const int source = choice >= 1 && choice - 1 < numSources ? choice - 1 : groundSource;
                    if (std::find (r.sources.begin(), r.sources.begin() + r.count, source) == r.sources.begin() + r.count)
                        r.sources[(size_t) r.count++] = source;
                }
                r.stacked = r.count > 1 || external[i] > 1;
                return r;
            }
            if (normalInput[i] < 0)
            {
                r.sources[0] = normalSource[i];
                return r;
            }
            input = normalInput[i];
        }
        r.sources[0] = groundSource;
        return r;
    }

    void resolve() noexcept
    {
        for (int i = 0; i < (int) inputs.size(); ++i)
            readings[(size_t) i] = resolveInput (i);
        dirty = false;
    }

    std::vector<JackDef> outputs, inputs;
    std::vector<float> values;     // current value of every source, then each input's external source;
                                   // an unwritten output keeps last sample's
    int numSources = firstOutputSource; // rails + outputs: where the external sources start
    std::vector<int> cables;       // per lead: 0 for none, else source + 1
    std::vector<int> external;     // per input: how many cables from outside
    std::vector<Reading> readings; // per input: what its cables or normal come to
    std::vector<int> normalSource; // per input: source read while uncabled
    std::vector<int> normalInput;  // per input: other input read while uncabled, or -1
    bool dirty = false;
};
} // namespace omega
