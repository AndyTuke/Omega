#!/usr/bin/env bash
# How loud every factory preset of every instrument is, side by side: scripts/levels.sh [tune] [type...]
# With tune: the VOLUME each preset needs for the family's loudness (docs/design-plugin-family.md).
cd "$(dirname "$0")/.." || exit 1
exe=$(find build -path '*Debug*' -name 'omega-rack-tests.exe' | head -1)
tune=
[ "$1" = tune ] && { tune=tune; shift; }
types=("$@")
[ ${#types[@]} -gt 0 ] || types=(dfam mother32 subharmonicon labyrinth sds3 minipops7 bmx lmdrum rd78 rd6 rd8 rd9 pro1 sy1 monopoly td3 td3mo tb303 mc202 drumtraks sp12 grind volcasample volcabeats volcabass volcanubass volcakeys volcafm volcakick volcadrum volcamodular boomchick)
mkdir -p build/levels
printf '%s\n' "${types[@]}" | xargs -P 10 -I{} sh -c '"$0" levels "$1" $2 > "build/levels/$1.txt"' "$exe" {} $tune
for t in "${types[@]}"; do sed 's/^FAIL.*/^ too loud, too soft or its peaks too high/' "build/levels/$t.txt"; done
