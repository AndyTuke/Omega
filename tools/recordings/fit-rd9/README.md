# Fitting the RD-9's part values to recordings

Working scripts, kept as an example for the next instrument; paths are the owner's PC's.

1. `mark.py` copies `Rd9Voices.h` to `build/rd9cmp/tune/Audio/Tuned.h` with each number in «» multiplied by a factor `q[i]`. Save the header it started from as `build/rd9cmp/base.h`.
2. `hit.cpp`, compiled with that copy as `build/rd9cmp/hit.exe`, strikes one voice for each line it reads.
3. `fit.py <voice> <seconds> [seed] [go]` searches for the factors that bring the voices nearest to the recordings (`go` carries on from the last run).
4. `apply.py <voices...>` writes the header back with the numbers found. Name every voice that has been fitted: it starts from `base.h`.
