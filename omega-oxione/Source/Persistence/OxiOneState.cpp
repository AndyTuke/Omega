#include "Persistence/OxiOneState.h"
#include "Persistence/OxiOneMidiFile.h"
#include "Sequencer/OxiOneArps.h"
#include "Sequencer/OxiOneMatrix.h"
#include "Sequencer/OxiOneMod.h"

#include <Persistence/CellText.h>

namespace omega::oxione
{
namespace
{
const juce::Identifier treeType { "GRID" }, shelfType { shelfName }, patternType { "PATTERN" }, lineType { "LINE" }, version { "version" }, sequencer { "seq" }, place { "slot" }, stepsText { "steps" },
                       modeId { "mode" }, scaleId { "scale" }, rootId { "root" }, swingId { "swing" }, voicesId { "voices" }, rowId { "row" }, initId { "init" }, endId { "end" },
                       directionId { "dir" }, divisionId { "div" }, noteId { "note" }, channelId { "ch" }, mutedId { "muted" }, slotsId { "slots" }, nudgesId { "nudges" },
                       cvsId { "cvs" }, gatesId { "gates" }, launchId { "launch" }, clockInId { "clockIn" }, clockOutId { "clockOut" }, looseId { "loose" }, wanderId { "wander" }, sparedId { "spared" }, bassId { "bass" }, bassChannelId { "bassCh" }, chordsId { "chords" },
                       gridArpId { "stepArp" }, keyArpId { "keyArp" }, drumsId { "drums" }, tuneId { "tune" }, trackType { "TRACK" }, setId { "set" }, lanesId { "lanes" }, leaderId { "leader" }, latchId { "latch" }, rollId { "roll" },
                       modType { "MOD" }, lfosId { "lfos" }, inputsId { "inputs" },
                       clipId { "file" }, clipNameId { "fileName" },
                       songType { "SONG" }, slotsText { "slots" }, masterId { "master" }, songOnId { "song" }, armedId { "songOn" }, grooveId { "groove" };
} // namespace

// Groups of small numbers, each saved as one line of text in this order.
template <typename F> void eachOf (Arp& a, F&& f)
{
    f (a.type, 0, Arpeggio::numTypes - 1); f (a.gate, gate::shortest, gate::longest); f (a.division, 0, numDivisions - 1); f (a.length, 1, 32); f (a.pulses, 1, 32);
    f (a.repeats, 0, 16); f (a.octaves, -7, 7); f (a.accent, -100, 100); f (a.turned, -31, 31);
}
template <typename F> void eachOf (Drums& d, F&& f)
{
    for (auto& c : d.density)
        f (c, 0, 100);
    f (d.x, 0, 127); f (d.y, 0, 127); f (d.chaos, 0, 100);
}
template <typename F> void eachOf (Luck& l, F&& f)
{
    for (auto& c : l.notes)
        f (c, 0, Luck::most);
    f (l.octaves, 1, 255); f (l.density, 0, Luck::most); f (l.newPitch, 0, Luck::most); f (l.newRhythm, 0, Luck::most);
}
template <typename F> void eachOf (Matrix& m, F&& f)
{
    f (m.restart, 0, 128); f (m.pulseType, 0, Matrix::numPulseTypes - 1); f (m.low, -24, 0); f (m.high, 0, 24);
}
template <typename F> void eachOf (Lane& l, int kind, F&& f)
{
    f (l.init, 0, laneSteps - 1); f (l.end, 0, laneSteps - 1); f (l.direction, 0, (int) Direction::count - 1); f (l.division, 0, numDivisions);
    for (auto& s : l.steps)
    {
        f (s.value, laneInfos[(size_t) kind].low, laneInfos[(size_t) kind].high);
        f (s.chance, 0, 100);
    }
}
template <typename F> void eachOf (ModLane& l, F&& f)
{
    f (l.offset, -100, 100); f (l.random, 0, 100); f (l.low, -127, 127); f (l.high, -127, 127);
    for (size_t k = 0; k < 2; ++k)
    {
        f (l.amount[k], -100, 100); f (l.to[k], 0, (int) ModTo::count - 1); f (l.sends[k], 0, send::count - 1);
    }
    f (l.init, 0, maxSteps - 1); f (l.end, 0, maxSteps - 1); f (l.division, 0, numDivisions - 1); f (l.smooth, 0, 100); f (l.muted, 0, 1); f (l.linked, 0, 1);
    for (auto& s : l.steps)
        f (s, -100, 100);
}
template <typename F> void eachOf (std::array<Lfo, numLfos>& all, F&& f)
{
    for (auto& l : all)
    {
        f (l.wave, 0, waves::count - 1); f (l.retrigger, 0, 1); f (l.to, 0, (int) ModTo::count - 1); f (l.sends, 0, send::count - 1);
        f (l.rate, -numDivisions, 100); f (l.amount, -100, 100); f (l.offset, -100, 100); f (l.phase, 0, 99);
    }
}
template <typename F> void eachOf (std::array<CvInput, 2>& all, F&& f)
{
    for (auto& i : all)
    {
        f (i.sequencer, 0, numSequencers); f (i.to, 0, (int) ModTo::count - 1); f (i.sends, 0, send::count - 1); f (i.amount, -100, 100);
    }
}

namespace
{
juce::ValueTree treeOf (const Pattern& p)
{
    juce::ValueTree tree (patternType);
    tree.setProperty (modeId, (int) p.mode, nullptr).setProperty (scaleId, (int) p.scale, nullptr).setProperty (rootId, (int) p.root, nullptr)
        .setProperty (swingId, (int) p.swing, nullptr).setProperty (voicesId, (int) p.voices, nullptr);
    juce::StringArray wander;
    for (const auto* cell : p.wander.all())
        wander.add (juce::String ((int) *cell));
    tree.setProperty (wanderId, wander.joinIntoString (" "), nullptr).setProperty (sparedId, (int) p.wander.spared, nullptr)
        .setProperty (bassId, (int) p.bass, nullptr).setProperty (bassChannelId, (int) p.bassChannel, nullptr).setProperty (leaderId, (int) p.leader, nullptr);
    tree.setProperty (gridArpId, textOf (p.gridArp), nullptr).setProperty (keyArpId, textOf (p.keyArp), nullptr);
    tree.setProperty (lfosId, textOf (p.lfos), nullptr);
    static const auto plainLane = textOf (ModLane());
    for (int i = 0; i < numModLanes; ++i)
        if (const auto text = textOf (p.mods[(size_t) i]); text != plainLane)
        {
            juce::ValueTree lane (modType);
            tree.appendChild (lane.setProperty (rowId, i, nullptr).setProperty (setId, text, nullptr), nullptr);
        }
    if (p.getMode() == Mode::multitrack)
        tree.setProperty (drumsId, textOf (p.drums), nullptr);
    if (p.getMode() == Mode::stochastic)
        tree.setProperty (tuneId, textOf (p.tune), nullptr);
    if (p.getMode() == Mode::player && p.clip != nullptr)
        tree.setProperty (clipId, clipText (*p.clip), nullptr).setProperty (clipNameId, juce::String::fromUTF8 (p.clip->name.c_str()), nullptr);
    if (p.getMode() == Mode::matriceal)
        for (int t = 0; t < numMatrixTracks; ++t)
        {
            const auto& m = p.matrix[(size_t) t];
            juce::ValueTree track (trackType);
            juce::StringArray lanes;
            for (int k = 0; k < Lane::numKinds; ++k)
                lanes.add (textOf (m.lanes[(size_t) k], k));
            track.setProperty (rowId, t, nullptr).setProperty (setId, textOf (m), nullptr).setProperty (lanesId, lanes.joinIntoString ("|"), nullptr);
            tree.appendChild (track, nullptr);
        }
    for (int row = 0; row < p.layers(); ++row)
    {
        const auto& t = p.tracks[(size_t) row];
        juce::ValueTree line (lineType);
        line.setProperty (rowId, row, nullptr).setProperty (initId, (int) t.init, nullptr).setProperty (endId, (int) t.end, nullptr).setProperty (directionId, (int) t.direction, nullptr)
            .setProperty (divisionId, (int) t.division, nullptr).setProperty (noteId, (int) t.note, nullptr).setProperty (channelId, (int) t.channel, nullptr)
            .setProperty (swingId, (int) t.swing, nullptr).setProperty (mutedId, (int) t.muted, nullptr);
        juce::String text;
        for (int i = 0; i < maxSteps; ++i)
        {
            const auto& s = p.steps[(size_t) row][(size_t) i];
            if (s.isPlain())
                continue;
            text << i << ':' << juce::String::toHexString ((juce::int64) s.notes.get()) << ':' << juce::String::toHexString ((juce::int64) s.sound.get());
            const bool hasChord = s.chord.get() != Chord().packed();
            if (hasChord || s.climb.get() != Climb().packed())
                text << ':' << juce::String::toHexString ((juce::int64) s.climb.get());
            if (hasChord)
                text << ':' << juce::String::toHexString ((juce::int64) s.chord.get());
            text << ' ';
        }
        line.setProperty (stepsText, text.trimEnd(), nullptr);
        tree.appendChild (line, nullptr);
    }
    return tree;
}

template <typename T> void take (Cell<T>& cell, const juce::ValueTree& tree, const juce::Identifier& id, int low, int high)
{
    if (tree.hasProperty (id))
        cell = (T) juce::jlimit (low, high, (int) tree[id]);
}

std::unique_ptr<Pattern> patternFrom (const juce::ValueTree& tree)
{
    auto p = std::make_unique<Pattern>();
    take (p->mode, tree, modeId, 0, (int) Mode::count - 1);
    if (! modeIsMade (p->getMode()))
        p->mode = (std::uint8_t) Mode::mono;
    take (p->scale, tree, scaleId, 0, numScales - 1);
    take (p->root, tree, rootId, 0, 119);
    take (p->swing, tree, swingId, 10, 90);
    take (p->voices, tree, voicesId, 1, 7);
    take (p->wander.spared, tree, sparedId, 0, 255);
    take (p->bass, tree, bassId, 0, 1);
    take (p->leader, tree, leaderId, 0, numSequencers);
    take (p->bassChannel, tree, bassChannelId, 0, 16);
    const auto wander = juce::StringArray::fromTokens (tree[wanderId].toString(), " ", "");
    for (int i = 0; i < std::min (7, wander.size()); ++i)
        *p->wander.all()[(size_t) i] = (std::int8_t) juce::jlimit (i == 6 ? -100 : 0, 100, wander[i].getIntValue());
    readInto (p->gridArp, tree[gridArpId].toString());
    readInto (p->keyArp, tree[keyArpId].toString());
    readInto (p->drums, tree[drumsId].toString());
    readInto (p->tune, tree[tuneId].toString());
    if (tree.hasProperty (clipId))
        p->clip = clipFrom (tree[clipNameId].toString(), tree[clipId].toString());
    readInto (p->lfos, tree[lfosId].toString());
    for (const auto lane : tree)
        if (const int i = lane[rowId]; lane.hasType (modType) && juce::isPositiveAndBelow (i, numModLanes))
            readInto (p->mods[(size_t) i], lane[setId].toString());
    for (const auto track : tree)
        if (const int t = track[rowId]; track.hasType (trackType) && juce::isPositiveAndBelow (t, numMatrixTracks))
        {
            auto& m = p->matrix[(size_t) t];
            readInto (m, track[setId].toString());
            const auto lanes = juce::StringArray::fromTokens (track[lanesId].toString(), "|", "");
            for (int k = 0; k < std::min ((int) Lane::numKinds, lanes.size()); ++k)
                readInto (m.lanes[(size_t) k], lanes[k], k);
        }
    for (const auto line : tree)
    {
        const int row = line[rowId];
        if (! line.hasType (lineType) || ! juce::isPositiveAndBelow (row, p->layers()))
            continue;
        auto& t = p->tracks[(size_t) row];
        take (t.init, line, initId, 0, p->mostSteps (row) - 1);
        take (t.end, line, endId, 0, p->mostSteps (row) - 1);
        take (t.direction, line, directionId, 0, (int) Direction::count - 1);
        take (t.division, line, divisionId, 0, numDivisions - 1);
        take (t.note, line, noteId, 0, 127);
        take (t.channel, line, channelId, 0, 15);
        take (t.muted, line, mutedId, 0, 1);
        if (const int swing = line[swingId]; swing >= 10)
            t.swing = (std::uint8_t) std::min (swing, 90);
        for (const auto& word : juce::StringArray::fromTokens (line[stepsText].toString(), " ", ""))
        {
            const auto parts = juce::StringArray::fromTokens (word, ":", "");
            const int at = parts[0].getIntValue();
            if (parts.size() < 3 || ! juce::isPositiveAndBelow (at, maxSteps))
                continue;
            auto& s = p->steps[(size_t) row][(size_t) at];
            s.notes = Notes::checked ((std::uint64_t) parts[1].getHexValue64());
            s.sound = Sound::from ((std::uint64_t) parts[2].getHexValue64()).packed();
            if (parts.size() > 3)
                s.climb = Climb::from ((std::uint64_t) parts[3].getHexValue64()).packed();
            if (parts.size() > 4)
                s.chord = Chord::from ((std::uint64_t) parts[4].getHexValue64()).packed();
        }
    }
    return p;
}

template <typename Cells> juce::String listOf (const Cells& cells)
{
    juce::StringArray all;
    for (const auto& c : cells)
        all.add (juce::String ((int) c));
    return all.joinIntoString (" ");
}
juce::Array<int> numbersIn (const juce::var& text)
{
    juce::Array<int> all;
    for (const auto& word : juce::StringArray::fromTokens (text.toString(), " ", ""))
        all.add (word.getIntValue());
    return all;
}
} // namespace

void writeProject (juce::ValueTree& state, const Project& project)
{
    const std::lock_guard guard (project.lock);
    juce::ValueTree tree (treeType), shelf (shelfType);
    tree.setProperty (version, 1, nullptr).setProperty (slotsId, listOf (project.slot), nullptr).setProperty (nudgesId, listOf (project.nudge), nullptr);
    shelf.setProperty (launchId, (int) project.launch, nullptr).setProperty (clockInId, (int) project.clockIn, nullptr).setProperty (clockOutId, (int) project.clockOut, nullptr)
        .setProperty (looseId, (int) project.recordsLoose, nullptr).setProperty (latchId, (int) project.latch, nullptr).setProperty (rollId, (int) project.roll, nullptr);
    juce::StringArray cvs, gates, chords { juce::String::toHexString ((juce::int64) project.handChord.get()) };
    for (const auto& c : project.keptChords)
        chords.add (juce::String::toHexString ((juce::int64) c.get()));
    shelf.setProperty (chordsId, chords.joinIntoString (" "), nullptr);
    for (const auto& c : project.cvs)
        for (const int v : { (int) c.sequencer, (int) c.type, (int) c.voice, (int) c.offset })
            cvs.add (juce::String (v));
    for (const auto& g : project.gates)
        for (const int v : { (int) g.sequencer, (int) g.type, (int) g.voice, (int) g.division, (int) g.threshold, (int) g.falls })
            gates.add (juce::String (v));
    shelf.setProperty (cvsId, cvs.joinIntoString (" "), nullptr).setProperty (gatesId, gates.joinIntoString (" "), nullptr).setProperty (inputsId, textOf (project.inputs), nullptr);

    tree.setProperty (songOnId, project.songOn, nullptr).setProperty (armedId, project.songIsArmed, nullptr);
    if (project.groove != 0)
        tree.setProperty (grooveId, juce::String ((int) project.groove) + " " + juce::String ((int) project.grooveLength) + " " + juce::String ((int) project.grooveAccent) + " " + juce::String ((int) project.grooveTime), nullptr);
    for (int n = 0; n < numSongs; ++n)
    {
        const auto& song = project.songs[(size_t) n];
        juce::StringArray slots;
        for (int s = 0; s < numSequencers; ++s)
            for (int c = 0; c < songColumns; ++c)
                if (const auto& slot = song.lanes[(size_t) s][(size_t) c]; slot != SongSlot())
                    for (const int v : { s, c, slot.pattern, slot.repeats, slot.then, slot.program, slot.bank })
                        slots.add (juce::String (v));
        if (slots.isEmpty() && song.master == 0)
            continue;
        juce::ValueTree child (songType);
        shelf.appendChild (child.setProperty (rowId, n, nullptr).setProperty (masterId, song.master, nullptr).setProperty (slotsText, slots.joinIntoString (" "), nullptr), nullptr);
    }

    for (int s = 0; s < numSequencers; ++s)
    {
        const auto add = [s] (juce::ValueTree& to, const Pattern& p, int slot)
        {
            auto child = treeOf (p);
            child.setProperty (sequencer, s, nullptr).setProperty (place, slot, nullptr);
            to.appendChild (child, nullptr);
        };
        add (tree, project.playing.edited ((size_t) s), -1);
        for (int slot = 0; slot < numSlots; ++slot)
            if (const auto& p = project.saved[(size_t) s][(size_t) slot])
                add (shelf, *p, slot);
    }
    for (const auto& made : { tree, shelf })
    {
        while (state.getChildWithName (made.getType()).isValid())
            state.removeChild (state.getChildWithName (made.getType()), nullptr);
        state.appendChild (made, nullptr);
    }
}

namespace
{
// What is being played: the eight patterns, their places, the groove, and whether a song leads.
void readPlaying (const juce::ValueTree& tree, Project& project)
{
    std::array<std::unique_ptr<Pattern>, numSequencers> now;
    for (const auto child : tree)
        if (const int s = child[sequencer]; child.hasType (patternType) && juce::isPositiveAndBelow (s, numSequencers))
            now[(size_t) s] = patternFrom (child);

    const std::lock_guard guard (project.lock);
    for (int s = 0; s < numSequencers; ++s)
    {
        if (now[(size_t) s] == nullptr)
        {
            now[(size_t) s] = std::make_unique<Pattern>();
            Project::setUp (*now[(size_t) s], s);
        }
        project.playing.put ((size_t) s, std::move (now[(size_t) s]));
    }
    project.songOn = juce::jlimit (0, numSongs - 1, (int) tree[songOnId]);
    project.songIsArmed = tree[armedId];
    const auto groove = numbersIn (tree[grooveId]);
    const bool hasGroove = groove.size() == 4;
    project.groove = (std::uint8_t) (hasGroove ? juce::jlimit (0, (int) grooves.size(), groove[0]) : 0);
    project.grooveLength = (std::uint8_t) (hasGroove ? juce::jlimit (1, 16, groove[1]) : 16);
    project.grooveAccent = (std::int8_t) (hasGroove ? juce::jlimit (-100, 100, groove[2]) : 100);
    project.grooveTime = (std::int8_t) (hasGroove ? juce::jlimit (-100, 100, groove[3]) : 100);
    const auto slots = numbersIn (tree[slotsId]), nudges = numbersIn (tree[nudgesId]);
    for (int s = 0; s < numSequencers; ++s)
    {
        project.slot[(size_t) s] = (std::uint8_t) juce::jlimit (0, numSlots - 1, slots[s]);
        project.nudge[(size_t) s] = (std::int8_t) juce::jlimit (-100, 100, nudges[s]);
    }
}

// What the player keeps: saved patterns, songs, chords, and what the sockets and clocks do.
void readShelf (const juce::ValueTree& tree, Project& project)
{
    std::array<std::array<std::unique_ptr<Pattern>, numSlots>, numSequencers> saved;
    for (const auto child : tree)
        if (const int s = child[sequencer], slot = child.getProperty (place, -1);
            child.hasType (patternType) && juce::isPositiveAndBelow (s, numSequencers) && juce::isPositiveAndBelow (slot, numSlots))
            saved[(size_t) s][(size_t) slot] = patternFrom (child);

    const std::lock_guard guard (project.lock);
    project.saved = std::move (saved);

    project.songs = {};
    for (const auto child : tree)
    {
        const int n = child[rowId];
        if (! child.hasType (songType) || ! juce::isPositiveAndBelow (n, numSongs))
            continue;
        auto& song = project.songs[(size_t) n];
        song.master = juce::jlimit (0, numSequencers, (int) child[masterId]);
        const auto v = numbersIn (child[slotsText]);
        for (int i = 0; i + 6 < v.size(); i += 7)
            if (juce::isPositiveAndBelow (v[i], numSequencers) && juce::isPositiveAndBelow (v[i + 1], songColumns))
                song.lanes[(size_t) v[i]][(size_t) v[i + 1]] = { juce::jlimit (0, (int) SongSlot::blank, v[i + 2]), juce::jlimit (0, (int) SongSlot::mostRepeats, v[i + 3]),
                                                                 juce::jlimit (0, SongSlot::numNexts - 1, v[i + 4]), juce::jlimit (0, 128, v[i + 5]), juce::jlimit (0, 128, v[i + 6]) };
    }

    const auto cvs = numbersIn (tree[cvsId]), gates = numbersIn (tree[gatesId]);
    if (cvs.size() == numCvs * 4)
        for (int i = 0; i < numCvs; ++i)
        {
            auto& c = project.cvs[(size_t) i];
            c.sequencer = (std::uint8_t) juce::jlimit (0, numSequencers, cvs[i * 4]);
            c.type = (std::uint8_t) juce::jlimit (0, CvSocket::numTypes - 1, cvs[i * 4 + 1]);
            c.voice = (std::uint8_t) juce::jlimit (0, 7, cvs[i * 4 + 2]);
            c.offset = (std::int8_t) juce::jlimit (-48, 48, cvs[i * 4 + 3]);
        }
    if (gates.size() == numGates * 6)
        for (int i = 0; i < numGates; ++i)
        {
            auto& g = project.gates[(size_t) i];
            g.sequencer = (std::uint8_t) juce::jlimit (0, numSequencers, gates[i * 6]);
            g.type = (std::uint8_t) juce::jlimit (0, GateSocket::numTypes - 1, gates[i * 6 + 1]);
            g.voice = (std::uint8_t) juce::jlimit (0, numModSources - 1, gates[i * 6 + 2]);
            g.division = (std::uint8_t) juce::jlimit (0, numDivisions - 1, gates[i * 6 + 3]);
            g.threshold = (std::uint8_t) juce::jlimit (0, 127, gates[i * 6 + 4]);
            g.falls = (std::uint8_t) juce::jlimit (0, 1, gates[i * 6 + 5]);
        }
    project.inputs = {};
    readInto (project.inputs, tree[inputsId].toString());
    const auto chords = juce::StringArray::fromTokens (tree[chordsId].toString(), " ", "");
    project.handChord = chords.isEmpty() ? Chord().packed() : Chord::from ((std::uint64_t) chords[0].getHexValue64()).packed();
    for (int i = 0; i < (int) project.keptChords.size(); ++i)
    {
        const auto w = i + 1 < chords.size() ? (std::uint64_t) chords[i + 1].getHexValue64() : 0;
        const int root = Project::rootOf (w);
        project.keptChords[(size_t) i] = juce::isPositiveAndBelow (root, 128) ? Project::kept (Chord::from (w & 0xffffffff), root) : 0;
    }
    take (project.launch, tree, launchId, 0, launchAt::count - 1);
    take (project.clockIn, tree, clockInId, 0, (int) clockRates.size() - 1);
    take (project.clockOut, tree, clockOutId, 0, (int) clockRates.size() - 1);
    take (project.recordsLoose, tree, looseId, 0, 1);
    project.latch = project.roll = 0;
    take (project.latch, tree, latchId, 0, 1);
    take (project.roll, tree, rollId, 0, (int) rollRates.size());
}
} // namespace

bool readProject (const juce::ValueTree& state, Project& project)
{
    const auto playing = state.getChildWithName (treeType), shelf = state.getChildWithName (shelfType);
    if (! playing.isValid() && ! shelf.isValid())
        return false;
    const std::lock_guard guard (project.lock);
    if (shelf.isValid())
        readShelf (shelf, project);
    if (playing.isValid())
        readPlaying (playing, project);
    project.letGo();
    project.refreshSong();
    return true;
}
} // namespace omega::oxione
