"""Tileable textures made from maths: colour (C), normal (N) and roughness (R) per material."""
import os
import numpy as np
from PIL import Image

N = 1024
TILE = {"Brick": 1.8, "Asphalt": 4.0, "Stone": 2.4, "Plaster": 3.0, "Wood": 1.2, "Planks": 1.2, "Metal": 1.0, "Sidewalk": 3.0}


def noise(seed, power=1.8, lo=1, stretch=(1, 1)):
    """Fractal noise shaped in frequency space, so it always tiles."""
    r = np.random.default_rng(seed)
    f = np.fft.fft2(r.standard_normal((N, N)))
    ky, kx = np.meshgrid(np.fft.fftfreq(N) * N * stretch[0], np.fft.fftfreq(N) * N * stretch[1], indexing="ij")
    k = np.hypot(kx, ky)
    out = np.fft.ifft2(f * np.where(k < lo, 0, 1 / np.maximum(k, 1) ** power)).real
    return (out - out.min()) / (np.ptp(out) + 1e-9)


def ss(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def grid(cols, rows, gap, offset=0.0):
    """Cells with mortar: returns edge mask (1 = face), column id and row id."""
    v, u = np.meshgrid(np.arange(N) / N, np.arange(N) / N, indexing="ij")
    y = v * rows
    ri = np.floor(y).astype(int)
    x = (u * cols + (ri % 2) * offset) % cols
    ci = np.floor(x).astype(int)
    d = np.minimum(np.minimum(x % 1, 1 - x % 1) / cols, np.minimum(y % 1, 1 - y % 1) / rows)
    return ss(gap * 0.5, gap * 1.3, d + (noise(5, 1.2, 8) - 0.5) * gap * 0.5), ci, ri


def mix(a, b, t):
    return np.asarray(a) * (1 - t[..., None]) + np.asarray(b) * t[..., None]


def save(out, name, col, h, rough, depth):
    gy, gx = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * depth, (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * depth
    n = np.dstack([-gx, gy, np.ones_like(h)])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    for suffix, a in (("C", col), ("N", n * 0.5 + 0.5), ("R", rough)):
        Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).save(f"{out}/T_{name}_{suffix}.png", optimize=True)


def build(out):
    os.makedirs(out, exist_ok=True)
    big, mid, fine = noise(1, 2.0), noise(2, 1.5, 4), noise(3, 0.7, 20)
    streak = noise(4, 1.7, 1, (1, 0.12))  # soot runs down a wall
    m, c, r = grid(8, 24, 0.0055, 0.5)
    tone = np.random.default_rng(9).random((24, 8))[r, c]
    face = mix((0.325, 0.12, 0.08), (0.455, 0.19, 0.125), tone) * (0.75 + 0.5 * fine)[..., None]
    col = mix((0.27, 0.25, 0.23), face, m) * (0.84 + 0.28 * ss(0.2, 0.8, streak))[..., None]
    save(out, "Brick", col, m * 0.7 + fine * 0.18 + tone * 0.1, 0.62 + 0.25 * fine, 5)
    crack = 1 - ss(0.0, 0.012, np.abs(mid - 0.5))
    puddle = ss(0.56, 0.64, big)
    col = (np.array([0.075, 0.08, 0.088]) * (0.6 + 0.9 * fine)[..., None]) * (1 - 0.5 * crack - 0.35 * puddle)[..., None]
    save(out, "Asphalt", col, (fine * 0.55 - crack * 0.3) * (1 - puddle), (0.36 + 0.3 * fine) * (1 - puddle) + 0.03, 4)
    m, c, r = grid(2, 4, 0.004, 0.5)
    tone = np.random.default_rng(3).random((4, 2))[r, c]
    col = mix((0.15, 0.145, 0.14), np.array([0.40, 0.38, 0.35]) * (0.8 + 0.25 * tone + 0.25 * mid)[..., None], m)
    save(out, "Stone", col * (0.66 + 0.4 * streak)[..., None], m * 0.6 + fine * 0.1, 0.55 + 0.3 * mid, 4)
    col = np.array([0.42, 0.40, 0.35]) * (0.55 + 0.5 * mid + 0.15 * fine)[..., None]
    save(out, "Plaster", col, mid * 0.3 + fine * 0.1, 0.7 + 0.2 * fine, 3)
    grain = noise(6, 1.3, 2, (0.05, 1))
    m, c, _ = grid(8, 1, 0.003)
    col = mix((0.10, 0.045, 0.022), (0.27, 0.135, 0.065), grain) * (0.35 + 0.65 * m)[..., None]
    save(out, "Wood", col, m * 0.5 + grain * 0.2, 0.42 + 0.25 * grain, 3)
    # Wood has its fibres across the boards, for modules that map each board themselves. Planks is ready to lay flat.
    shift = np.random.default_rng(12).integers(0, N, 8)[c]
    along = noise(16, 1.3, 2, (1, 0.05))
    grain = along[(np.arange(N)[:, None] + shift) % N, np.arange(N)[None, :]]
    tone = np.random.default_rng(13).random(8)[c]
    col = mix((0.10, 0.045, 0.022), (0.27, 0.135, 0.065), grain) * ((0.75 + 0.5 * tone) * (0.35 + 0.65 * m))[..., None]
    save(out, "Planks", col, m * 0.5 + grain * 0.2, 0.42 + 0.25 * grain, 3)
    rust = ss(0.56, 0.72, mid)
    col = mix((0.085, 0.10, 0.10), (0.23, 0.10, 0.045), rust)
    save(out, "Metal", col * (0.8 + 0.4 * fine)[..., None], fine * 0.12 + rust * 0.15, 0.38 + 0.4 * rust, 3)
    m, c, r = grid(2, 2, 0.004)
    wet = ss(0.5, 0.62, noise(8, 2.0))
    col = np.array([0.25, 0.25, 0.245]) * (0.6 + 0.35 * mid + 0.25 * fine)[..., None] * (0.35 + 0.65 * m)[..., None]
    save(out, "Sidewalk", col * (1 - 0.35 * wet)[..., None], m * 0.6 + fine * 0.12 * (1 - wet), (0.5 + 0.25 * fine) * (1 - wet) + 0.06, 4)


if __name__ == "__main__":
    build(os.path.join(os.path.dirname(os.path.abspath(__file__)), "textures"))
