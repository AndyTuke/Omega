#include "Persistence/Sq64State.h"

#include <Persistence/CellText.h>

namespace omega::sq64
{
namespace
{
const juce::Identifier patternType { "PATTERN" }, lineId { "line" }, placeId { "slot" }, setId { "set" }, stepsId { "steps" }, nameId { "name" }, version { "version" },
                       chosenId { "chosen" }, chainsId { "chains" }, chainedId { "chained" }, globalsId { "globals" }, launchId { "launch" };

juce::String hex (std::uint64_t w) { return juce::String::toHexString ((juce::int64) w); }
std::uint64_t fromHex (const juce::String& s) { return (std::uint64_t) s.getHexValue64(); }
// Eight letters, whatever was read.
std::uint64_t checkedName (std::uint64_t name)
{
    std::uint64_t checked = 0;
    for (int i = 0; i < Name::size; ++i)
        if ((name >> (8 * i) & 0xff) != 0)
            checked = Name::with (checked, i, Name::letter (name, i));
    return checked;
}
} // namespace

struct Chains { Content& c; };
struct Places { Content& c; };
struct Panel { Project& p; };

// Groups of small numbers, each saved as one line of text in this order.
template <typename F> void eachOf (Pattern& p, F&& f)
{
    f (p.length, 1, maxSteps); f (p.division, 0, numDivisions - 1); f (p.order, 0, (int) Order::count - 1); f (p.isReversed, 0, 1); f (p.isFree, 0, 1); f (p.swing, 0, 75);
    f (p.fill, 0, 100); f (p.slide, 0, (int) Shape::count - 1); f (p.voicing, 0, (int) Voicing::count - 1); f (p.arpRate, 1, 4); f (p.scale, 0, numScales - 1); f (p.root, 0, 11);
    f (p.modShape, 0, (int) ModShape::count - 1); f (p.modGoes, 0, 128);
    for (auto& o : p.odds)
        f (o, 0, 9);
}
template <typename F> void eachOf (Places& p, F&& f)
{
    for (auto& c : p.c.chosen)
        f (c, 0, numPatterns - 1);
}
template <typename F> void eachOf (Chains& p, F&& f)
{
    for (auto& c : p.c.isChained)
        f (c, 0, 1);
    for (auto& chain : p.c.chains)
        for (auto& c : chain)
            f (c, 0, numPatterns);
}
template <typename F> void eachOf (Globals& g, F&& f)
{
    for (auto& m : g.melody)
    {
        f (m.gateFalls, 0, 1); f (m.gateIsTen, 0, 1); f (m.pitchMode, 0, (int) PitchMode::count - 1); f (m.zeroNote, 0, 127); f (m.modVolts, 0, 100);
        f (m.pitchBias, -100, 100); f (m.modBias, -100, 100); f (m.receives, 0, 15); f (m.sends, 0, 15);
    }
    for (auto& d : g.drums)
    {
        f (d.gateFalls, 0, 1); f (d.receives, 0, 15); f (d.sends, 0, 15); f (d.note, 0, 127); f (d.hears, 0, 128);
    }
    f (g.drumGateIsTen, 0, 1); f (g.syncIn, 1, (int) syncRates.size() - 1); f (g.syncInFalls, 0, 1); f (g.syncOut, 0, (int) syncRates.size() - 1); f (g.syncOutFalls, 0, 1);
    f (g.programFrom, 0, 17); f (g.sendsProgram, 0, 16); f (g.showsValues, 0, 1); f (g.keyboard, 0, (int) Keyboard::count - 1); f (g.keysDo, 0, (int) KeysDo::count - 1);
    f (g.drumPads, 0, (int) DrumPads::count - 1); f (g.recordTo, 0, (int) recordTo.size() - 1); f (g.controlChannel, 0, 15); f (g.controlMap, 0, 15);
}
template <typename F> void eachOf (Panel& p, F&& f)
{
    f (p.p.launch, 0, launchAt::count - 1); f (p.p.slotLaunch, 0, launchAt::count - 1);
}

juce::ValueTree treeOf (const Content& content)
{
    auto& c = const_cast<Content&> (content); // the groups are only read here
    juce::ValueTree tree (projectTree);
    tree.setProperty (version, 1, nullptr).setProperty (nameId, hex (c.name), nullptr).setProperty (chosenId, textOf (Places { c }), nullptr).setProperty (chainsId, textOf (Chains { c }), nullptr);
    for (int line = 0; line < numLines; ++line)
        for (int slot = 0; slot < numPatterns; ++slot)
        {
            const auto& p = c.patterns[(size_t) line][(size_t) slot];
            if (p.isPlain())
                continue;
            juce::String text;
            for (int i = 0; i < maxSteps; ++i)
                if (const auto& s = p.steps[(size_t) i]; ! s.isPlain())
                    text << i << ':' << hex (s.notes) << ':' << hex (s.sound) << ' ';
            juce::ValueTree child (patternType);
            child.setProperty (lineId, line, nullptr).setProperty (placeId, slot, nullptr).setProperty (setId, textOf (p), nullptr).setProperty (stepsId, text.trimEnd(), nullptr);
            if (p.name != 0)
                child.setProperty (nameId, hex (p.name), nullptr);
            tree.appendChild (child, nullptr);
        }
    return tree;
}

std::uint64_t nameIn (const juce::ValueTree& tree) { return checkedName (fromHex (tree[nameId].toString())); }

std::unique_ptr<Content> contentFrom (const juce::ValueTree& tree)
{
    auto c = std::make_unique<Content>();
    c->name = nameIn (tree);
    Places places { *c };
    Chains chains { *c };
    readInto (places, tree[chosenId].toString());
    readInto (chains, tree[chainsId].toString());
    for (const auto child : tree)
    {
        const int line = child[lineId], slot = child.getProperty (placeId, -1);
        if (! child.hasType (patternType) || ! juce::isPositiveAndBelow (line, numLines) || ! juce::isPositiveAndBelow (slot, numPatterns))
            continue;
        auto& p = c->patterns[(size_t) line][(size_t) slot];
        readInto (p, child[setId].toString());
        if (p.swing != 0 && p.swing < 25)
            p.swing = 25;
        p.name = checkedName (fromHex (child[nameId].toString()));
        for (const auto& word : juce::StringArray::fromTokens (child[stepsId].toString(), " ", ""))
        {
            const auto parts = juce::StringArray::fromTokens (word, ":", "");
            const int at = parts[0].getIntValue();
            if (parts.size() < 3 || ! juce::isPositiveAndBelow (at, maxSteps))
                continue;
            p.steps[(size_t) at].notes = NoteSet::checked (fromHex (parts[1]));
            p.steps[(size_t) at].sound = Sound::from (fromHex (parts[2])).packed();
        }
    }
    return c;
}

void writeGlobals (juce::ValueTree& tree, const Project& project)
{
    tree.setProperty (globalsId, textOf (project.globals), nullptr).setProperty (launchId, textOf (Panel { const_cast<Project&> (project) }), nullptr);
}

void readGlobals (const juce::ValueTree& tree, Project& project)
{
    readInto (project.globals, tree[globalsId].toString());
    Panel panel { project };
    readInto (panel, tree[launchId].toString());
}
} // namespace omega::sq64
