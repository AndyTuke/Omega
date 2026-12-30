#pragma once

#include "Audio/VPercParams.h"

namespace omega::vperc
{
// The sixteen kits a new instrument has: ours, and each a set of kick, snare, closed hat, open hat, a tuned part and one more.
const Kit& ownKit (int index);
const char* ownKitName (int index);
} // namespace omega::vperc
