"""How the RD-6's voices stand against recordings of two TR-606s. compare-rd6.py <render program> <folder of the recordings> <work folder> [-v]

The recordings are the owner's (Loopcloud, Studio Classics Analog Drums; Zero-G, Man Machine). They are measured only: nothing
of them is kept or goes into the instrument. For each voice: 10/20/40 dB down in ms and the note in four stretches of time.
"""
import glob, os, subprocess, sys
import numpy as np

src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "compare-rd9.py")).read().replace("\nmain()\n", "\n")
exec(src)
VOICES = [("bass", 0, ("Kick", " BD")), ("snare", 1, ("Snare", "SNARE")), ("low tom", 2, ("LowTom", "TOM LO")), ("high tom", 3, ("HighTom", "MidTom", "TOM HI")),
          ("cymbal", 4, ("Cymbal", "CRASH")), ("open hat", 6, ("OpenHat", "HH OP")), ("closed hat", 7, ("ClosedHat", "HH CL"))]
program, folder, work = os.path.abspath(sys.argv[1]), sys.argv[2], sys.argv[3]
files = [f for f in glob.glob(folder + "/**/*606*.wav", recursive=True)]
np.set_printoptions(linewidth=200, suppress=True, precision=0)
for name, voice, words in VOICES:
    lines = [f"{work}/{voice}-{s}.f32 {voice} {s} 1.0" for s in (1.0, 2.0)]
    subprocess.run([program], input="\n".join(lines) + "\n", text=True, check=True)
    print(name)
    ours = [(f"ours, {n}", measure(load_raw(f"{work}/{voice}-{s}.f32"))) for n, s in (("plain", 1.0), ("accented", 2.0))]
    theirs = [(os.path.basename(f), measure(load(f))) for f in files if any(w in os.path.basename(f) for w in words)]
    for n, m in ours + theirs:
        print(f"  {n:24} down {m[1]} note {m[2]}")
    if "-v" in sys.argv:
        for n, t in theirs:
            print("  ours, accented, less", n, "by octave from 75 Hz (rows) and moment", MOMENTS)
            print(np.clip(ours[1][1][0], -55, 0) - np.clip(t[0], -55, 0))
