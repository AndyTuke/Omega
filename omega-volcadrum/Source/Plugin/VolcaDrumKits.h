#pragma once

#include "Audio/VolcaDrumParams.h"

namespace omega::volcadrum
{
// The sixteen kits a new instrument has: ours, and each a set of kick, snare, closed hat, open hat, a tuned part and one more.
const Kit& ownKit (int index);
const char* ownKitName (int index);
} // namespace omega::volcadrum
