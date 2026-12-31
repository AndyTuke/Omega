"""How the RD-8's voices stand against recordings of a TR-808, at the same knob positions.

compare-rd8.py <render program> <folder of the recordings> <work folder>

The recordings are the owner's (Samplephonics, Tape 808, the folder "Clean"), whose names give the knobs from 0 to 10.
They are measured only: nothing of them is kept or goes into the instrument. Each line: 10/20/40 dB down in ms, the note in
four stretches of time; with -v the difference in every octave. The recordings are accented blows, so ours are too.
"""
import os, re, subprocess, sys
import numpy as np

src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "compare-rd9.py")).read().replace("\nmain()\n", "\n")
exec(src)
KNOBS = {n: i for i, n in enumerate("bassTuning bassTone bassDecay snareTone snareSnappy lowTuning midTuning hiTuning clapOffset cymbalTone cymbalDecay openTone openDecay closedTone".split(), 12)}
# The pack counts these from the other end: its toms at 0 are the highest, its open hat at 0 the longest.
BACKWARDS = {"lowTuning", "midTuning", "hiTuning", "openDecay", "snareTone"}
# word in the name: voice, switch turned, knob of T, knob of D
WORDS = {"BD": (1, 0, "bassTone", "bassDecay"), "SN": (2, 0, "snareTone", "snareSnappy"),
         "LT": (3, 0, "lowTuning", None), "MT": (4, 0, "midTuning", None), "HT": (5, 0, "hiTuning", None),
         "LC": (3, 1, "lowTuning", None), "MC": (4, 1, "midTuning", None), "HC": (5, 1, "hiTuning", None),
         "RS": (6, 0, None, None), "CLV": (6, 1, None, None), "CLP": (7, 0, None, None), "MRC": (7, 1, None, None),
         "CB": (8, 0, None, None), "CYM": (9, 0, "cymbalTone", "cymbalDecay"), "OH": (10, 0, None, "openDecay"), "CH": (11, 0, None, None)}
program, folder, work = os.path.abspath(sys.argv[1]), sys.argv[2], sys.argv[3]
files, lines = sorted(f for f in os.listdir(folder) if f.endswith(".wav")), []
for i, f in enumerate(files):
    voice, turned, tone, decay = WORDS[f.split("_")[1]]
    line = f"{work}/{i}.f32 {voice} 2.0 1.0 {turned}"
    for letter, name in (("T", tone), ("D", decay)):
        if (m := re.search(rf"_{letter}(\d+)", f)) and name:
            turn = min(1.0, int(m.group(1)) / 10)
            line += f" {KNOBS[name]} {1.0 - turn if name in BACKWARDS else turn}"
    lines.append(line)
subprocess.run([program], input="\n".join(lines) + "\n", text=True, check=True)
np.set_printoptions(linewidth=200, suppress=True, precision=0)
for i, f in enumerate(files):
    o, t = measure(load_raw(f"{work}/{i}.f32")), measure(load(os.path.join(folder, f)))
    heard = np.maximum(o[0], t[0]) > -45
    off = np.abs(np.clip(o[0], -55, 0) - np.clip(t[0], -55, 0))[heard].mean()
    print(f"{f[4:-4]:16} off {off:4.1f} dB | down {o[1]} should be {t[1]} | note {o[2]} should be {t[2]}")
    if "-v" in sys.argv:
        print("   ours less theirs, by octave from 75 Hz (rows) and moment", MOMENTS, "\n", np.clip(o[0], -55, 0) - np.clip(t[0], -55, 0))
