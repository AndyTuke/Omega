#include "Audio/Rd9Recordings.h"
#include "Audio/Rd9Chips.h"

namespace omega::rd9
{
const Recordings& recordings()
{
    static constexpr Recordings all { chip::closedHat, chip::openHat, chip::crash, chip::ride };
    return all;
}
} // namespace omega::rd9
