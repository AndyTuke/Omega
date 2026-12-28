#!/bin/bash
# Puts the Debug builds where they are tried out: scripts/copy-test-builds.sh [product...]   (none: all of them)
# With OMEGA_CONFIG=Release, the Release builds.
cd "$(dirname "$0")/.." || exit 1
to=${OMEGA_TEST_DIR:-D:/Dev/Test}
mkdir -p "$to/VST3" "$to/Clap" "$to/Standalone"
[ $# -gt 0 ] || set -- $(ls -d omega-*/ | tr -d / | sed 's/^omega-//' | grep -v '^core$')
for p in "$@"; do
    from="build/omega-$p/omega-${p}_artefacts/${OMEGA_CONFIG:-Debug}"
    [ -d "$from" ] || continue
    {
        for v in "$from"/VST3/*.vst3; do rm -rf "$to/VST3/$(basename "$v")"; cp -r "$v" "$to/VST3/"; done
        cp "$from"/CLAP/*.clap "$to/Clap/" && cp "$from"/Standalone/*.exe "$to/Standalone/"
    } && echo "copied $p" || echo "NOT copied: $p (open in a DAW?)" &
done
wait
