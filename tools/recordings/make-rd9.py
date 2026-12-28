"""Makes the RD-9's four cymbal chips (omega-rd9/Source/Audio/Rd9Chips.h) from recordings of real cymbals.

python -I tools/recordings/make-rd9.py <folder with the VCSL wav files>

The recordings are from the Versilian Community Sample Library (github.com/sgossner/VCSL), given to everyone under
CC0 1.0: its Hi-Hat Cymbal and Suspended Cymbal folders. They are not kept here. What this does is what the original's
makers did: each is resampled to the chip's clock, kept equally loud from beginning to end, as the machine's own envelope
lets it die away, and stored in 6 bits. Its balance of low and high is brought to the figures below."""
import sys
import wave
import numpy as np

octaves = np.array([300, 600, 1200, 2400, 4800, 9600])  # the middle of each band
# name, take, clock, bytes, then the balance wanted: seconds from the blow, and decibels in each band, as measured on
# recordings of the original (compare-rd9.py says which) with every knob in the middle and the hats' decays full up
chips = [
    ('closedHat', 'HiHat_HitLoose_rr1_Mid.wav', 30000, 8192, (0, 0.01, 0.035, 0.07, 0.11, 0.2),
     [[-20, -20, -18, -13, -4, -3], [-14, -14, -16, -14, -4, -3], [-19, -18, -16, -13, -5, -2.5], [-13, -19, -18, -14, -4, -3], [-15, -19, -17, -15, -4, -3], [-12, -15, -14, -13, -4, -4]]),
    ('openHat', 'HiHat_HitO_rr1_Mid.wav', 30000, 24576, (0, 0.03, 0.1, 0.25, 0.45),
     [[-19, -19, -16, -12, -5.5, -2], [-24, -18, -14, -11, -5.5, -2.5], [-24, -16, -14, -12, -4, -3.5], [-23, -21, -16, -13, -4, -3], [-28, -18, -15, -11, -4, -3]]),
    ('crash', 's1_susCymb1_hit_fff1.wav', 36000, 32768, (0, 0.015, 0.03, 0.06, 0.1, 0.18, 0.4, 0.8),
     [[-21, -11, -7, -9, -6, -5], [-13, -4, -11, -11, -6, -8], [-18, -9, -12, -9, -4, -6], [-27, -16, -17, -10, -4, -3.5], [-28, -18, -21, -12, -4, -3], [-31, -22, -23, -12, -3, -4], [-31, -21, -20, -12, -3, -4], [-28, -18, -20, -12, -3, -4]]),
    ('ride', 's2_susCymb2_hit_stick_mf1.wav', 36000, 32768, (0, 0.03, 0.1, 0.2, 0.3, 0.4, 0.55, 0.7, 0.82),
     [[-30, -20, -19, -12, -6, -2], [-27, -20, -20, -15, -7, -1.5], [-25, -20, -18, -16, -7, -1.2], [-27, -23, -19, -14, -6, -1.6], [-28, -22, -17, -12, -5.5, -2], [-28, -18, -12, -11, -4.5, -3], [-28, -15, -11, -9, -3.5, -5], [-24, -15, -9, -8.5, -4, -5], [-27, -16, -7, -7, -5, -6]]),
]

def load(path):
    with wave.open(path, 'rb') as w:
        raw, width, channels, rate = w.readframes(w.getnframes()), w.getsampwidth(), w.getnchannels(), w.getframerate()
    if width == 2:
        x = np.frombuffer(raw, '<i2') / 32768
    else:
        b = np.frombuffer(raw, np.uint8).reshape(-1, 3)
        x = (b[:, 0].astype(int) | b[:, 1].astype(int) << 8 | b[:, 2].astype(np.int8).astype(int) << 16) / 8388608
    return x.reshape(-1, channels).mean(axis=1), rate

def resample(x, rate, to):
    n = int(len(x) * to / rate)
    f = np.fft.rfft(x)[:n // 2 + 1]
    return np.fft.irfft(np.pad(f, (0, n // 2 + 1 - len(f))), n) * n / len(x)

def balance(x, rate, times, wanted):
    size, hop = 256, 64
    x = np.pad(x, (size, size))
    window = np.sin(np.pi * (np.arange(size) + 0.5) / size)
    f = np.fft.rfftfreq(size, 1 / rate)
    starts = np.arange(0, len(x) - size, hop)
    spectra = np.array([np.fft.rfft(window * x[s:s + size]) for s in starts])
    power = np.abs(spectra) ** 2
    bands = np.array([power[:, (f >= o / 2 ** 0.5) & (f < min(o * 2 ** 0.5, rate / 2))].sum(axis=1) for o in octaves]).T
    for _ in range(3):  # smoothed over about 10 ms, so the metal's own beating stays
        bands[1:-1] = (bands[:-2] + 2 * bands[1:-1] + bands[2:]) / 4
    have = 10 * np.log10(bands + 1e-9)
    t = np.maximum(0, (starts - size / 2) / rate)
    want = np.array([np.interp(t, times, [row[k] for row in wanted]) for k in range(len(octaves))]).T
    gain = np.clip(want - have, -50, 75)
    out = np.zeros(len(x))
    for i, s in enumerate(starts):
        g = 10 ** (np.interp(np.log2(np.maximum(f, 50)), np.log2(octaves), gain[i]) / 20)
        out[s:s + size] += window * np.fft.irfft(spectra[i] * g, size) * hop / size * 2
    return out[size:-size]

def flatten(x, rate, seconds=0.012):
    step, size, now = 1 - np.exp(-1 / (seconds * rate)), np.abs(x), abs(x[0])
    out = np.empty(len(x))
    for i in range(len(x)):
        now += step * (size[i] - now)
        out[i] = now
    for i in range(len(x) - 1, -1, -1):
        now += step * (out[i] - now)
        out[i] = now
    return x / (out + 1e-3 * size.max())

def chip(folder, take, clock, count, times, wanted):
    x, rate = load(f'{folder}/{take}')
    x = x - x.mean()
    loud = np.abs(x)
    x = x[max(0, int(np.argmax(loud > 0.05 * loud.max())) - rate // 3000):]
    x = resample(np.pad(x, (0, rate)), rate, clock)[:count]
    x = flatten(balance(x, clock, times, wanted), clock)
    x = np.tanh(1.4 * x / np.abs(x).max())
    left = np.minimum(1, np.arange(count - 1, -1, -1) / (0.06 * count))
    codes = np.clip(np.round(0.97 * 32 * x / np.abs(x).max() * 0.5 * (1 - np.cos(np.pi * left))), -32, 31).astype(int) & 63
    codes[0] = 0  # the converter rests on the first byte
    return codes

def main():
    text = ['// Made by tools/recordings/make-rd9.py from recordings under CC0 1.0 (Versilian Community Sample Library). Do not edit.',
            '#pragma once', '', '#include <cstdint>', '', 'namespace omega::rd9::chip', '{']
    for name, take, clock, count, times, wanted in chips:
        codes = chip(sys.argv[1], take, clock, count, times, wanted)
        text.append(f'inline constexpr std::uint8_t {name}[{count}] = {{')
        text += [','.join(map(str, codes[i:i + 64])) + ',' for i in range(0, count, 64)]
        text.append('};')
    text += ['} // namespace omega::rd9::chip', '']
    open('omega-rd9/Source/Audio/Rd9Chips.h', 'w', newline='\n').write('\n'.join(text))

main()
