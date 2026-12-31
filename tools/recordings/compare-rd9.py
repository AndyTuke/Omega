"""How far the RD-9's voices are from recordings of a TR-909, at the same knob positions.

compare-rd9.py <render program> <folder of the recordings> <work folder> [voice words...] [-v]

The recordings are the owner's sample CD (Zenhiser, TR909 The Drum Machine), whose names give each knob from 1 to 11.
They are measured only: nothing of them is kept or goes into the instrument. For each hit: the level in every octave from
75 Hz to 9.6 kHz at seven moments, against the hit's own loudest octave; and how long until it is 10, 20 and 40 dB down.
"""
import os, re, subprocess, sys
import numpy as np
from concurrent.futures import ThreadPoolExecutor
from scipy.io import wavfile
from scipy.signal import butter, sosfilt, resample_poly

RATE = 48000
BANDS = [75 * 2 ** i for i in range(8)]
MOMENTS = [4, 15, 40, 80, 160, 320, 640]
K = {n: i for i, n in enumerate("accentLevel bassTune bassLevel bassAttack bassDecay bassDepth bassPitch snareTune snareLevel snareTone snareSnappy lowTune lowLevel lowDecay midTune midLevel midDecay hiTune hiLevel hiDecay rimLevel clapLevel hatTune hatLevel closedDecay openDecay crashLevel rideLevel crashTune rideTune".split())}
V = {n: i for i, n in enumerate("accent bass snare low mid hi rim clap closed open crash ride".split())}
knob = lambda n: (int(n) - 1) / 10


def understand(name):
    """The voice, whether it is accented, and the knobs, from a recording's name."""
    n = os.path.splitext(name)[0]
    get = lambda w: (lambda m: knob(m.group(1)) if m else None)(re.search(w + r"\s*(\d+)", n))
    hard = "Hard" in n
    if "Bassdrum" in n:
        return "bass", get("Acc"), {"bassTune": get("Tune"), "bassAttack": get("Att"), "bassDecay": get("Dec")}
    if "Snare" in n:
        return "snare", hard, {"snareTune": get("Tune"), "snareTone": get("Ton"), "snareSnappy": get("Snap")}
    if "Tom" in n:
        v = "hi" if " Hi " in n else "mid" if "Mid" in n else "low"
        return v, hard, {v + "Tune": get("Tune"), v + "Decay": get("Decay")}
    if "Hihat" in n:
        v = "closed" if "Closed" in n else "open"
        return v, hard, {v + "Decay": get("Decay")}
    if "Crash" in n:
        return "crash", False, {"crashTune": get("Tune")}
    if "Ride" in n:
        return "ride", False, {"rideTune": get("Tune")}
    return ("rim" if "Rim" in n else "clap"), hard, {}


