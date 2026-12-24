# Makes the panel's black paint: a tile of satin finish with a faint grain along the panel, as a brushed
# and painted sheet has. Light specks are white and dark ones black, to lay over the panel's colour.
import sys, numpy as np
from PIL import Image
N = 512
rng = np.random.default_rng(32)
fx, fy = np.meshgrid(np.fft.fftfreq(N) * N, np.fft.fftfreq(N) * N)
def noise(across, along):  # finest detail across the grain and along it; built from waves, so the tile has no seams
    n = np.real(np.fft.ifft2(np.fft.fft2(rng.standard_normal((N, N))) * np.exp(-(fy / across) ** 2 - (fx / along) ** 2) * (1 - np.exp(-(fy / 12) ** 2))))
    return n / n.std()
light = np.clip(0.6 * noise(170, 14) + 0.7 * noise(200, 190), -3, 3) / 3
out = np.zeros((N, N, 4), np.uint8)
out[..., :3] = np.where(light[..., None] > 0, 255, 0)
out[..., 3] = np.abs(light) * np.where(light > 0, 5, 20)
Image.fromarray(out).save(sys.argv[1], optimize=True)
