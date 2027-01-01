#pragma once

namespace omega
{
// The version, time and commit of the plugin all this is in. Each plugin has it in a file of its own, made from
// cmake/BuildVersion.cpp.in, so that a new version compiles that file and nothing else.
struct BuildVersion { const char *version, *time, *commit; };
const BuildVersion& buildVersion() noexcept;
} // namespace omega