def load(path):
    rate, x = wavfile.read(path)
    x = x.astype(np.float64) / (np.iinfo(x.dtype).max if x.dtype.kind == "i" else 1)
    if x.ndim > 1:
        x = x.mean(1)
    if rate != RATE:
        g = np.gcd(rate, RATE)
        x = resample_poly(x, RATE // g, rate // g)
    start = np.argmax(np.abs(x) > 0.02 * np.abs(x).max())  # the blow
    return x[max(0, start - 24):]


def smooth(p, ms):
    k = int(ms * RATE / 1000)
    c = np.cumsum(np.concatenate([np.zeros(k), p]))
    return (c[k:] - c[:-k]) / k


def measure(x):
    x = np.concatenate([x, np.zeros(RATE)])
    grid = []
    for hz in BANDS:
        y = sosfilt(butter(2, [hz / 2 ** 0.5, hz * 2 ** 0.5], "band", fs=RATE, output="sos"), x)
        grid.append(smooth(y * y, 8 if hz > 200 else 16))
    grid = np.array(grid)
    top = grid.max()
    at = [min(int((m + 8) * RATE / 1000), grid.shape[1] - 1) for m in MOMENTS]
    levels = 10 * np.log10(grid[:, at] / top + 1e-9)
    e = smooth(x * x, 10)
    db = 10 * np.log10(e / e.max() + 1e-12)
    peak = int(np.argmax(e))
    down = []
    for d in (10, 20, 40):
        over = np.nonzero(db > -d)[0]
        down.append((over[-1] - peak) / RATE * 1000 if len(over) else 0)
    return levels, np.array(down), peakpitch(x)


def peakpitch(x):
    """The note between 0-20, 20-40, 40-80 and 80-160 ms, from the turns of what is below 500 Hz."""
    y = sosfilt(butter(2, 500, fs=RATE, output="sos"), x)
    out = []
    for a, b in ((2, 20), (20, 40), (40, 80), (80, 160)):
        s = y[int(a * RATE / 1000):int(b * RATE / 1000)]
        up = np.nonzero((s[:-1] <= 0) & (s[1:] > 0))[0]
        dn = np.nonzero((s[:-1] > 0) & (s[1:] <= 0))[0]
        span = [d[-1] - d[0] for d in (up, dn) if len(d) > 1]
        n = [len(d) - 1 for d in (up, dn) if len(d) > 1]
        out.append(RATE * sum(n) / sum(span) if span and sum(span) else np.nan)
    return np.array(out)


def main():
    program, folder, work = os.path.abspath(sys.argv[1]), sys.argv[2], sys.argv[3]
    words = [a for a in sys.argv[4:] if a != "-v"]
    groups = {}
    for d, _, files in os.walk(folder):
        if "Drum Kit" not in d:
            continue
        for f in files:
            voice, hard, knobs = understand(f)
            if voice == "bass" and hard not in (0.0, 1.0):
                continue
            if words and voice not in words:
                continue
            knobs = {k: v for k, v in knobs.items() if v is not None}
            groups.setdefault((voice, bool(hard), tuple(sorted(knobs.items()))), []).append(os.path.join(d, f))
    keys = sorted(groups)
    if len(keys) > 400:
        keys = keys[::2]
    lines = [f"{work}/{i}.f32 {V[v]} {2.0 if h else 1.0} 0.75 " + " ".join(f"{K[k]} {x}" for k, x in ks) for i, (v, h, ks) in enumerate(keys)]
    parts = [lines[i::6] for i in range(6)]
    with ThreadPoolExecutor(6) as pool:
        list(pool.map(lambda p: subprocess.run([program], input="\n".join(p) + "\n", text=True, check=True), parts))
        ours = list(pool.map(lambda i: measure(load_raw(f"{work}/{i}.f32")), range(len(keys))))
        theirs = list(pool.map(lambda k: [np.nanmedian(np.array(m), 0) for m in zip(*[measure(load(p)) for p in groups[k]])], keys))
    np.set_printoptions(linewidth=200, suppress=True, precision=0)
    totals = {}
    for k, o, t in zip(keys, ours, theirs):
        heard = np.maximum(o[0], t[0]) > -45
        apart = np.where(heard, np.clip(o[0], -55, 0) - np.clip(t[0], -55, 0), 0)
        off = np.abs(apart).sum() / heard.sum()
        totals.setdefault(k[0], []).append((off, apart, o, t))
        if "-v" in sys.argv:
            print(f"{k[0]:6} {'hard' if k[1] else 'soft'} {dict(k[2])}: off {off:.1f} dB; 10/20/40 dB down {o[1]} ms, should be {t[1]}; note {o[2]}, should be {t[2]}")
    for v, r in totals.items():
        print(f"\n{v}: {len(r)} settings, off by {np.mean([x[0] for x in r]):.1f} dB (worst {max(x[0] for x in r):.1f}); lasts {(100 * np.exp(np.mean([np.log((x[2][1] + 5) / (x[3][1] + 5)) for x in r], 0))).astype(int)}% at 10/20/40 dB down")
        print("  ours less theirs, octaves", BANDS, "down, ms", MOMENTS, "across")
        print(np.mean([x[1] for x in r], 0))


def load_raw(path):
    x = np.fromfile(path, np.float32).astype(np.float64)
    start = np.argmax(np.abs(x) > 0.02 * np.abs(x).max())
    return x[max(0, start - 24):]


main()
