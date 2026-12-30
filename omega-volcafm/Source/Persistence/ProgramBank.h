#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace omega::volcafm
{
// Everything about one sound, a byte each, in the order the synthesisers of this kind have sent it to each other since 1983:
// operator 6 first, twenty-one to each, then what they share, then ten letters of name.
namespace byte
{
enum OfOperator { rate1, rate2, rate3, rate4, level1, level2, level3, level4, breakPoint, leftDepth, rightDepth, leftCurve, rightCurve, rateScaling, ampSensitivity, velocity, level, mode, coarse, fine, detune, perOperator };
enum { pitchRate1 = 6 * perOperator, pitchLevel1 = pitchRate1 + 4, algorithm = pitchLevel1 + 4, feedback, oscSync, lfoSpeed, lfoDelay, lfoPitchDepth, lfoAmpDepth, lfoSync, lfoWave, pitchSensitivity, transpose, name, count = name + 10 };
constexpr int of (int op, int which) { return (5 - op) * perOperator + which; } // op 0 is operator 1
}
using Program = std::array<std::uint8_t, (size_t) byte::count>;

int mostOf (int whichByte) noexcept; // each byte's highest value
std::string nameOf (const Program&);
void setName (Program&, std::string_view);
Program plainProgram();                                    // one sine wave
const std::vector<Program>& factoryPrograms();             // our own
bool isModulator (int algorithm, int op) noexcept;         // of the 32, both from 0

// The 64 programs of the instrument, and the one being edited, which is heard in place of its original until it is saved.
// Bytes are atomic: any thread may read and write them, and version() changes after every write.
class ProgramBank
{
public:
    static constexpr int size = 64;

    ProgramBank() { restoreFactory(); }
    void restoreFactory() noexcept;

    Program stored (int index) const noexcept { return read (slots[(size_t) index]); }
    void store (int index, const Program&) noexcept;
    // What the choice of this program sounds like: the edited one if it is that one.
    Program heard (int index) const noexcept { return editedIndex() == index ? read (edited) : stored (index); }
    int editedIndex() const noexcept { return editing.load (std::memory_order_acquire); } // -1: none
    void edit (int index, const Program&) noexcept;
    void discardEdit() noexcept;
    std::uint32_t version() const noexcept { return changes.load (std::memory_order_acquire); }

    // ---- The files other machines make: one voice, or 32 of them packed. Safe on the audio thread, where they come by MIDI.
    enum class Taken { nothing, one, bank };
    // One is edited in place of the program chosen; a bank goes over 32 places from firstPlace on.
    Taken takeSysEx (const std::uint8_t* data, size_t length, int chosen, int firstPlace) noexcept;
    static std::vector<std::uint8_t> sysExOf (const Program&);
    std::vector<std::uint8_t> bankSysEx (int firstPlace) const;

private:
    using Slot = std::array<std::atomic<std::uint8_t>, (size_t) byte::count>;
    static Program read (const Slot&) noexcept;
    static void write (Slot&, const Program&) noexcept;
    void changed() noexcept { changes.fetch_add (1, std::memory_order_acq_rel); }

    std::array<Slot, size> slots;
    Slot edited {};
    std::atomic<int> editing { -1 };
    std::atomic<std::uint32_t> changes { 0 };
};
} // namespace omega::volcafm
